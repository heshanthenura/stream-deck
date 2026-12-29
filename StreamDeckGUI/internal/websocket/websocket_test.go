package websocket

import (
	"testing"
	"time"
)

func TestConnect(t *testing.T) {
	s := &WebSocketService{}

	if err := s.Connect("192.168.1.103", "81"); err != nil {
		t.Fatal(err)
	}
	defer s.Disconnect()
	t.Log("connected, press a button on the deck now")

	s.conn.SetReadDeadline(time.Now().Add(15 * time.Second))
	_, msg, err := s.conn.ReadMessage()
	if err != nil {
		t.Fatal("no message: ", err)
	}
	t.Log("got: ", string(msg))
}

func TestConnectFails(t *testing.T) {
	s := &WebSocketService{}

	if err := s.Connect("127.0.0.1", "1"); err == nil {
		t.Fatal("expected an error, but it connected")
	}
}
