package utils

import (
	"regexp"

	"github.com/go-playground/validator/v10"
)

var (
    letterRegex  = regexp.MustCompile(`[a-zA-Z]`)
    digitRegex   = regexp.MustCompile(`[0-9]`)
    specialRegex = regexp.MustCompile(`[^a-zA-Z0-9\s]`)
    Validate = newValidator()
)

func newValidator() *validator.Validate {
    v := validator.New()
    v.RegisterValidation("password", func(fl validator.FieldLevel) bool {
        password := fl.Field().String()

        return letterRegex.MatchString(password) && 
        	digitRegex.MatchString(password) && 
         	specialRegex.MatchString(password)
    })
    return v
}