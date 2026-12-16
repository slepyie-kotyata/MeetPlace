package handlers

import (
	"meet_place/internal/repository"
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