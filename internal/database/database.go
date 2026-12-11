package database

import (
	"context"
	"fmt"
	"meet_place/internal/utils"
	"time"

	"gorm.io/driver/sqlite"
	"gorm.io/gorm"
	"gorm.io/gorm/clause"
)

type User struct {
	Id        string    `gorm:"primaryKey"`
	Email     string    `gorm:"column:email;not null"`
	UserName  string    `gorm:"column:username;not null"`
	Password  string    `gorm:"column:password;not null"`
	CreatedAt time.Time `gorm:"autoCreateTime"`
}

func seedTestUsers(db *gorm.DB) error {
	testUsers := []User{
		{Id: "user1", Email: "testuser1@test.com", UserName: "TestUser1", Password: "abcd1"},
		{Id: "user2", Email: "testuser2@test.com", UserName: "TestUser2", Password: "abcd2"},
		{Id: "user3", Email: "testuser3@test.com", UserName: "TestUser3", Password: "abcd3"},
		{Id: "user4", Email: "testuser4@test.com", UserName: "TestUser4", Password: "abcd4"},
	}

	for i := range testUsers {
		hash, err := utils.HashPassword(testUsers[i].Password)
		if err != nil {
			return fmt.Errorf("user %s: %w", testUsers[i].Id, err)
		}
		testUsers[i].Password = hash
	}

	return db.Clauses(clause.OnConflict{
		Columns:   []clause.Column{{Name: "id"}},
		DoNothing: true,
	}).Create(&testUsers).Error
}

type Database struct {
	dbConn *gorm.DB
}

func NewDatabase() (*Database, error) {
	db, err := gorm.Open(sqlite.Open("data/users.db"), &gorm.Config{})
	if err != nil {
		return nil, err
	}

	if err := db.AutoMigrate(&User{}); err != nil {
		return nil, err
	}

	if err := seedTestUsers(db); err != nil {
		return nil, err
	}

	return &Database{
		dbConn: db,
	}, nil
}

func (d *Database) GetUserName(ctx context.Context, userId string) (string, error) {
	user, err := gorm.G[User](d.dbConn).Where("id = ?", userId).First(ctx)
	if err != nil {
		return "", err
	}
	return user.UserName, nil
}
