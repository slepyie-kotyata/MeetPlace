package handlers

import (
	"encoding/json"
	"fmt"
	"meet_place/internal/utils"
	"net/http"
)

//TODO `POST /api/auth/register`;
//TODO `POST /api/auth/login`;	// "meet_place/internal/models"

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
		w.WriteHeader(http.StatusBadRequest)
		json.NewEncoder(w).Encode(map[string]string{
			"message": "invalid JSON payload",
		})
		return
	}

	if err := utils.Validate.Struct(authReq); err != nil {
		w.WriteHeader(http.StatusBadRequest)
		json.NewEncoder(w).Encode(map[string]string{
			"message": fmt.Sprintf("invalid form: %s", err.Error()),
		})
		return
	}
	// TODO: проверка на существование
	// TODO: создание
	// TODO: генерация токена
	// TODO: выдача токена
}