package handlers

import (
	"context"
	"net/http"
	"time"
)

func (hs *HandlerService) GetCredentials(w http.ResponseWriter, r *http.Request) {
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

	hs.writeResponse(w, hs.turnService.GetCredentials(user.Id))
}