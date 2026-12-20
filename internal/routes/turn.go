package routes

import (
	"meet_place/internal/handlers"
	"net/http"
)

func RegisterTurnRoute(mux *http.ServeMux, hs *handlers.HandlerService) {
	mux.HandleFunc("POST /creds", hs.GetCredentials)
}