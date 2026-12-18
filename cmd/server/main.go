package main

import (
	"log"
	"meet_place/internal/database"
	"meet_place/internal/handlers"
	"meet_place/internal/repository"
	"meet_place/internal/routes"
	"net/http"
)

func main() {
	db, err := database.GetDBConn()
	if err != nil {
		log.Fatalf("Couldn't open database: %s", err.Error())
	}
	userRepo := repository.NewUserRepository(db)
	sessionRepo := repository.NewSessionRepository(db)

	handlerService := handlers.NewHandlerService(userRepo, sessionRepo)
	
	mux := http.NewServeMux()
	routes.RegisterAuthRoutes(mux, handlerService)
	routes.RegisterWsRoute(mux, handlerService)
	routes.RegisterRoomRoute(mux, handlerService)
	
	log.Println("server started")
	err = http.ListenAndServe(":8000", mux)
    if err != nil {
        log.Fatal(err)
    }
}
