package repository

import (
	// "context"
	"meet_place/internal/database"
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

// func (sr *SessionRepository) Create(ctx context.Context, id string) (string, error) {
// 	session := models.Session{Token: }
// }