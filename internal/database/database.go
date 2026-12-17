package database

import (
	"fmt"
	"log"
	"meet_place/internal/models"
	"meet_place/internal/utils"
	"os"
	"time"

	"gorm.io/driver/sqlite"
	"gorm.io/gorm"
	"gorm.io/gorm/clause"
	"gorm.io/gorm/logger"
)

func seedTestUsers(db *gorm.DB) error {
	testUsers := []models.User{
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

func GetDBConn() (*gorm.DB, error) {
	logger := logger.New(
    log.New(os.Stdout, "\r\n", log.LstdFlags),
    logger.Config{
        SlowThreshold:             time.Second,
        LogLevel:                  logger.Info,
        IgnoreRecordNotFoundError: true,
        ParameterizedQueries:      true,
        Colorful:                  false,
    },
	)
	db, err := gorm.Open(sqlite.Open("data/users.db"), &gorm.Config{
		TranslateError: true,
		Logger: logger,
	})
	if err != nil {
		return nil, err
	}

	if err := db.AutoMigrate(&models.User{}, &models.Session{}); err != nil {
		return nil, err
	}

	if err := seedTestUsers(db); err != nil {
		return nil, err
	}

	return db, nil
}
