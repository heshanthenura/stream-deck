package main

import (
	_ "embed"
	"os"

	"github.com/wailsapp/wails/v3/pkg/application"
	"github.com/wailsapp/wails/v3/pkg/events"
)

//go:embed build/windows/icon.ico
var trayIcon []byte

func instanceID() string {
	id := "com.hefttech.streamdeckgui"
	if os.Getenv("FRONTEND_DEVSERVER_URL") != "" {
		id += ".dev"
	}
	return id
}

func showWindow(window *application.WebviewWindow) {
	if window == nil {
		return
	}
	window.Show()
	window.UnMinimise()
	window.Focus()
}

func setupTray(app *application.App, window *application.WebviewWindow) {
	window.RegisterHook(events.Common.WindowClosing, func(e *application.WindowEvent) {
		window.Hide()
		e.Cancel()
	})

	menu := app.NewMenu()
	menu.Add("Open").OnClick(func(*application.Context) { showWindow(window) })
	menu.AddSeparator()
	menu.Add("Quit").OnClick(func(*application.Context) { app.Quit() })

	tray := app.SystemTray.New()
	tray.SetIcon(trayIcon)
	tray.SetTooltip("Stream Deck")
	tray.SetMenu(menu)
	tray.OnClick(func() { showWindow(window) })
}
