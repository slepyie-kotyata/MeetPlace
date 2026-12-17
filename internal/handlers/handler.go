package handlers

import (
	"context"
	"encoding/json"
	"errors"
	"log"
	"meet_place/internal/models"
	"meet_place/internal/repository"
	"net/http"
	"strings"

	"gorm.io/gorm"
	// "meet_place/internal/ws"
)

//TODO если позволит логика перенести часть ws хэндлера в этот пакет

type HandlerService struct {
	userRepo 	*repository.UserRepository
	sessionRepo *repository.SessionRepository
}

func NewHandlerService(userRepo *repository.UserRepository, sessionRepo *repository.SessionRepository) *HandlerService {
	return &HandlerService{
		userRepo: userRepo,
		sessionRepo: sessionRepo,
	}
}

func (hs *HandlerService) writeResponse(w http.ResponseWriter, message any){
	w.Header().Set("Content-Type", "application/json")
	w.WriteHeader(http.StatusOK)
	json.NewEncoder(w).Encode(message)
}

func (hs *HandlerService) authorizeAndGetUser(
	ctx context.Context, 
	w http.ResponseWriter, 
	r *http.Request,
) *models.User {
	// TODO: получить токен из строки заголовка
	authHeader := strings.Split(r.Header.Get("Authorization"), " ")
	if len(authHeader) == 1 {
		http.Error(w, "invalid credentials", http.StatusUnauthorized)
		return nil
	}
	// TODO: сравнить хэши токенов & получить пользователя
	user, err := hs.sessionRepo.FindUserByToken(ctx, authHeader[1])
	if err != nil {
		if errors.Is(err, gorm.ErrRecordNotFound) {
			http.Error(w, "invalid credentials", http.StatusUnauthorized)
			return nil
		}
		http.Error(w, "internal server error", http.StatusInternalServerError)
		log.Printf("failed to fetch record: %s", err.Error())
		return nil
	}
	return &user
}