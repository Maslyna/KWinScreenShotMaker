# Simple screenshot maker

An example, for KWin based env.

# Requirements

## 1. Desktop file entry (KDE + KWin)

Create the desktop file, e.g. ~/.local/share/applications/screenmaker-dev.desktop:

```
[Desktop Entry]
Type=Application
Name=QScreenShotMaker (dev)
Exec=/home/you/build/screenmaker/QScreenShotMaker
X-KDE-DBUS-Restricted-Interfaces=org.kde.KWin.ScreenShot2
NoDisplay=true
```

Update the dekstop database

`update-desktop-database ~/.local/share/applications`

## Launch through it, not by running the binary directly

```
gtk-launch screenmaker-dev
# or
kioclient exec ~/.local/share/applications/screenmaker-dev.desktop
```
