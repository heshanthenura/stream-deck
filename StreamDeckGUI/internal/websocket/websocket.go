package websocket

import (
	"encoding/json"
	"fmt"

	"github.com/gorilla/websocket"
)

type Message struct {
	Type      string `json:"t"`
	ID        int    `json:"id"`
	State     int    `json:"s"`
	Direction string `json:"d"`
}

type WebSocketService struct {
	conn      *websocket.Conn
	OnMessage func(Message) `json:"-"`
}

func (s *WebSocketService) Connect(ip string, port string) error {
	s.Disconnect()

	conn, _, err := websocket.DefaultDialer.Dial("ws://"+ip+":"+port, nil)
	if err != nil {
		return fmt.Errorf("could not connect: %w", err)
	}

	fmt.Println("[ws] connected to", ip+":"+port)
	s.conn = conn
	go s.readLoop(conn)
	return nil
}

func (s *WebSocketService) readLoop(conn *websocket.Conn) {
	for {
		_, data, err := conn.ReadMessage()
		if err != nil {
			fmt.Println("[ws] read stopped:", err)
			return
		}
		fmt.Printf("[ws] raw: %s\n", data)
		var msg Message
		if err := json.Unmarshal(data, &msg); err != nil {
			fmt.Println("[ws] bad json:", err)
			continue
		}
		if s.OnMessage != nil {
			s.OnMessage(msg)
		}
	}
}

func (s *WebSocketService) Disconnect() {
	if s.conn != nil {
		s.conn.Close()
		s.conn = nil
	}
}
