package routes

import (
	"meet_place/internal/handlers"
	"net/http"
)

func RegisterWsRoute(mux *http.ServeMux, hs *handlers.HandlerService) {
	mux.HandleFunc("GET /ws", hs.WsHandler)
}