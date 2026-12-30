package audio

import (
	"fmt"

	"github.com/itchyny/volume-go"
)

type AudioService struct{}

func (s *AudioService) GetVolume() (int, error) {
	return volume.GetVolume()
}

func (s *AudioService) SetVolume(level int) error {
	if level < 0 || level > 100 {
		return fmt.Errorf("volume must be between 0 and 100, got %d", level)
	}
	return volume.SetVolume(level)
}

func (s *AudioService) GetMuted() (bool, error) {
	return volume.GetMuted()
}

func (s *AudioService) ToggleMute() (bool, error) {
	muted, err := volume.GetMuted()
	if err != nil {
		return false, err
	}
	if muted {
		err = volume.Unmute()
	} else {
		err = volume.Mute()
	}
	return !muted, err
}
