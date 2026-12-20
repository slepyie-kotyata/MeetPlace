package service

import (
	"crypto/hmac"
	"crypto/sha1"
	"encoding/base64"
	"fmt"
	"time"
)

type TURNConfig struct {
    URL          string
    SharedSecret string
    CredentialTTL time.Duration
}

type TURNService struct {
    config TURNConfig
}

type TURNCredentials struct {
	Username	string		`json:"username"`
	Credential	string		`json:"credential"`
	ExpiresAt	time.Time	`json:"expires_at"`
}

func (ts *TURNService) GetCredentials(userID string) TURNCredentials {
	expiresAt := time.Now().UTC().Add(ts.config.CredentialTTL)
    username := fmt.Sprintf("%d:%s", expiresAt.Unix(), userID)
    
    mac := hmac.New(sha1.New, []byte(ts.config.SharedSecret))
    mac.Write([]byte(username))
	
    return TURNCredentials{
    	Username: username,
     	Credential: base64.StdEncoding.EncodeToString(mac.Sum(nil)),
      	ExpiresAt: expiresAt,
    }
}