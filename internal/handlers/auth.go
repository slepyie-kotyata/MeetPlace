package handlers

import (
	"context"
	"encoding/json"
	"errors"
	"fmt"
	"log"
	"meet_place/internal/models"
	"meet_place/internal/utils"
	"net/http"
	"time"

	"gorm.io/gorm"
)

//TODO `POST /api/auth/register`; ✅
//TODO `POST /api/auth/login`; ✅
//TODO `GET /api/auth/me`. ✅
//TODO `POST /api/auth/logout`; ✅

type authRequest struct {
    Email    	string `json:"email" validate:"required,email"`
    Password 	string `json:"password" validate:"required,min=6,max=25,password"`
}

type userResponse struct {
	Id			string	`json:"id"`
	Email		string	`json:"email"`
	Username	string	`json:"username"`
}
type authResponse struct {
	Token	string			`json:"token"`
	User	userResponse	`json:"user"`
}

func readAuthRequest(w http.ResponseWriter, r *http.Request) (authRequest, bool) {
    var req authRequest
    if err := json.NewDecoder(r.Body).Decode(&req); err != nil {
        http.Error(w, "invalid JSON payload", http.StatusBadRequest)
        return authRequest{}, false
    }
    return req, true
}

func (hs *HandlerService) createSessionAndRespond(ctx context.Context, w http.ResponseWriter, user models.User) {
	token, err := hs.sessionRepo.Create(ctx, user.Id)
	if err != nil {
		http.Error(w, "internal server error", http.StatusInternalServerError)
		log.Printf("failed to create record: %s", err.Error())
		return
	}
	// TODO: выдача токена
	hs.writeResponse(w, authResponse{
		Token: token,
		User: userResponse{
			Id: user.Id,
			Email: user.Email,
			Username: user.UserName,
		},
	})
}

// POST /api/auth/register
func (hs *HandlerService) Register(w http.ResponseWriter, r *http.Request) {
	authReq, ok := readAuthRequest(w, r)
	if !ok {
		return
	}
	
	if err := utils.Validate.Struct(authReq); err != nil {
		http.Error(w, fmt.Sprintf("invalid form: %s", err.Error()), http.StatusBadRequest)
		return
	}

	ctx, cancel := context.WithTimeout(r.Context(), 5 * time.Second)
	defer cancel()
	// TODO: создание
	_, err := hs.userRepo.Create(ctx, authReq.Email, authReq.Password)
	if err != nil {
		if errors.Is(err, gorm.ErrDuplicatedKey) {
			http.Error(w, "user alread exists", http.StatusConflict)
			return
		}
		http.Error(w, "internal server error", http.StatusInternalServerError)
		log.Printf("failed to create record: %s", err.Error())
		return
	}
	w.WriteHeader(http.StatusOK)
}

func (hs *HandlerService) Login(w http.ResponseWriter, r *http.Request) {
	authReq, ok := readAuthRequest(w, r)
	if !ok {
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
			return
		}
		http.Error(w, "internal server error", http.StatusInternalServerError)
		log.Printf("failed to fetch record: %s", err.Error())
		return
	}
	// TODO: сравнение пароля
	isEqual, err := utils.ComparePasswordHash(authReq.Password, user.Password)
	if err != nil {
		http.Error(w, "internal server error", http.StatusInternalServerError)
		log.Printf("failed to compare: %s", err.Error())
		return
	}
	if !isEqual {
		http.Error(w, invalidCredMsg, http.StatusUnauthorized)
		return
	}
	hs.createSessionAndRespond(ctx, w, user)
}

func (hs *HandlerService) InfoAboutMe(w http.ResponseWriter, r *http.Request) {
	token, ok := hs.getToken(r, w)
	if !ok {
		return
	}
	
	ctx, cancel := context.WithTimeout(r.Context(), 5 * time.Second)
	defer cancel()
	
	user, ok := hs.getUser(ctx, w, token)
	if !ok {
		return
	}
	
	hs.writeResponse(w, userResponse{
		Id: user.Id,
		Email: user.Email,
		Username: user.UserName,
	})
}

func (hs *HandlerService) Logout(w http.ResponseWriter, r *http.Request) {
	token, ok := hs.getToken(r, w)
	if !ok {
		return
	}

	ctx, cancel := context.WithTimeout(r.Context(), 5 * time.Second)
	defer cancel()

	if err := hs.sessionRepo.Delete(ctx, token); err != nil {
		if errors.Is(err, gorm.ErrRecordNotFound) {
			http.Error(w, "invalid credentials", http.StatusUnauthorized)
			return
		}
		http.Error(w, "internal server error", http.StatusInternalServerError)
		log.Printf("failed to delete record: %s", err.Error())
		return
	}

	// удалять Peer по token
}