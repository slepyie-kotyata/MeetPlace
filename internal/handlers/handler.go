package handlers

import (
	"context"
	"encoding/json"
	"errors"
	"log"
	"meet_place/internal/models"
	"meet_place/internal/repository"
	"meet_place/internal/service"
	"meet_place/internal/ws"
	"net/http"
	"strings"

	"gorm.io/gorm"
	// "meet_place/internal/ws"
)
type HandlerService struct {
	userRepo    *repository.UserRepository
	sessionRepo *repository.SessionRepository
	wsManager   *ws.Manager
	turnService *service.TURNService
}

func NewHandlerService(
	userRepo *repository.UserRepository, 
	sessionRepo *repository.SessionRepository, 
	wsManager *ws.Manager,
	turnService *service.TURNService,
) *HandlerService {
	return &HandlerService{
		userRepo:    userRepo,
		sessionRepo: sessionRepo,
		wsManager:   wsManager,
		turnService: turnService,
	}
}

func (hs *HandlerService) writeResponse(w http.ResponseWriter, message any) {
	w.Header().Set("Content-Type", "application/json")
	w.WriteHeader(http.StatusOK)
	json.NewEncoder(w).Encode(message)
}

func (hs *HandlerService) getToken(r *http.Request, w http.ResponseWriter) (string, bool) {
	authHeader := strings.Split(r.Header.Get("Authorization"), " ")
	if len(authHeader) == 1 {
		http.Error(w, "invalid credentials", http.StatusUnauthorized)
		return "", false
	}
	return authHeader[1], true
}

func (hs *HandlerService) getUser(ctx context.Context, w http.ResponseWriter, token string) (models.User, bool) {
	user, err := hs.sessionRepo.FindUserByToken(ctx, token)
	if err != nil {
		if errors.Is(err, gorm.ErrRecordNotFound) {
			http.Error(w, "invalid credentials", http.StatusUnauthorized)
			return models.User{}, false
		}
		http.Error(w, "internal server error", http.StatusInternalServerError)
		log.Printf("failed to fetch record: %s", err.Error())
		return models.User{}, false
	}
	return user, true
}
