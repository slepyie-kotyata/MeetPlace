package main

import (
	"context"
	"errors"
	"log"
	"meet_place/internal/database"
	"meet_place/internal/handlers"
	"meet_place/internal/repository"
	"meet_place/internal/routes"
	"meet_place/internal/service"
	"meet_place/internal/ws"
	"net/http"
	"os/signal"
	"syscall"
	"time"
)

func main() {
	db, err := database.GetDBConn()
	if err != nil {
		log.Fatalf("Couldn't open database: %s", err.Error())
	}
	userRepo := repository.NewUserRepository(db)
	sessionRepo := repository.NewSessionRepository(db)

	wsManager := ws.NewManager()
	turnService, err := service.CreateTURNService()
	if err != nil {
		// log.Fatal(err.Error())
		log.Println(err.Error())
	}
	
	handlerService := handlers.NewHandlerService(userRepo, sessionRepo, wsManager, turnService)

	mux := http.NewServeMux()
	routes.RegisterAuthRoutes(mux, handlerService)
	routes.RegisterWsRoute(mux, handlerService)
	routes.RegisterRoomRoute(mux, handlerService)
	routes.RegisterTurnRoute(mux, handlerService)

	server := &http.Server{Addr: ":8000", Handler: mux}
	ctx, stop := signal.NotifyContext(context.Background(), syscall.SIGINT, syscall.SIGTERM)
	defer stop()
	errs := make(chan error, 1)
	go func() { errs <- server.ListenAndServe() }()
	log.Println("server started")
	select {
	case err = <-errs:
		if !errors.Is(err, http.ErrServerClosed) {
			log.Printf("server failed: %v", err)
		}
	case <-ctx.Done():
		log.Println("server shutting down")
	}
	shutdownCtx, cancel := context.WithTimeout(context.Background(), 10*time.Second)
	defer cancel()
	wsDone := make(chan error, 1)
	go func() { wsDone <- wsManager.Shutdown(shutdownCtx) }()
	if err := server.Shutdown(shutdownCtx); err != nil {
		log.Printf("HTTP shutdown: %v", err)
		_ = server.Close()
	}
	if err := <-wsDone; err != nil {
		log.Printf("WebSocket shutdown: %v", err)
	}
}
