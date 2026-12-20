package service

import (
	"crypto/hmac"
	"crypto/sha1"
	"encoding/base64"
	"errors"
	"fmt"
	"os"
	"strings"
	"time"
)

const (
	TurnSharedSecret = "TURN_SHARED_SECRET"
	TurnUrl = "TURN_URL"
	TurnCredentialTTL = "TURN_CREDENTIAL_TTL"
)

type TURNConfig struct {
    URL          string
    SharedSecret string
    CredentialTTL time.Duration
}

func CreateTURNService() (*TURNService, error) {
	url, exists1 := os.LookupEnv(TurnUrl)
    ttl, exists2 := os.LookupEnv(TurnCredentialTTL)
    secret, exists3 := os.LookupEnv(TurnSharedSecret)
	
    var missing []string
	
    if !exists1 {
        missing = append(missing, TurnUrl)
    }
    if !exists2 {
        missing = append(missing, TurnCredentialTTL)
    }
    if !exists3 {
        missing = append(missing, TurnSharedSecret)
    }
	
    if len(missing) > 0 {
        return nil, fmt.Errorf("missing environment variables: %s", strings.Join(missing, ", "))
    }

	credentialTTL, err := time.ParseDuration(ttl)
    if err != nil {
        return nil, fmt.Errorf("invalid TURN credential TTL: %w", err)
    }
	
    if credentialTTL <= 0 {
        return nil, errors.New("TURN credential TTL must be positive")
    }

	return &TURNService{
		config: TURNConfig{
			URL: url,
			SharedSecret: secret,
			CredentialTTL: credentialTTL,
		},
	}, nil
}

type TURNService struct {
    config TURNConfig
}

type TURNCredentials struct {
	URL        	string    	`json:"url"`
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
    	URL: ts.config.URL,
    	Username: username,
     	Credential: base64.StdEncoding.EncodeToString(mac.Sum(nil)),
      	ExpiresAt: expiresAt,
    }
}