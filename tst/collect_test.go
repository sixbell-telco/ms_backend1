package hmp_backend_test

import (
	"fmt"
	"net"
	"sync"
	"testing"

	"hmp_backend"
)

func checkNotifies(conn net.Conn, t *testing.T) {
	const (
		numberOfDigitsToReceive = 6
		digitOffset             = 1
	)

	for i := 0; i < numberOfDigitsToReceive; i++ {
		response, err := waitForResponse(conn)
		if err != nil {
			t.Fatalf("[ERROR] not able to receive stop collection  done response[%v]", err)
		}

		expectedResponse := newExpectedNotify(i + digitOffset)

		if response.GetType() != expectedResponse.GetType() {
			t.Errorf("actual response type[%d] expected response type[%d]",
				response.GetType(), expectedResponse.GetType())
		}

		if response.GetNotifyDtmf().Digit != expectedResponse.GetNotifyDtmf().Digit {
			t.Errorf("actual response digit[%d] expected response digit[%d]",
				response.GetNotifyDtmf().Digit, expectedResponse.GetNotifyDtmf().Digit)
		}

	}
}

func Test_Collect(t *testing.T) {
	const (
		backendIP          = "127.0.0.1"
		backendPort        = 4448
		timeCollectingDTMF = 2
		numberOfGORoutines = 1
		fileDTMF           = "123456.wav"
	)

	tests := []struct {
		name        string
		payloadType int
		dmtfType    hmp_backend.Request_DTMFType
	}{
		{
			name:        "g729 RFC2833",
			payloadType: 18,
			dmtfType:    hmp_backend.Request_RFC2833,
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
			request := newStartCollectionRequest(tt.payloadType, tt.dmtfType, sessionID)
			requestBuffer, err := encode(request)
			if err != nil {
				t.Fatalf("[ERROR] not able to encode start collection request[%v]", err)
			}

			_, err = conn.Write(requestBuffer)
			if err != nil {
				t.Fatalf("[ERROR] not able to send encode start collection request to backend[%v]", err)
			}

			/************************checking notifies DTMF reception****************/
			var wg sync.WaitGroup
			wg.Add(numberOfGORoutines)

			go func() {
				defer wg.Done()

				switch tt.dmtfType {
				case hmp_backend.Request_RFC2833:
					sendRFC2833DTMF("1")

				}
			}()

			checkNotifies(conn, t)

			wg.Wait()
			/************************************************************************/

			request = newStopCollectionRequest(request.SessionId)
			requestBuffer, err = encode(request)
			if err != nil {
				t.Fatalf("[ERROR] not able to encode stop collection request[%v]", err)
			}

			_, err = conn.Write(requestBuffer)
			if err != nil {
				t.Fatalf("[ERROR] not able to send encode stop collection request to backend[%v]", err)
			}

			response, err := waitForResponse(conn)
			if err != nil {
				t.Fatalf("[ERROR] not able to receive stop collection  done response[%v]", err)
			}

			expectedResponse := newExpectedStopCollectionDone(request.SessionId)

			if response.GetType() != expectedResponse.GetType() {
				t.Errorf("actual response type[%d] expected response type[%d]",
					response.GetType(), expectedResponse.GetType())
			}
			if response.GetSessionId() != sessionID {
				t.Errorf("actual response sessionID[%s] expected response sessionID[%s]",
					response.GetSessionId(), sessionID)
			}
		})
	}
}
