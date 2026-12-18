package ws

import (
	"errors"
	"log"
	"net"
	"sync"
	"time"

	"github.com/gorilla/websocket"
)

const (
	maxMessageSize = 256 * 1024
	pongWait       = 60 * time.Second
	pingInterval   = 30 * time.Second
	writeWait      = 10 * time.Second
)

type peerLimits struct {
	maxMessageSize                    int64
	pongWait, pingInterval, writeWait time.Duration
}

var defaultPeerLimits = peerLimits{maxMessageSize, pongWait, pingInterval, writeWait}

type Peer struct {
	id       string
	name     string
	roomID   string
	conn     *websocket.Conn
	outgoing chan Message
	once     sync.Once
	mu       sync.Mutex
	closed   bool
	limits   peerLimits
}

func NewPeer(peerInfo PeerInfo, roomId string, conn *websocket.Conn) *Peer {
	return &Peer{
		id:       peerInfo.PeerId,
		name:     peerInfo.Name,
		roomID:   roomId,
		conn:     conn,
		outgoing: make(chan Message, 16),
		limits:   defaultPeerLimits,
	}
}

// вспомогательный метод, не позволяющий писать в закрытый или переполненный канал
// true = сообщение попало в очередь канала
func (p *Peer) Send(message Message) bool {
	p.mu.Lock()
	if p.closed {
		p.mu.Unlock()
		return false
	}

	select {
	case p.outgoing <- message:
		// хорошое состояние
		p.mu.Unlock()
		return true
	default:
		// сюда скатываемся когда очередь заполнится
		p.mu.Unlock()
		// закрываем в отдельной горутине чтобы не мешать другим
		log.Printf("websocket outgoing queue full peer_id=%q room_id=%q", p.id, p.roomID)
		go p.Close()
		return false
	}
}

func (p *Peer) Close() {
	p.once.Do(func() {
		p.mu.Lock()
		//закрываем свой канал
		p.closed = true
		close(p.outgoing)
		p.mu.Unlock()

		RoomHub.Remove(p)

		// отправляем остальным (свой канал закрыт)
		p.Broadcast(Message{
			Type:   PeerLeft,
			PeerID: p.id,
		})

		p.conn.Close()
		log.Printf("websocket closed peer_id=%q room_id=%q", p.id, p.roomID)
	})
}

func (p *Peer) Broadcast(message Message) {
	RoomHub.mu.RLock()

	peers, ok := RoomHub.Rooms[p.roomID]
	if !ok {
		RoomHub.mu.RUnlock()
		return
	}

	recievers := make([]*Peer, 0, len(peers))
	for id, peer := range peers {
		if id != p.id {
			recievers = append(recievers, peer)
		}
	}
	RoomHub.mu.RUnlock()

	for _, peer := range recievers {
		peer.Send(message)
	}
}

func (p *Peer) Write() {
	defer p.Close()
	ticker := time.NewTicker(p.limits.pingInterval)
	defer ticker.Stop()

	for {
		select {
		case message, ok := <-p.outgoing:
			if !ok {
				return
			}
			if err := p.conn.SetWriteDeadline(time.Now().Add(p.limits.writeWait)); err != nil {
				log.Printf("websocket write deadline failed peer_id=%q room_id=%q: %v", p.id, p.roomID, err)
				return
			}
			if err := p.conn.WriteJSON(message); err != nil {
				log.Printf("websocket write failed peer_id=%q room_id=%q: %v", p.id, p.roomID, err)
				return
			}
		case <-ticker.C:
			if err := p.conn.SetWriteDeadline(time.Now().Add(p.limits.writeWait)); err != nil {
				log.Printf("websocket write deadline failed peer_id=%q room_id=%q: %v", p.id, p.roomID, err)
				return
			}
			if err := p.conn.WriteMessage(websocket.PingMessage, nil); err != nil {
				log.Printf("websocket ping failed peer_id=%q room_id=%q: %v", p.id, p.roomID, err)
				return
			}
		}
	}
}

func (p *Peer) Read() {
	defer p.Close()
	p.conn.SetReadLimit(p.limits.maxMessageSize)
	if err := p.conn.SetReadDeadline(time.Now().Add(p.limits.pongWait)); err != nil {
		log.Printf("websocket read deadline failed peer_id=%q room_id=%q: %v", p.id, p.roomID, err)
		return
	}
	p.conn.SetPongHandler(func(string) error {
		return p.conn.SetReadDeadline(time.Now().Add(p.limits.pongWait))
	})

	for {
		var message Message
		err := p.conn.ReadJSON(&message)
		if err != nil {
			reason := "read error or invalid message"
			var netErr net.Error
			var closeErr *websocket.CloseError
			if errors.As(err, &netErr) && netErr.Timeout() {
				reason = "read timeout"
			}
			if errors.As(err, &closeErr) {
				reason = "connection closed"
			}
			log.Printf("websocket read ended peer_id=%q room_id=%q reason=%q", p.id, p.roomID, reason)
			break
		}
		RoomHub.HandleMessages(p, message)
	}
}
