package models

import "time"

type User struct {
	Id        string    `gorm:"primaryKey"`
	Email     string    `gorm:"column:email;not null;uniqueIndex"`
	UserName  string    `gorm:"column:username;not null"`
	Password  string    `gorm:"column:password;not null"`
	CreatedAt time.Time `gorm:"autoCreateTime"`
}