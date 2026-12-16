package handlers

import (
	"context"
	"encoding/json"
	"fmt"
	"meet_place/internal/utils"
	"net/http"
	"time"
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
	if hs.userRepo.UserExists(ctx, authReq.Email) {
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
	w.WriteHeader(http.StatusOK)
	json.NewEncoder(w).Encode(map[string]any{
		"token": token,
		"user": user,
	})
}