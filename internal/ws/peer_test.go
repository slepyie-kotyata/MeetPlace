package ws

import (
	"context"
	"net/http"
	"net/http/httptest"
	"strings"
	"testing"
	"time"

	"github.com/gorilla/websocket"
	"meet_place/internal/models"
)

func testPeer(t *testing.T, limits peerLimits) (*websocket.Conn, chan struct{}) {
	t.Helper()
	done := make(chan struct{})
	server := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		conn, err := (&websocket.Upgrader{}).Upgrade(w, r, nil)
		if err != nil {
			return
		}
		peer := NewPeer(PeerInfo{PeerId: "test", Name: "test"}, "test-room", conn)
		peer.limits = limits
		go peer.Write()
		peer.Read()
		close(done)
	}))
	t.Cleanup(server.Close)
	client, _, err := websocket.DefaultDialer.Dial("ws"+strings.TrimPrefix(server.URL, "http"), nil)
	if err != nil {
		t.Fatal(err)
	}
	t.Cleanup(func() { client.Close() })
	return client, done
}

func waitDone(t *testing.T, done <-chan struct{}) {
	t.Helper()
	select {
	case <-done:
	case <-time.After(2 * time.Second):
		t.Fatal("peer did not stop")
	}
}

func TestReadLimitClosesPeer(t *testing.T) {
	client, done := testPeer(t, peerLimits{64, time.Second, 500 * time.Millisecond, time.Second})
	if err := client.WriteMessage(websocket.TextMessage, []byte(`{"type":"`+strings.Repeat("x", 128)+`"}`)); err != nil {
		t.Fatal(err)
	}
	waitDone(t, done)
}

func TestPingPongKeepsConnectionAlive(t *testing.T) {
	client, done := testPeer(t, peerLimits{1024, 300 * time.Millisecond, 30 * time.Millisecond, time.Second})
	pings := make(chan struct{}, 32)
	client.SetPingHandler(func(data string) error {
		select {
		case pings <- struct{}{}:
		default:
		}
		return client.WriteControl(websocket.PongMessage, []byte(data), time.Now().Add(time.Second))
	})
	go func() {
		for {
			if _, _, err := client.ReadMessage(); err != nil {
				return
			}
		}
	}()
	timer := time.NewTimer(700 * time.Millisecond)
	defer timer.Stop()
	count := 0
loop:
	for {
		select {
		case <-pings:
			count++
		case <-done:
			t.Fatal("peer stopped despite pong responses")
		case <-timer.C:
			break loop
		}
	}
	if count < 2 {
		t.Fatalf("got %d pings, want at least 2", count)
	}
	client.Close()
	waitDone(t, done)
}

func TestMissingPongClosesPeer(t *testing.T) {
	client, done := testPeer(t, peerLimits{1024, 150 * time.Millisecond, 30 * time.Millisecond, time.Second})
	client.SetPingHandler(func(string) error { return nil })
	go func() {
		for {
			if _, _, err := client.ReadMessage(); err != nil {
				return
			}
		}
	}()
	waitDone(t, done)
}

func TestManagerShutdownClosesConnections(t *testing.T) {
	manager := NewManager()
	room := "shutdown-test-room"
	if err := RoomHub.CreateRoom(room); err != nil {
		t.Fatal(err)
	}
	server := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		conn, err := (&websocket.Upgrader{}).Upgrade(w, r, nil)
		if err == nil {
			manager.CreateAndConnectPeer(conn, models.User{Id: "test", UserName: "test"}, room)
		}
	}))
	defer server.Close()
	client, _, err := websocket.DefaultDialer.Dial("ws"+strings.TrimPrefix(server.URL, "http"), nil)
	if err != nil {
		t.Fatal(err)
	}
	defer client.Close()
	var joined Message
	if err := client.ReadJSON(&joined); err != nil || joined.Type != Joined {
		t.Fatalf("joined: %+v, %v", joined, err)
	}
	ctx, cancel := context.WithTimeout(context.Background(), 2*time.Second)
	defer cancel()
	if err := manager.Shutdown(ctx); err != nil {
		t.Fatal(err)
	}
	RoomHub.mu.RLock()
	_, exists := RoomHub.Rooms[room]
	RoomHub.mu.RUnlock()
	if exists {
		t.Fatal("room was not cleaned up")
	}
	_ = client.SetReadDeadline(time.Now().Add(time.Second))
	if _, _, err := client.ReadMessage(); err == nil {
		t.Fatal("connection remained open")
	}
}
