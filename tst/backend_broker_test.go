package hmp_backend_test

import (
	"net"

	"hmp_backend"
)

func waitForResponse(conn net.Conn) (*hmp_backend.Response, error) {
	buffer := make([]byte, 4096)
	n, err := conn.Read(buffer)
	if err != nil {
		return nil, err
	}

	response, err := decode(buffer, n)
	if err != nil {
		return nil, err
	}

	return response, nil
}
