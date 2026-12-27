# Cat Cursor for Linux (X11)

A clean C++/Qt6 port of the upstream Windows implementation for **X11 sessions** (tested on Ubuntu 22.04, GNOME 42, X11, NVIDIA RTX 5060, three monitors, 100% scaling).

The cat follows the pointer, reacts to clicks, right clicks, middle clicks, scrolling, dragging, volume changes and shaking, plays with toys when you are away, shows speech bubbles, has sound effects, and can be skinned like the Mac/Windows versions. The normal arrow can be replaced by a dot or hidden while you type.

## Dependencies

Ubuntu/Debian:

```sh
sudo apt-get install build-essential cmake ninja-build \
    qt6-base-dev qt6-multimedia-dev libqt6opengl6-dev \
    libx11-dev libxext-dev libxfixes-dev libxss-dev libxi-dev libxcb-cursor0
```

## Build and install

```sh
cd linux
./install.sh
```

This builds the binary, installs it to `~/.local/bin/catcursor`, installs the application icon and the `Cat Cursor` menu entry. No root is needed.

Build only (into `linux/build/`):

```sh
./build.sh
```

Remove:

```sh
./uninstall.sh
```

Settings and custom styles stay in `~/.config/catcursor`. Set `CATCURSOR_DIR` to use a different folder (useful for tests).

## Use

- Launch **Cat Cursor** from the applications menu, or run `catcursor`.
- The settings window opens on start (`catcursor --settings` opens it again; raising an already running copy opens it too).
- **Ctrl + Alt + Shift + C** turns the cat on and off from anywhere.
- The settings window's Cursor tab has **Throw a ball of yarn / Put the yarn away** and **Quit Cat Cursor** buttons, because GNOME may not display a system tray. If a tray is available, it offers the same menu plus character shortcuts.
- `catcursor --background` starts the cat without opening the settings window.
- **Open when I log in** writes `~/.config/autostart/catcursor.desktop`.
- `catcursor --restore-pointer` restores the desktop cursor theme if the app was killed and left it swapped.

Other flags: `--seconds N` (quit after N seconds), `--style ID`, `--size N`, `--sheet FILE` (write a contact sheet PNG), `--icons FOLDER`.

## How it works on X11

- **Cat overlay:** one 32-bit ARGB, override-redirect, input-transparent X11 window per monitor (`XFixes` empty input region). The cat is drawn with a GLSL port of `windows/cat.hlsl` into an offscreen FBO, then composited with Qt-painted effects, toys and yarn.
- **Pointer position:** `QCursor::pos()` polled by the session timer.
- **Clicks, wheel and buttons:** XInput2 raw button events on the root window. No `/dev/input` permissions or udev rules are needed. Left-handed mode is read from `org.gnome.desktop.peripherals.mouse left-handed`.
- **Typing detection:** XScreenSaver idle time; a reset without pointer movement or clicks counts as typing. The cat steps aside when **Step aside while I type** is enabled.
- **Full-screen detection:** EWMH `_NET_ACTIVE_WINDOW` + `_NET_WM_STATE_FULLSCREEN`; the cat hides over full-screen windows.
- **Hiding the arrow:** a temporary Xcursor theme (`catcursor-dot` / `catcursor-none`) is written to `~/.icons` and set with `gsettings org.gnome.desktop.interface cursor-theme`. A separate `--pointer-guard` process restores the previous theme on normal exit, crash or SIGKILL. Only the arrow and the arrow-with-spinner are replaced; text, hand and resize cursors keep their meaning.
- **Global shortcut:** `XGrabKey` on the root window.
- **Volume reaction:** `pactl subscribe` + `pactl get-sink-volume` (PulseAudio/PipeWire's pulse bridge).
- **Text and sounds:** the upstream `Languages/*.json` and `Sounds/*.wav` assets are embedded; the interface follows the system language (English, 简体中文, 日本語, Español, Français) and more language files can be added in `~/.config/catcursor/Languages`.

## Limitations

- **X11 only.** Wayland sessions are not supported (GNOME Wayland does not expose global pointer position or global clicks to applications).
- GNOME Shell on X11 does not normally show a system tray; use the settings window and the global shortcut.
- Only arrow/spinner cursors are hidden. Applications that cache cursors at startup (Qt apps launched before the theme swap) may keep showing their old arrow until they reload.
- Touchpad two-finger scrolling and pen/tablet input are not counted as clicks or wheel events.
- Multi-monitor works (one overlay per screen); fractional scaling was not tested.
- `busy`/"loading" spinner detection from the Windows version is not implemented.
- The original emoji/picture sticker is supported; custom picture files are copied into `~/.config/catcursor`.
