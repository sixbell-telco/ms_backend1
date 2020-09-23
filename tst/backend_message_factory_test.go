package hmp_backend_test

import (
	"bytes"
	"encoding/binary"
	"math/rand"
	"time"

	"hmp_backend"

	"github.com/golang/protobuf/proto"
	"github.com/oklog/ulid"
)

func generateSessionID() string {
	t := time.Now().UTC()
	entropy := rand.New(rand.NewSource(t.UnixNano()))
	id := ulid.MustNew(ulid.Timestamp(t), entropy)

	return id.String()
}

func newPlayRequest(file string, payloadType int, sessionID string) *hmp_backend.Request {

	req := new(hmp_backend.Request)
	req.Type = hmp_backend.Request_PLAY
	req.IpRemote = "127.0.0.1"
	req.PortRemote = 6002
	req.SessionId = sessionID

	operation := new(hmp_backend.Request_Play_)
	play := new(hmp_backend.Request_Play)

	play.Bargein = false
	play.File = file
	operation.Play = play

	req.Operation = operation
	req.PayloadType = int32(payloadType)

	return req
}

func newPlayBargeinRequest(dtmfType hmp_backend.Request_DTMFType, payloadType int,
	sessionID string, file string) *hmp_backend.Request {
	req := new(hmp_backend.Request)
	req.IpRemote = "127.0.0.1"
	req.PortRemote = 6002
	req.IpLocal = "127.0.0.1"
	req.PortLocal = 20005
	req.Type = hmp_backend.Request_PLAY
	req.SessionId = sessionID

	operation := new(hmp_backend.Request_Play_)
	play := new(hmp_backend.Request_Play)

	play.Bargein = true
	play.BargeinMask = 14
	play.DtmfType = dtmfType

	play.File = file
	operation.Play = play
	req.Operation = operation
	req.PayloadType = int32(payloadType)

	return req
}

func newStartRecordRequest(payloadType int, sessionID string) *hmp_backend.Request {
	req := new(hmp_backend.Request)
	req.Type = hmp_backend.Request_START_RECORD
	req.IpLocal = "127.0.0.1"
	req.PortLocal = 20005
	req.SessionId = sessionID

	operation := new(hmp_backend.Request_StartRecord_)
	startRecord := new(hmp_backend.Request_StartRecord)

	startRecord.File = "rec00.wav"
	operation.StartRecord = startRecord

	req.Operation = operation
	req.PayloadType = int32(payloadType)

	return req
}

func newStartRecordCallRequest(payloadType int, sessionID string, sessionIDB string) *hmp_backend.Request {

	req := new(hmp_backend.Request)
	req.Type = hmp_backend.Request_START_RECORD_CALL
	req.IpLocal = "127.0.0.1"
	req.PortLocal = 5004
	req.SessionId = sessionID

	operation := new(hmp_backend.Request_StartRecordCall_)
	startRecordCall := new(hmp_backend.Request_StartRecordCall)

	startRecordCall.File = "rec01.wav"
	startRecordCall.SessionIdB = sessionIDB
	startRecordCall.RecordPortA = 7003
	startRecordCall.RecordPortB = 7004
	operation.StartRecordCall = startRecordCall

	req.Operation = operation
	req.PayloadType = int32(payloadType)

	return req
}

func newStartBridgeRequest(payloadType int, sessionID string, PortLocal int32, PortRemote int32) *hmp_backend.Request {
	req := new(hmp_backend.Request)
	req.Type = hmp_backend.Request_START_BRIDGE
	req.IpLocal = "127.0.0.1"
	req.PortLocal = PortLocal
	req.IpRemote = "127.0.0.1"
	req.PortRemote = PortRemote
	req.SessionId = sessionID

	return req
}

func newStartBridgeRTPRAWRequest(payloadType int, sessionID string) *hmp_backend.Request {
	req := new(hmp_backend.Request)
	req.Type = hmp_backend.Request_START_BRIDGE_RTP_RAW
	req.IpLocal = "127.0.0.1"
	req.PortLocal = 20005
	req.IpRemote = "127.0.0.1"
	req.PortRemote = 7002
	req.SessionId = sessionID

	return req
}

func newStopBridgeRequest(sessionID string) *hmp_backend.Request {
	req := new(hmp_backend.Request)
	req.Type = hmp_backend.Request_STOP_BRIDGE
	req.SessionId = sessionID

	return req
}

func newStopBridgeRequestRTPRAW(sessionID string) *hmp_backend.Request {
	req := new(hmp_backend.Request)
	req.Type = hmp_backend.Request_STOP_BRIDGE_RTP_RAW
	req.SessionId = sessionID

	return req
}

func newStopMediaRequest(sessionID string) *hmp_backend.Request {
	req := new(hmp_backend.Request)
	req.Type = hmp_backend.Request_STOP_MEDIA
	req.IpLocal = "127.0.0.1"
	req.SessionId = sessionID

	return req
}

