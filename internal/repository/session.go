package repository

import (
	"context"
	"fmt"
	"meet_place/internal/models"
	"meet_place/internal/utils"
	"time"

	"gorm.io/gorm"
)

type SessionRepository struct {
	db *gorm.DB
}

func NewSessionRepository(db *gorm.DB) *SessionRepository {
	return &SessionRepository{
		db: db,
	}
}

func (sr *SessionRepository) Create(ctx context.Context, id string) (string, error) {
	token := utils.NewSessionToken()
	session := models.Session{
		Token: utils.HashSessionToken(token),
		UserId: id,
		ExpiresAt: time.Now().Add(360 * time.Hour),
	}

	if err := gorm.G[models.Session](sr.db).Create(ctx, &session); err != nil {
		return "", fmt.Errorf("failed to create session record: %s", err.Error())
	}
	return token, nil
}

func (sr *SessionRepository) Delete(ctx context.Context, token string) error {
	rowsAffected, err := gorm.G[models.Session](sr.db).Where("token = ?", utils.HashSessionToken(token)).Delete(ctx)
	if rowsAffected == 0 {
		return gorm.ErrRecordNotFound
	}
	
	if err != nil {
		return err
	}
	
	return nil
}

func (sr *SessionRepository) FindUserByToken(ctx context.Context, token string) (models.User, error) {
	users, err := gorm.G[models.User](sr.db).Raw(`SELECT u.id, u.email, u.username
        FROM sessions AS s
        JOIN users AS u ON u.id = s.user_id
        WHERE s.token = ? AND s.expires_at > ?`,
        utils.HashSessionToken(token),
        time.Now().UTC(),
    ).Find(ctx)

	if err != nil {
		return models.User{}, err
	}
	if len(users) == 0 {
		return models.User{}, gorm.ErrRecordNotFound
	}
	return users[0], nil
}