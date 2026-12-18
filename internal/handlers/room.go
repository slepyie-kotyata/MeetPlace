package handlers

import (
	"context"
	"meet_place/internal/ws"
	"net/http"
	"time"
	"uuid"
)

func (hs *HandlerService) CreateRoom(w http.ResponseWriter, r *http.Request) {
	token, ok := hs.getToken(r, w)
	if !ok {
		return
	}
	
	ctx, cancel := context.WithTimeout(r.Context(), 5 * time.Second)
	defer cancel()
	
	_, ok = hs.getUser(ctx, w, token)
	if !ok {
		return
	}

	roomId := uuid.New().String()
	if err := ws.RoomHub.CreateRoom(roomId); err != nil {
		http.Error(w, err.Error(), http.StatusConflict)
		return
	}

	hs.writeResponse(w, map[string]string{
		"room_id": roomId,
	})
}