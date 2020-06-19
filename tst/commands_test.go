package hmp_backend_test

import (
	"log"
	"os"
	"os/exec"
)

func sendRFC2833DTMF(digit string) {
	cmd := exec.Command("rfc2833_generator", "--digit", digit, "--port", "20005")
	cmd.Stderr = os.Stderr
	cmd.Stdout = os.Stdout
	err := cmd.Run()
	if err != nil {
		log.Fatalf("cmd.Run() '%s' failed with %s", cmd.String(), err)
	}
}
