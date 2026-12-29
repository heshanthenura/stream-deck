package config

import (
	_ "embed"
	"encoding/json"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"sync"
)

//go:embed default.json
var defaultJSON []byte

type Key struct {
	Name   string `json:"name"`
	Action string `json:"action"`
	Value  string `json:"value"`
	Cap    string `json:"cap"`

	Enabled bool `json:"enabled"`
}

type Config struct {
	Keys []Key `json:"keys"`
}

type ConfigService struct {
	mu     sync.RWMutex
	loaded bool
	path   string
	cfg    Config
}

func (s *ConfigService) GetKeys() ([]Key, error) {
	s.mu.Lock()
	defer s.mu.Unlock()
	if err := s.load(); err != nil {
		return nil, err
	}
	return append([]Key(nil), s.cfg.Keys...), nil
}

func (s *ConfigService) SaveKeys(keys []Key) error {
	s.mu.Lock()
	defer s.mu.Unlock()
	if err := s.load(); err != nil {
		return err
	}
	s.cfg.Keys = append([]Key(nil), keys...)
	return s.write()
}

func (s *ConfigService) load() error {
	if s.loaded {
		return nil
	}

	dir, err := os.UserConfigDir()
	if err != nil {
		return fmt.Errorf("find config dir: %w", err)
	}
	s.path = filepath.Join(dir, "StreamDeckGUI", "deck.json")

	data, err := os.ReadFile(s.path)
	if errors.Is(err, os.ErrNotExist) {
		if err := json.Unmarshal(defaultJSON, &s.cfg); err != nil {
			return fmt.Errorf("parse default config: %w", err)
		}
		s.loaded = true
		return s.write()
	}
	if err != nil {
		return fmt.Errorf("read config: %w", err)
	}
	if err := json.Unmarshal(data, &s.cfg); err != nil {
		return fmt.Errorf("parse %s: %w", s.path, err)
	}
	s.loaded = true
	return nil
}

func (s *ConfigService) write() error {
	if err := os.MkdirAll(filepath.Dir(s.path), 0o755); err != nil {
		return fmt.Errorf("create config dir: %w", err)
	}
	data, err := json.MarshalIndent(s.cfg, "", "  ")
	if err != nil {
		return err
	}
	tmp := s.path + ".tmp"
	if err := os.WriteFile(tmp, data, 0o644); err != nil {
		return fmt.Errorf("write config: %w", err)
	}
	return os.Rename(tmp, s.path)
}
