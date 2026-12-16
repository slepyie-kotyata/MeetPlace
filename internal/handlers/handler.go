package handlers

import (
	"encoding/json"
	"meet_place/internal/repository"
	"net/http"
	// "meet_place/internal/ws"
)

//TODO если позволит логика перенести часть ws хэндлера в этот пакет

type HandlerService struct {
	userRepo 	*repository.UserRepository
	sessionRepo *repository.SessionRepository
	// hub *ws.Hub
}

func NewHandlerService(userRepo *repository.UserRepository, sessionRepo *repository.SessionRepository) *HandlerService {
	return &HandlerService{
		userRepo: userRepo,
		sessionRepo: sessionRepo,
		// hub: hub, 
	}
}

func (hs *HandlerService) writeResponse(w http.ResponseWriter, message any){
	w.Header().Set("Content-Type", "application/json")
	w.WriteHeader(http.StatusOK)
	json.NewEncoder(w).Encode(message)
}