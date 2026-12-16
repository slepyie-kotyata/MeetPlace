package repository

import (
	"context"
	"fmt"
	"meet_place/internal/database"
	"meet_place/internal/models"
	"meet_place/internal/utils"
	"strings"
	"uuid"

	"gorm.io/gorm"
)

type UserRepository struct {
	db *database.Database
}

func NewUserRepository(dataBase *database.Database) *UserRepository {
	return &UserRepository{
		db: dataBase,
	}
}

func (ur *UserRepository) Create(ctx context.Context, email string, password string) (models.User, error) {
	username := strings.Split(email, "@")
	password, err := utils.HashPassword(password)
	if err != nil {
		return models.User{}, fmt.Errorf("failed to create user record: %s", err.Error())
	}
	user := models.User{
		Id: uuid.New().String(),
		Email: email,
		UserName: username[0],
		Password: password,
	}
	
	if err = gorm.G[models.User](ur.db.DBConn).Create(ctx, &user); err != nil {
		return models.User{}, fmt.Errorf("failed to create user record: %s", err.Error())
	}
	return user, nil
}

func (ur *UserRepository) GetUser(ctx context.Context, email string) (models.User, error) {
	user, err := gorm.G[models.User](ur.db.DBConn).Where("email = ?", email).First(ctx)
	if err != nil {
		return models.User{}, err
	}
	return user, nil
}