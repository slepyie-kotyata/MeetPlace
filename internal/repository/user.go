package repository

import (
	"meet_place/internal/database"
	// "meet_place/internal/models"
)

type UserRepository struct {
	dataBase *database.Database
}

func NewUserRepository(dataBase *database.Database) *UserRepository {
	return &UserRepository{
		dataBase: dataBase,
	}
}

// func (ur *UserRepository) Create(email string, password string) error {
	
// }

// func (ur *UserRepository) UserExists(email string) bool {
	
// }