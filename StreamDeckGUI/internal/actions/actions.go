package actions

import (
	"fmt"

	"streamdeckgui/internal/audio"
	"streamdeckgui/internal/config"
	"streamdeckgui/internal/websocket"
)

const volumeStep = 2

type Actions struct {
	Audio  *audio.AudioService
	Config *config.ConfigService

	OnVolume func(level int)  `json:"-"`
	OnMuted  func(muted bool) `json:"-"`
}

func (a *Actions) Handle(msg websocket.Message) {
	switch msg.Type {
	case "hello":
		fmt.Println("[actions] deck says hello")
	case "btn":
		if msg.State == 1 {
			a.button(msg.ID)
		}
	case "enc":
		a.encoder(msg.Direction)
	default:
		fmt.Printf("[actions] unknown message: %+v\n", msg)
	}
}

func (a *Actions) TestKey(id int) {
	a.button(id)
}

func (a *Actions) button(id int) {
	keys, err := a.Config.GetKeys()
	if err != nil {
		report("load keys", err)
		return
	}
	if id < 0 || id >= len(keys) {
		fmt.Printf("[actions] button %d has no key in config\n", id)
		return
	}

	if !keys[id].Enabled {
		fmt.Printf("[actions] button %d is disabled\n", id)
		return
	}

	switch keys[id].Action {
	case "":
		fmt.Printf("[actions] button %d has no action\n", id)
	case "mute":
		muted, err := a.Audio.ToggleMute()
		report("toggle mute", err)
		fmt.Printf("[actions] button %d: muted=%v\n", id, muted)
		if err == nil && a.OnMuted != nil {
			a.OnMuted(muted)
		}
	case "fkey":
		report("press "+keys[id].Value, pressFunctionKey(keys[id].Value))
		fmt.Printf("[actions] button %d: pressed %s\n", id, keys[id].Value)
	default:
		fmt.Printf("[actions] button %d: action %q not implemented yet\n", id, keys[id].Action)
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
	err = a.Audio.SetVolume(vol)
	report("set volume", err)
	if err == nil && a.OnVolume != nil {
		a.OnVolume(vol)
	}
}

func report(what string, err error) {
	if err != nil {
		fmt.Printf("[actions] %s failed: %v\n", what, err)
	}
}
