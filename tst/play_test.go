package hmp_backend_test

import (
	"fmt"
	"net"
	"testing"
	"time"

	"hmp_backend"
)

func Test_Play(t *testing.T) {
	const (
		backendIP   = "127.0.0.1"
		backendPort = 4448
	)

	tests := []struct {
		name             string
		payloadType      int
		fileName         string
		expectedResponse *hmp_backend.Response
	}{
		{
			name:             "g729",
			payloadType:      18,
			fileName:         "bienvenidoTmp.wav",
			expectedResponse: newExpectedPlayDone(),
		},
		{
			name:             "no audio g729",
			payloadType:      18,
			fileName:         "no_audio.wav",
			expectedResponse: newExpectedPlayError(),
		},
	}

	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {

			var conn net.Conn
			var err error

			endpoint := fmt.Sprintf("%s:%d", backendIP, backendPort)
			conn, err = net.Dial("tcp", endpoint)
			if err != nil {
				t.Fatalf("[ERROR] not able to connect[%v]", err)
			}
			defer conn.Close()

			/*******************************************************************/

			sessionID := generateSessionID()
			request := newPlayRequest(tt.fileName, tt.payloadType, sessionID)
			requestBuffer, err := encode(request)
			if err != nil {
				t.Fatalf("[ERROR] not able to encode play request[%v]", err)
			}

			_, err = conn.Write(requestBuffer)
			if err != nil {
				t.Fatalf("[ERROR] not able to send play request to backend[%v]", err)
			}

			response, err := waitForResponse(conn)
			if err != nil {
				t.Fatalf("[ERROR] not able to receive play done response[%v]", err)
			}

			if response.GetType() != tt.expectedResponse.GetType() {
				t.Errorf("actual response type[%d] expected response type[%d]",
					response.GetType(), tt.expectedResponse.GetType())
			}

			if response.GetSessionId() != sessionID {
				t.Errorf("actual response sessionID[%s] expected response sessionID[%s]",
					response.GetSessionId(), sessionID)
			}

			if response.GetPlayDone() != nil {
				t.Errorf("actual response has payload[%v] expected response payload is nil",
					response.GetPlayDone())
			}
		})
	}
}

func Test_Play_HangUp(t *testing.T) {
	const (
		backendIP   = "127.0.0.1"
		backendPort = 4448
	)

	tests := []struct {
		name             string
		payloadType      int
		fileName         string
		expectedResponse *hmp_backend.Response
	}{
		{
			name:             "g729",
			payloadType:      18,
			fileName:         "bienvenidoTmp.wav",
			expectedResponse: newExpectedPlayDone(),
		},
	}

	for _, tt := range tests {
		t.Run(tt.name, func(t *testing.T) {

			var conn net.Conn
			var err error

			endpoint := fmt.Sprintf("%s:%d", backendIP, backendPort)
			conn, err = net.Dial("tcp", endpoint)
			if err != nil {
				t.Fatalf("[ERROR] not able to connect[%v]", err)
			}
			defer conn.Close()

			/*******************************************************************/

			sessionID := generateSessionID()
			request := newPlayRequest(tt.fileName, tt.payloadType, sessionID)
			requestBuffer, err := encode(request)
			if err != nil {
				t.Fatalf("[ERROR] not able to encode play request[%v]", err)
			}

			_, err = conn.Write(requestBuffer)
			if err != nil {
				t.Fatalf("[ERROR] not able to send play request to backend[%v]", err)
			}

			time.Sleep(time.Second * 1)

			request = newStopMediaRequest(sessionID)
			requestBuffer, err = encode(request)
			if err != nil {
				t.Fatalf("[ERROR] not able to encode play request[%v]", err)
			}

			_, err = conn.Write(requestBuffer)
			if err != nil {
				t.Fatalf("[ERROR] not able to send play request to backend[%v]", err)
			}

			response, err := waitForResponse(conn)
			if err != nil {
				t.Fatalf("[ERROR] not able to receive play done response[%v]", err)
			}

			if response.GetType() != tt.expectedResponse.GetType() {
				t.Errorf("actual response type[%d] expected response type[%d]",
					response.GetType(), tt.expectedResponse.GetType())
			}

			if response.GetSessionId() != sessionID {
				t.Errorf("actual response sessionID[%s] expected response sessionID[%s]",
					response.GetSessionId(), sessionID)
			}

			if response.GetPlayDone() != nil {
				t.Errorf("actual response has payload[%v] expected response payload is nil",
					response.GetPlayDone())
			}
		})
	}
}
