package models

import "time"

type Session struct {
	Token		string		`gorm:"primaryKey"`
	UserId		string		`gorm:"column:user_id;not null"`
	ExpiresAt	time.Time	`gorm:"column:expires_at;not null;index"`
	CreatedAt	time.Time	`gorm:"column:created_at;autoCreateTime"`
}