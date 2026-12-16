package main

import (
	"log"
	"meet_place/internal/database"
	"meet_place/internal/handlers"
	"meet_place/internal/repository"
	"meet_place/internal/routes"
	"meet_place/internal/ws"
	"net/http"
)

func main() {
	db, err := database.NewDatabase()
	if err != nil {
		log.Fatalf("Couldn't open database: %s", err.Error())
	}
	userRepo := repository.NewUserRepository(db)
	sessionRepo := repository.NewSessionRepository(db)
	
	wsService := ws.NewWsService(db)
	handlerService := handlers.NewHandlerService(userRepo, sessionRepo)
	
	mux := http.NewServeMux()
	mux.HandleFunc("GET /ws", wsService.WsHandler)
	routes.RegisterAuthRoutes(mux, handlerService)
	
	log.Println("server started")
	err = http.ListenAndServe(":8000", mux)
    if err != nil {
        log.Fatal(err)
    }
}
