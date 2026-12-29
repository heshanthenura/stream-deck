package actions

import (
	"fmt"
	"strconv"
	"strings"
	"syscall"
)

const (
	vkF1            = 0x70
	keyeventfKeyUp  = 0x0002
	maxFunctionKeys = 24
)

var keybdEvent = syscall.NewLazyDLL("user32.dll").NewProc("keybd_event")

func pressFunctionKey(name string) error {
	n, err := strconv.Atoi(strings.TrimPrefix(strings.ToUpper(strings.TrimSpace(name)), "F"))
	if err != nil || n < 1 || n > maxFunctionKeys {
		return fmt.Errorf("invalid function key %q", name)
	}

	vk := uintptr(vkF1 + n - 1)
	keybdEvent.Call(vk, 0, 0, 0)
	keybdEvent.Call(vk, 0, keyeventfKeyUp, 0)
	return nil
}
