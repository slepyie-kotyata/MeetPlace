package utils

import (
	"bytes"
	"fmt"

	"github.com/alexedwards/argon2id"
)

func HashPassword(password string) (string, error) {
	hash, err := argon2id.CreateHash(password, argon2id.DefaultParams)
	if err != nil {
		return "", fmt.Errorf("failed to hash password: %w", err)
	}
	return hash, nil
}

func ComparePasswordHash(password string, hash string) (bool, error) {
	currentHash, err := HashPassword(password)
	if err != nil {
		return false, fmt.Errorf("failed to compare passwords: %w", err)
	}
	return bytes.Equal([]byte(hash), []byte(currentHash)), nil
}
