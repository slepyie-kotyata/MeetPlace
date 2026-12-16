package repository

import (
	// "context"
	"context"
	"fmt"
	"meet_place/internal/database"
	"meet_place/internal/models"
	"meet_place/internal/utils"
	"time"

	"gorm.io/gorm"
	// "meet_place/internal/models"
)

type SessionRepository struct {
	db *database.Database
}

func NewSessionRepository(dataBase *database.Database) *SessionRepository {
	return &SessionRepository{
		db: dataBase,
	}
}

func (sr *SessionRepository) Create(ctx context.Context, id string) (string, error) {
	token := utils.NewSessionToken()
	session := models.Session{
		Token: utils.HashSessionToken(token),
		UserId: id,
		ExpiresAt: time.Now().Add(360 * time.Hour),
	}

	if err := gorm.G[models.Session](sr.db.DBConn).Create(ctx, &session); err != nil {
		return "", fmt.Errorf("failed to create session record: %s", err.Error())
	}
	return token, nil
}