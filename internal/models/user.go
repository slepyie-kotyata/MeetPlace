package models

import "time"

type User struct {
	Id        string    `json:"id" gorm:"primaryKey"`
	Email     string    `json:"email" gorm:"column:email;not null;uniqueIndex"`
	UserName  string    `json:"user_name" gorm:"column:username;not null"`
	Password  string    `json:"-" gorm:"column:password;not null"`
	CreatedAt time.Time `json:"-" gorm:"autoCreateTime"`
}