func newStartCollectionRequest(payloadType int, dtmfType hmp_backend.Request_DTMFType, sessionID string) *hmp_backend.Request {
	req := new(hmp_backend.Request)
	req.Type = hmp_backend.Request_START_DTMF
	req.IpLocal = "127.0.0.1"
	req.PortLocal = 20005
	req.SessionId = sessionID

	operation := new(hmp_backend.Request_StartDtmf)
	startDTMF := new(hmp_backend.Request_StartDTMF)

	startDTMF.Type = dtmfType

	operation.StartDtmf = startDTMF
	req.Operation = operation
	req.PayloadType = int32(payloadType)

	return req
}

func newStopCollectionRequest(sessionID string) *hmp_backend.Request {
	req := new(hmp_backend.Request)
	req.Type = hmp_backend.Request_STOP_DTMF
	req.IpLocal = "127.0.0.1"
	req.PortLocal = 20005
	req.SessionId = sessionID

	return req
}

func newStopRecordRequest(sessionID string) *hmp_backend.Request {
	req := new(hmp_backend.Request)
	req.Type = hmp_backend.Request_STOP_RECORD
	req.IpLocal = "127.0.0.1"
	req.PortLocal = 20005
	req.SessionId = sessionID

	return req
}

func newExpectedPlayDone() *hmp_backend.Response {

	res := hmp_backend.Response{}
	res.Type = hmp_backend.Response_PLAY_DONE

	return &res
}

func newExpectedPlayError() *hmp_backend.Response {

	res := hmp_backend.Response{}
	res.Type = hmp_backend.Response_PLAY_ERROR

	return &res
}

func newExpectedStartBridgeDone() *hmp_backend.Response {

	res := hmp_backend.Response{}
	res.Type = hmp_backend.Response_START_BRIDGE_DONE

	return &res
}

func newExpectedStopBridgeDone() *hmp_backend.Response {

	res := hmp_backend.Response{}
	res.Type = hmp_backend.Response_STOP_BRIDGE_DONE

	return &res
}

func newExpectedStopMediaDone() *hmp_backend.Response {

	res := hmp_backend.Response{}
	res.Type = hmp_backend.Response_STOP_MEDIA_DONE

	return &res
}

func newExpectedPlayBargeinDone(digit int) *hmp_backend.Response {

	res := hmp_backend.Response{}
	res.Type = hmp_backend.Response_PLAY_DONE

	operation := new(hmp_backend.Response_PlayDone_)
	play := new(hmp_backend.Response_PlayDone)

	play.BargeinDigit = int32(digit)
	operation.PlayDone = play

	res.Operation = operation

	return &res
}

func newExpectedStartRecordDone() *hmp_backend.Response {

	res := hmp_backend.Response{}
	res.Type = hmp_backend.Response_START_RECORD_DONE

	return &res
}

func newExpectedStartRecordCallDone() *hmp_backend.Response {

	res := hmp_backend.Response{}
	res.Type = hmp_backend.Response_START_RECORD_CALL_DONE

	return &res
}

func newExpectedStartCollectionDone(sessionID string) *hmp_backend.Response {

	res := hmp_backend.Response{}
	res.Type = hmp_backend.Response_START_DTMF_DONE
	res.SessionId = sessionID

	return &res
}

func newExpectedStopRecordDone() *hmp_backend.Response {

	res := hmp_backend.Response{}
	res.Type = hmp_backend.Response_STOP_RECORD_DONE

	return &res
}

func newExpectedStopRecordCallDone() *hmp_backend.Response {

	res := hmp_backend.Response{}
	res.Type = hmp_backend.Response_STOP_RECORD_CALL_DONE

	return &res
}

func newExpectedStopCollectionDone(sessionID string) *hmp_backend.Response {

	res := hmp_backend.Response{}
	res.Type = hmp_backend.Response_STOP_DTMF_DONE
	res.SessionId = sessionID

	return &res
}

func newExpectedNotify(digit int) *hmp_backend.Response {

	res := hmp_backend.Response{}
	res.Type = hmp_backend.Response_NOTIFY_DTMF

	operation := new(hmp_backend.Response_NotifyDtmf_)
	notifyDone := new(hmp_backend.Response_NotifyDtmf)

	notifyDone.Digit = int32(digit)

	operation.NotifyDtmf = notifyDone
	res.Operation = operation

	return &res
}

func encode(request *hmp_backend.Request) ([]byte, error) {
	data, err := proto.Marshal(request)
	if err != nil {
		return nil, err
	}

	header := new(bytes.Buffer)
	bodyLength := len(data)
	err = binary.Write(header, binary.BigEndian, uint32(bodyLength))
	if err != nil {
		return nil, err
	}

	buffer := append(header.Bytes(), data...)

	return buffer, nil
}

func decode(buffer []byte, n int) (*hmp_backend.Response, error) {

	response := new(hmp_backend.Response)
	if err := proto.Unmarshal(buffer[4:n], response); err != nil {
		return nil, err
	}

	return response, nil
}
