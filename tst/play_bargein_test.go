package hmp_backend_test

import (
	"fmt"
	"net"
	"sync"
	"testing"

	"hmp_backend"
)

func Test_Play_Bargein(t *testing.T) {
	const (
		backendIP          = "127.0.0.1"
		backendPort        = 4448
		numberOfGORoutines = 1
	)

	tests := []struct {
		name          string
		payloadType   int
		dtmfFile      string
		playFile      string
		dmtfType      hmp_backend.Request_DTMFType
		dtmf          bool
		startDigit    string
		expectedDigit int
	}{
		{
			name:          "g729 RFC2833 happy path",
			payloadType:   18,
			dtmf:          true,
			dmtfType:      hmp_backend.Request_RFC2833,
			playFile:      "bienvenidoTmpLong.wav",
			startDigit:    "1",
			expectedDigit: 1,
		},
		{
			name:          "g729 RFC2833 no dtmf",
			payloadType:   18,
			dtmf:          false,
			dmtfType:      hmp_backend.Request_RFC2833,
			playFile:      "bienvenidoTmp.wav",
			startDigit:    "1",
			expectedDigit: -1,
		},
		{
			name:          "g729 RFC2833 not stop digit",
			payloadType:   18,
			dtmf:          true,
			dmtfType:      hmp_backend.Request_RFC2833,
			playFile:      "bienvenidoTmp.wav",
			startDigit:    "4",
			expectedDigit: -1,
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

			sessionID := generateSessionID()
			request := newPlayBargeinRequest(tt.dmtfType, tt.payloadType, sessionID,
				tt.playFile)
			requestBuffer, err := encode(request)
			if err != nil {
				t.Fatalf("[ERROR] not able to encode play request[%v]", err)
			}
			_, err = conn.Write(requestBuffer)
			if err != nil {
				t.Fatalf("[ERROR] not able to send play request to backend[%v]", err)
			}

			var wg sync.WaitGroup

			if tt.dtmf {
				wg.Add(numberOfGORoutines)
				go func() {
					defer wg.Done()

					switch tt.dmtfType {
					case hmp_backend.Request_RFC2833:
						sendRFC2833DTMF(tt.startDigit)
					}
				}()
			}

			response, err := waitForResponse(conn)
			if err != nil {
				t.Fatalf("[ERROR] not able to receive play done response[%v]", err)
			}

			expectedResponse := newExpectedPlayBargeinDone(tt.expectedDigit)

			if response.GetType() != expectedResponse.GetType() {
				t.Errorf("actual response type[%d] expected response type[%d]",
					response.GetType(), expectedResponse.GetType())
			}

			if response.GetSessionId() != sessionID {
				t.Errorf("actual response sessionID[%s] expected response sessionID[%s]",
					response.GetSessionId(), sessionID)
			}

			if response.GetPlayDone().BargeinDigit != expectedResponse.GetPlayDone().BargeinDigit {
				t.Errorf("actual response bargein digit[%d] expected response bargein digit[%d]",
					response.GetPlayDone().BargeinDigit, expectedResponse.GetPlayDone().BargeinDigit)
			}

			if tt.dtmf {
				wg.Wait()
			}
		})
	}
}
