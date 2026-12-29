//go:build !windows

package actions

import "errors"

func pressFunctionKey(name string) error {
	return errors.New("function keys are only supported on Windows")
}
