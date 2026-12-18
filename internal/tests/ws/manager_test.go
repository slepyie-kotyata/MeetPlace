package ws_test

import (
	"context"
	"net"
	"net/http"
	"net/http/httptest"
	"strings"
	"sync"
	"testing"
	"time"

	"github.com/gorilla/websocket"
	"meet_place/internal/models"
	"meet_place/internal/ws"
)

func TestManagerShutdownClosesConnections(t *testing.T) {
	manager := ws.NewManager()
	room := "shutdown-test-room"
	if err := ws.RoomHub.CreateRoom(room); err != nil {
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
	var joined ws.Message
	if err := client.ReadJSON(&joined); err != nil || joined.Type != ws.Joined {
		t.Fatalf("joined: %+v, %v", joined, err)
	}
	ctx, cancel := context.WithTimeout(context.Background(), 2*time.Second)
	defer cancel()
	if err := manager.Shutdown(ctx); err != nil {
		t.Fatal(err)
	}
	if err := ws.RoomHub.CreateRoom(room); err != nil {
		t.Fatalf("room was not cleaned up: %v", err)
	}
	// Remove the empty test room without inspecting the hub's internal map.
	cleanup := ws.NewPeer(ws.PeerInfo{PeerId: "cleanup"}, room, nil)
	if _, err := ws.RoomHub.Add(room, cleanup); err != nil {
		t.Fatal(err)
	}
	ws.RoomHub.Remove(cleanup)
	_ = client.SetReadDeadline(time.Now().Add(time.Second))
	if _, _, err := client.ReadMessage(); err == nil {
		t.Fatal("connection remained open")
	}
}

func TestManagerConcurrentRegistrationAndShutdown(t *testing.T) {
	manager := ws.NewManager()
	room := "registration-shutdown-test"
	if err := ws.RoomHub.CreateRoom(room); err != nil {
		t.Fatal(err)
	}
	ready := make(chan struct{})
	start := make(chan struct{})
	handlerDone := make(chan struct{})
	server := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		defer close(handlerDone)
		conn, err := (&websocket.Upgrader{}).Upgrade(w, r, nil)
		if err != nil {
			return
		}
		close(ready)
		<-start
		manager.CreateAndConnectPeer(conn, models.User{Id: "racing"}, room)
	}))
	defer server.Close()
	client, _, err := websocket.DefaultDialer.Dial("ws"+strings.TrimPrefix(server.URL, "http"), nil)
	if err != nil {
		t.Fatal(err)
	}
	defer client.Close()
	<-ready
	ctx, cancel := context.WithTimeout(context.Background(), 2*time.Second)
	defer cancel()
	var wg sync.WaitGroup
	wg.Add(1)
	var shutdownErr error
	go func() { defer wg.Done(); <-start; shutdownErr = manager.Shutdown(ctx) }()
	close(start)
	wg.Wait()
	if shutdownErr != nil {
		t.Fatal(shutdownErr)
	}
	select {
	case <-handlerDone:
	case <-ctx.Done():
		t.Fatal("registration did not finish")
	}
	if err := manager.Shutdown(ctx); err != nil {
		t.Fatal(err)
	}
	_ = client.SetReadDeadline(time.Now().Add(time.Second))
	for {
		if _, _, err := client.ReadMessage(); err != nil {
			if netErr, ok := err.(net.Error); ok && netErr.Timeout() {
				t.Fatalf("connection remained open: %v", err)
			}
			break
		}
	}
	// If registration was rejected, the pre-created empty room remains.
	cleanup := ws.NewPeer(ws.PeerInfo{PeerId: "cleanup"}, room, nil)
	if _, err := ws.RoomHub.Add(room, cleanup); err == nil {
		ws.RoomHub.Remove(cleanup)
	}
}

func TestManagerRejectsConnectionAfterShutdown(t *testing.T) {
	manager := ws.NewManager()
	ctx, cancel := context.WithTimeout(context.Background(), 2*time.Second)
	defer cancel()
	if err := manager.Shutdown(ctx); err != nil {
		t.Fatal(err)
	}
	server := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		conn, err := (&websocket.Upgrader{}).Upgrade(w, r, nil)
		if err == nil {
			manager.CreateAndConnectPeer(conn, models.User{Id: "late"}, "missing-room")
		}
	}))
	defer server.Close()
	client, _, err := websocket.DefaultDialer.Dial("ws"+strings.TrimPrefix(server.URL, "http"), nil)
	if err != nil {
		t.Fatal(err)
	}
	defer client.Close()
	_ = client.SetReadDeadline(time.Now().Add(time.Second))
	if _, _, err := client.ReadMessage(); err == nil {
		t.Fatal("connection accepted after shutdown")
	} else if netErr, ok := err.(net.Error); ok && netErr.Timeout() {
		t.Fatalf("connection was not closed: %v", err)
	}
}
