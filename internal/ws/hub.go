package ws

import (
	"errors"
	"fmt"
	"sync"
)

var (
	ErrPeerAlreadyInRoom = errors.New("peer is already in the room")
	ErrRoomFull          = errors.New("room is full (max 4)")
	ErrRoomAlreadyExists = errors.New("room already exists")
	ErrRoomNotFound		 = errors.New("room not found")
)

type Hub struct {
	mu    sync.RWMutex
	Rooms map[string]map[string]*Peer
}

func NewHub() *Hub {
	return &Hub{
		mu:    sync.RWMutex{},
		Rooms: make(map[string]map[string]*Peer),
	}
}

var RoomHub = NewHub()

func (h *Hub) CreateRoom(roomId string) error {
	defer h.mu.Unlock()
	h.mu.Lock()
	if _, ok := h.Rooms[roomId]; ok {
		return ErrRoomAlreadyExists
	}
	h.Rooms[roomId] = make(map[string]*Peer, 4)
	return nil
}

func (h *Hub) HandleMessages(peer *Peer, message Message) {
	switch message.Type {
	case Offer, Answer, Ice:
		h.mu.RLock()
		target, ok := h.Rooms[peer.roomID][message.TargetID]
		h.mu.RUnlock()
		
		if !ok {
			peer.Send(Message{
				Type:    Error,
				Code:    PeerNotFound,
				Message: fmt.Sprintf("peer %s not found", message.TargetID),
			})
			return
		}
		message.PeerID = peer.id
		target.Send(message)
	case StateChanged:
		message.PeerID = peer.id
		peer.Broadcast(message)
	default:
		peer.Send(Message{
			Type:    Error,
			Code:    UnknownType,
			Message: fmt.Sprintf("Uknown command %s", message.Type),
		})
	}
}

func (h *Hub) Remove(peer *Peer) {
	defer h.mu.Unlock()
	h.mu.Lock()

	room, ok := h.Rooms[peer.roomID]
	if !ok {
		return
	}

	if current, exists := room[peer.id]; exists && current == peer {
		delete(room, peer.id)
		if len(room) == 0 {
			delete(h.Rooms, peer.roomID)
		}
	}
}

func (h *Hub) Add(roomId string, peer *Peer) ([]PeerInfo, error) {
	defer h.mu.Unlock()
	h.mu.Lock()

	peers, ok := h.Rooms[roomId]
	if !ok {
		return []PeerInfo{}, ErrRoomNotFound
	}
	if _, exists := peers[peer.id]; exists {
		return nil, ErrPeerAlreadyInRoom
	}
	if len(peers) == 4 {
		return nil, ErrRoomFull
	}

	others := make([]PeerInfo, 0, len(peers))
	for _, peer := range peers {
		others = append(others, PeerInfo{PeerId: peer.id, Name: peer.name})
	}
	peers[peer.id] = peer
	return others, nil
}
