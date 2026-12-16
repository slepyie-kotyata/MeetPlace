package handlers

import (
	"context"
	"encoding/json"
	"errors"
	"fmt"
	"meet_place/internal/utils"
	"net/http"
	"time"

	"gorm.io/gorm"
)

//TODO `POST /api/auth/register`;
//TODO `POST /api/auth/login`;
//TODO `POST /api/auth/logout`;
//TODO `GET /api/auth/me`.

type AuthRequest struct {
    Email    	string `json:"email" validate:"required,email"`
    Password 	string `json:"password" validate:"required,min=6,max=25,password"`
}

// POST /api/auth/register
func (hs *HandlerService) Register(w http.ResponseWriter, r *http.Request) {
	var authReq AuthRequest
	if err := json.NewDecoder(r.Body).Decode(&authReq); err != nil {
		http.Error(w, "invalid JSON payload", http.StatusBadRequest)
		return
	}
	if err := utils.Validate.Struct(authReq); err != nil {
		http.Error(w, fmt.Sprintf("invalid form: %s", err.Error()), http.StatusBadRequest)
		return
	}

	ctx, cancel := context.WithTimeout(r.Context(), 5 * time.Second)
	defer cancel()
	// TODO: проверка на существование
	if _, err := hs.userRepo.GetUser(ctx, authReq.Email); err != nil {
		http.Error(w, "user already exists", http.StatusConflict)
		return
	}
	// TODO: создание
	user, err := hs.userRepo.Create(ctx, authReq.Email, authReq.Password)
	if err != nil {
		http.Error(w, fmt.Sprintf("couldn't perform a request: %s", err.Error()), http.StatusInternalServerError)
	}
	// TODO: генерация токена
	token, err := hs.sessionRepo.Create(ctx, user.Id)
	if err != nil {
		http.Error(w, fmt.Sprintf("couldn't perform a request: %s", err.Error()), http.StatusInternalServerError)
	}
	// TODO: выдача токена
	hs.writeResponse(w, map[string]any{
		"token": token,
		"user": user,
	})
}

func (hs *HandlerService) Authenticate(w http.ResponseWriter, r *http.Request) {
	var authReq AuthRequest
	if err := json.NewDecoder(r.Body).Decode(&authReq); err != nil {
		http.Error(w, "invalid JSON payload", http.StatusBadRequest)
		return
	}

	ctx, cancel := context.WithTimeout(r.Context(), 5 * time.Second)
	defer cancel()

	//TODO: поиск пользователя
	invalidCredMsg := "invalid credentials"
	user, err := hs.userRepo.GetUser(ctx, authReq.Email)
	if err != nil {
		if errors.Is(err, gorm.ErrRecordNotFound) {
			http.Error(w, invalidCredMsg, http.StatusUnauthorized)
		}
		http.Error(w, fmt.Sprintf("couldn't perform a request: %s", err.Error()), http.StatusInternalServerError)
	}
	// TODO: сравнение пароля
	isEqual, err := utils.ComparePasswordHash(authReq.Password, user.Password)
	if err != nil {
		http.Error(w, fmt.Sprintf("couldn't perform a request: %s", err.Error()), http.StatusInternalServerError)
	}
	if !isEqual {
		http.Error(w, invalidCredMsg, http.StatusUnauthorized)
	}
	// TODO: генерация токена
	token, err := hs.sessionRepo.Create(ctx, user.Id)
	if err != nil {
		http.Error(w, fmt.Sprintf("couldn't perform a request: %s", err.Error()), http.StatusInternalServerError)
	}
	// TODO: выдача токена
	hs.writeResponse(w, map[string]any{
		"token": token,
		"user": user,
	})
}