package ws

import (
	"log"
	"meet_place/internal/models"
	"net/http"

	"github.com/gorilla/websocket"
)

var upgrader = websocket.Upgrader{
	ReadBufferSize: 1024,
	WriteBufferSize: 1024,
	CheckOrigin: func(r *http.Request) bool {
		return true
	},
}

func CreateAndConnectPeer(conn *websocket.Conn, user models.User, roomId string) {
	peer := NewPeer(user.Id, user.UserName, roomId, conn)
	otherPeers, err := hub.Add(roomId, peer)
	if err != nil {
		_ = conn.WriteJSON(Message{
			Type: Error,
			Code: RoomFull,
			Message: err.Error(),
		})
		conn.Close()
		return
	}

	go peer.Read()
	go peer.Write()

	peer.outgoing <- Message{
		Type: Joined,
		PeerID: peer.id,
		Peers: otherPeers,
	}
	
	peer.Broadcast(Message{
		Type: PeerJoined,
		PeerID: peer.id,
		Name: peer.name,
	})
	
	log.Println("client connected")	
}