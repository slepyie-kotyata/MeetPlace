package ws

import (
	"log"
	"sync"

	"github.com/gorilla/websocket"
)

type Peer struct {
	id			string
	name		string
	roomID		string
	conn		*websocket.Conn
	outgoing	chan Message
	once		sync.Once
	mu			sync.Mutex
	closed		bool
}

func NewPeer(peerInfo PeerInfo, roomId string, conn *websocket.Conn) *Peer {
	return &Peer{
		id: peerInfo.PeerId,
		name: peerInfo.Name,
		roomID: roomId,
		conn: conn,
		outgoing: make(chan Message, 16),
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
		go p.Close()
		return false
	}
}

func (p *Peer) Close() {
	p.once.Do(func(){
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
        log.Println("Connection closed")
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
	
	for message := range p.outgoing {
		if err := p.conn.WriteJSON(message); err != nil {
			log.Printf("Closing connection, : %s", err.Error())
			break
		}
	}
}

func (p *Peer) Read() {
	defer p.Close()

	for {
		var message Message
		err := p.conn.ReadJSON(&message)
		if err != nil {
			log.Printf("Closing connection, : %s", err.Error())
			break
		}
		RoomHub.HandleMessages(p, message)
	}
}