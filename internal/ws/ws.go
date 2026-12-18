package ws

import (
	"errors"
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
	peer := NewPeer(PeerInfo{PeerId: user.Id, Name: user.UserName}, roomId, conn)
	otherPeers, err := RoomHub.Add(roomId, peer)
	if err != nil {
		code := InternalError
		switch {
		case errors.Is(err, ErrPeerAlreadyInRoom):
			code = PeerAlreadyInRoom
		case errors.Is(err, ErrRoomFull):
			code = RoomFull
		}
		_ = conn.WriteJSON(Message{
			Type:    Error,
			Code:    code,
			Message: err.Error(),
		})
		_ = conn.Close()
		return
	}

	go peer.Read()
	go peer.Write()

	peer.Send(Message{
		Type: Joined,
		PeerID: peer.id,
		Peers: otherPeers,
	})
	peer.Broadcast(Message{
		Type: PeerJoined,
		PeerID: peer.id,
		Name: peer.name,
	})
	log.Println("client connected")	
}