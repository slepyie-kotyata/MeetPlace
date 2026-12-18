package routes

import (
	"meet_place/internal/handlers"
	"net/http"
)

func RegisterRoomRoute(mux *http.ServeMux, hs *handlers.HandlerService) {
	mux.HandleFunc("POST /room", hs.CreateRoom)
}