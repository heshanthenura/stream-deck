package actions

import (
	"fmt"

	"streamdeckgui/internal/audio"
	"streamdeckgui/internal/websocket"
)

const volumeStep = 2

type Actions struct {
	Audio *audio.AudioService
}

func (a *Actions) Handle(msg websocket.Message) {
	switch msg.Type {
	case "hello":
		fmt.Println("[actions] deck says hello")
	case "enc":
		a.encoder(msg.Direction)
	default:
		fmt.Printf("[actions] unknown message: %+v\n", msg)
	}
}

func (a *Actions) encoder(dir string) {
	vol, err := a.Audio.GetVolume()
	if err != nil {
		report("get volume", err)
		return
	}
	switch dir {
	case "+":
		vol += volumeStep
	case "-":
		vol -= volumeStep
	default:
		return
	}
	vol = max(0, min(100, vol))
	report("set volume", a.Audio.SetVolume(vol))
}

func report(what string, err error) {
	if err != nil {
		fmt.Printf("[actions] %s failed: %v\n", what, err)
	}
}
