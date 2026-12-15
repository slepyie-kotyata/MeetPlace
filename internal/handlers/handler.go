package handlers

import (
	"meet_place/internal/repository"
	// "meet_place/internal/ws"
)

//TODO если позволит логика перенести часть ws хэндлера в этот пакет

type HandlerService struct {
	userRepo *repository.UserRepository
	// hub *ws.Hub
}

func NewHandlerService(userRepo *repository.UserRepository) *HandlerService {
	return &HandlerService{
		userRepo: userRepo,
		// hub: hub, 
	}
}