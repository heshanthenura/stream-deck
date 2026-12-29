package websocket

import (
	"fmt"

	"github.com/gorilla/websocket"
)

type WebSocketService struct {
	conn *websocket.Conn
}

func (s *WebSocketService) Connect(ip string, port string) error {
	s.Disconnect()

	conn, _, err := websocket.DefaultDialer.Dial("ws://"+ip+":"+port, nil)
	if err != nil {
		return fmt.Errorf("could not connect: %w", err)
	}

	s.conn = conn
	return nil
}

func (s *WebSocketService) Disconnect() {
	if s.conn != nil {
		s.conn.Close()
		s.conn = nil
	}
}
