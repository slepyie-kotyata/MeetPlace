package routes

import (
	"meet_place/internal/handlers"
	"net/http"
)

func RegisterAuthRoutes(mux *http.ServeMux, hs *handlers.HandlerService) {
	mux.HandleFunc("POST /auth/register", hs.Register)
	mux.HandleFunc("POST /auth/login", hs.Login)
	mux.HandleFunc("GET /auth/me", hs.InfoAboutMe)
	mux.HandleFunc("POST /auth/logout", hs.Logout)
}