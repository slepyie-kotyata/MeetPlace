package ws

import (
	"context"
	"errors"
	"log"
	"meet_place/internal/models"
	"sync"
	"time"

	"github.com/gorilla/websocket"
)

// Manager owns the lifetime of upgraded WebSocket connections.
type Manager struct {
	mu       sync.Mutex
	stopping bool
	peers    map[*Peer]struct{}
	wg       sync.WaitGroup
}

func NewManager() *Manager { return &Manager{peers: make(map[*Peer]struct{})} }

func (m *Manager) Shutdown(ctx context.Context) error {
	m.mu.Lock()
	m.stopping = true
	peers := make([]*Peer, 0, len(m.peers))
	for p := range m.peers {
		peers = append(peers, p)
	}
	m.mu.Unlock()
	for _, p := range peers {
		go p.Close()
	}
	done := make(chan struct{})
	go func() { m.wg.Wait(); close(done) }()
	select {
	case <-done:
		return nil
	case <-ctx.Done():
		return ctx.Err()
	}
}

func (m *Manager) CreateAndConnectPeer(conn *websocket.Conn, user models.User, roomId string) {
	peer := NewPeer(PeerInfo{PeerId: user.Id, Name: user.UserName}, roomId, conn)
	m.mu.Lock()
	if m.stopping {
		m.mu.Unlock()
		_ = conn.Close()
		return
	}
	otherPeers, err := RoomHub.Add(roomId, peer)
	if err != nil {
		m.mu.Unlock()
		code := InternalError
		switch {
		case errors.Is(err, ErrPeerAlreadyInRoom):
			code = PeerAlreadyInRoom
		case errors.Is(err, ErrRoomFull):
			code = RoomFull
		}
		_ = conn.SetWriteDeadline(time.Now().Add(writeWait))
		_ = conn.WriteJSON(Message{
			Type:    Error,
			Code:    code,
			Message: err.Error(),
		})
		_ = conn.Close()
		return
	}
	m.peers[peer] = struct{}{}
	m.wg.Add(1)
	m.mu.Unlock()

	go func() {
		var loops sync.WaitGroup
		loops.Add(2)
		go func() { defer loops.Done(); peer.Read() }()
		go func() { defer loops.Done(); peer.Write() }()
		loops.Wait()
		m.mu.Lock()
		delete(m.peers, peer)
		m.mu.Unlock()
		m.wg.Done()
	}()

	if !peer.Send(Message{
		Type:   Joined,
		PeerID: peer.id,
		Peers:  otherPeers,
	}) {
		return
	}
	peer.Broadcast(Message{
		Type:   PeerJoined,
		PeerID: peer.id,
		Name:   peer.name,
	})
	log.Printf("websocket connected peer_id=%q room_id=%q", peer.id, peer.roomID)
}
