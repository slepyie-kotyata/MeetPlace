package ws

import (
	"errors"
	"fmt"
	"net/http"
	"net/http/httptest"
	"strings"
	"sync"
	"testing"
	"time"

	"github.com/gorilla/websocket"
)

func connectedPeer(t *testing.T, id, room string) *Peer {
	t.Helper()
	connections := make(chan *websocket.Conn, 1)
	server := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		conn, err := (&websocket.Upgrader{}).Upgrade(w, r, nil)
		if err == nil {
			connections <- conn
		}
	}))
	client, _, err := websocket.DefaultDialer.Dial("ws"+strings.TrimPrefix(server.URL, "http"), nil)
	if err != nil {
		server.Close()
		t.Fatal(err)
	}
	conn := <-connections
	t.Cleanup(server.Close)
	t.Cleanup(func() { client.Close() })
	p := NewPeer(PeerInfo{PeerId: id}, room, conn)
	t.Cleanup(p.Close)
	return p
}

func TestConcurrentSendAndClose(t *testing.T) {
	p := connectedPeer(t, "concurrent-send", "send-test")
	p.outgoing = make(chan Message, 2048)
	start := make(chan struct{})
	var wg sync.WaitGroup
	for i := 0; i < 12; i++ {
		wg.Add(1)
		go func() {
			defer wg.Done()
			<-start
			for j := 0; j < 100; j++ {
				p.Send(Message{Type: Offer})
			}
		}()
	}
	for i := 0; i < 8; i++ {
		wg.Add(1)
		go func() { defer wg.Done(); <-start; p.Close() }()
	}
	close(start)
	done := make(chan struct{})
	go func() { wg.Wait(); close(done) }()
	waitDone(t, done)
	if p.Send(Message{Type: Offer}) {
		t.Fatal("send succeeded after close")
	}
}

func TestFullQueueClosesPeer(t *testing.T) {
	p := connectedPeer(t, "full-queue", "full-queue-test")
	for i := 0; i < cap(p.outgoing); i++ {
		if !p.Send(Message{Type: Offer}) {
			t.Fatal("queue filled too early")
		}
	}
	result := make(chan bool, 1)
	go func() { result <- p.Send(Message{Type: Offer}) }()
	select {
	case ok := <-result:
		if ok {
			t.Fatal("send to full queue succeeded")
		}
	case <-time.After(time.Second):
		t.Fatal("send blocked on full queue")
	}
	deadline := time.After(time.Second)
	for {
		p.mu.Lock()
		closed := p.closed
		p.mu.Unlock()
		if closed {
			break
		}
		select {
		case <-deadline:
			t.Fatal("peer was not closed")
		default:
			time.Sleep(time.Millisecond)
		}
	}
	// Wait for the asynchronous Close to complete before test cleanup.
	p.Close()
}

func TestBroadcastDuringRoomChanges(t *testing.T) {
	room := "concurrent-broadcast-test"
	if err := RoomHub.CreateRoom(room); err != nil {
		t.Fatal(err)
	}
	sender := connectedPeer(t, "sender", room)
	if _, err := RoomHub.Add(room, sender); err != nil {
		t.Fatal(err)
	}
	start := make(chan struct{})
	var wg sync.WaitGroup
	wg.Add(2)
	go func() {
		defer wg.Done()
		<-start
		for i := 0; i < 1000; i++ {
			sender.Broadcast(Message{Type: StateChanged})
		}
	}()
	go func() {
		defer wg.Done()
		<-start
		for i := 0; i < 1000; i++ {
			p := NewPeer(PeerInfo{PeerId: fmt.Sprintf("peer-%d", i)}, room, nil)
			p.outgoing = make(chan Message, 2048)
			if _, err := RoomHub.Add(room, p); err != nil {
				t.Errorf("add: %v", err)
				return
			}
			RoomHub.Remove(p)
		}
	}()
	close(start)
	done := make(chan struct{})
	go func() { wg.Wait(); close(done) }()
	waitDone(t, done)
}

func TestBroadcastDuringRecipientClose(t *testing.T) {
	room := "broadcast-close-test"
	if err := RoomHub.CreateRoom(room); err != nil {
		t.Fatal(err)
	}
	sender := connectedPeer(t, "sender", room)
	recipient := connectedPeer(t, "recipient", room)
	recipient.outgoing = make(chan Message, 2048)
	if _, err := RoomHub.Add(room, sender); err != nil {
		t.Fatal(err)
	}
	if _, err := RoomHub.Add(room, recipient); err != nil {
		t.Fatal(err)
	}
	start := make(chan struct{})
	var wg sync.WaitGroup
	wg.Add(2)
	go func() {
		defer wg.Done()
		<-start
		for i := 0; i < 1000; i++ {
			sender.Broadcast(Message{Type: StateChanged})
		}
	}()
	go func() { defer wg.Done(); <-start; recipient.Close() }()
	close(start)
	done := make(chan struct{})
	go func() { wg.Wait(); close(done) }()
	waitDone(t, done)
	if recipient.Send(Message{Type: Offer}) {
		t.Fatal("send to closed recipient succeeded")
	}
}

func TestDuplicateAndStalePeerRemoval(t *testing.T) {
	hub := NewHub()
	room := "duplicate-test"
	if err := hub.CreateRoom(room); err != nil {
		t.Fatal(err)
	}
	old := NewPeer(PeerInfo{PeerId: "same"}, room, nil)
	newPeer := NewPeer(PeerInfo{PeerId: "same"}, room, nil)
	if _, err := hub.Add(room, old); err != nil {
		t.Fatal(err)
	}
	if _, err := hub.Add(room, newPeer); !errors.Is(err, ErrPeerAlreadyInRoom) {
		t.Fatalf("duplicate: %v", err)
	}
	hub.Remove(old)
	// Remove deletes empty rooms, so a reconnect must recreate the room.
	if err := hub.CreateRoom(room); err != nil {
		t.Fatal(err)
	}
	if _, err := hub.Add(room, newPeer); err != nil {
		t.Fatal(err)
	}
	hub.Remove(old)
	if got := hub.Rooms[room]["same"]; got != newPeer {
		t.Fatal("stale peer removed replacement")
	}
}
