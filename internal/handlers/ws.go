package handlers

import (
	"context"
	"log"
	"meet_place/internal/ws"
	"net/http"
	"time"

	"github.com/gorilla/websocket"
)

var upgrader = websocket.Upgrader{
	ReadBufferSize: 1024,
	WriteBufferSize: 1024,
	CheckOrigin: func(r *http.Request) bool {
		return true
	},
}

func (hs *HandlerService) WsHandler(w http.ResponseWriter, r *http.Request) {
	token, ok := hs.getToken(r, w)
	if !ok {
		return
	}
	
	ctx, cancel := context.WithTimeout(r.Context(), 5 * time.Second)
	defer cancel()

	user, ok := hs.getUser(ctx, w, token)
	if !ok {
		return
	}

	roomId := r.URL.Query().Get("room_id")
	conn, err := upgrader.Upgrade(w, r, nil)
	if err != nil {		
		log.Printf("Upgrade error: %s", err.Error())
		return
	}

	ws.CreateAndConnectPeer(conn, user, roomId)
}
