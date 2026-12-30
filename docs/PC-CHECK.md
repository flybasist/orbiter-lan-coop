**English** · [Русский](ru/PC-CHECK.md)

# Computer check

For a person with a Windows 10 or 11 computer and a graphics card. **You do not have to know Orbiter or be able
to fly:** you install the program, start three ready scenes, look at the picture and send the result.
It takes about 30 minutes, not counting the download.

Orbiter is a free space simulator. OLC is a plugin for it: it lets people fly together over a local
network. We have checked it only on virtual machines and want to know how it behaves on a real
computer with a graphics card.

Club members: do this check on **every** computer before the tests in space
([TEST-PROCEDURE.md](TEST-PROCEDURE.md)).

## 1. Installation

As in [PACKAGE.md](PACKAGE.md), section 2. Below we assume that the program is in `C:\OLC`.

## 2. What to check

In the Launchpad window the scenes are in folders on the "Scenarios" tab. Choose a scene and press
"Launch Orbiter". Loading takes up to a minute. To finish, close the window with the picture: the
Launchpad appears again.

To look around in any scene, hold the **right mouse button** and move the mouse; the wheel moves closer
and farther. The `F1` key switches between the outside view and the cockpit.

### C1. Start

Start `C:\OLC\Orbiter.exe`. Find "OLC - LAN co-op" on the "Extra" tab.

**Expected:** the Launchpad opened, there are no error messages, the item is there.

### C2. Space

The scene `OLC-test` → `Two DG 20 m`. Look around for a minute, press `F1` there and back. If Windows
asks about network access, allow it for private networks.

**Expected:** two spacecraft (the second at the top edge of the screen) and stars are visible. The picture moves smoothly, there are no black or
coloured blots instead of the vessels. Take a screenshot (`Win+Shift+S`).

### C3. The Moon

The scene `OLC-test` → `Shuttle-A squadron Moon`. Look around, move the camera away with the wheel.

**Expected:** the grey surface of the Moon with craters, a base and six pads with a vessel on each.
Take a screenshot.

### C4. The Earth

The scene `2026 Edition` → `The Alps in 3D`: you are in a cockpit above mountains. Look around for a minute.

**Expected:** the Earth is in colour, mountains are visible. Take a screenshot.

### C5. Frame rate

1. In the Launchpad tick `Framerate` on the "Modules" tab (the "Miscellaneous" section; if you do not
   see the list, press "Expand all").
2. Start `OLC-test` → `Shuttle-A squadron Moon` again.
3. Press `Ctrl+F4` and in the window that opens the "Performance Meter" button. A window with a graph appears.
4. Wait half a minute. The `FPS` line is frames per second, its scale is on the left (`F/s`). Write down
   the number it stays near and take a screenshot.

**Expected:** at least 30. If the window did not open, write what you see: smooth, jerky or a
"slide show".

### C6. Exit

Close the scene, then the Launchpad with the "Exit" button.

**Expected:** the program closed by itself, Windows reported no error.

### C7. Two computers (if there is a second one)

Both computers are on one network, C1–C6 are done on both.

1. **Computer 1:** find its address: `Win+R` → `cmd` → `ipconfig`, the "IPv4 Address" line, for example
   `192.168.1.10`.
2. **Computer 1:** Launchpad → "Extra" → "OLC - LAN co-op" → "Edit": role `host`, name `Pilot1`,
   "Close". Start `OLC-test` → `Two DG 20 m`.
3. **Computer 2:** in the same place role `client`, the address of computer 1, name `Pilot2`, then "Connect".
4. Wait up to a minute.

**Expected:** the same view with two vessels opens on computer 2 by itself. Write down how long you
waited and which network it is: cable or Wi-Fi.

## 3. What to send

1. The filled-in form (section 4).
2. The log `C:\OLC\Orbiter.log`. Orbiter rewrites it on every start, so copy the file right after the
   last scene. If the program crashed — right after the crash, before a new start.
3. Information about the computer: `Win+R` → `dxdiag` → "Save All Information" → the file `DxDiag.txt`.
   It has the graphics card model, the driver and the Windows version, and also the computer name: if you
   do not want to show it, delete it in Notepad.
4. Screenshots from C2–C4 and of everything that looked strange.

Send everything to the person who gave you this package.

## 4. Form

Mark: **yes** — as expected, **no** — did not work, **partly** — worked with a remark.

```text
COMPUTER CHECK, OLC 0.2, ORBITER 2026
Date:                    Checked by:
Computer: laptop / desktop
Windows: 10 / 11         Processor:
Graphics card:           Integrated / separate
Screen: ____ x ____

C1 Start ................ yes / no / partly
C2 Space ................ yes / no / partly
C3 The Moon ............. yes / no / partly
C4 The Earth ............ yes / no / partly
C5 Frame rate ........... ____ FPS, or by eye: smooth / jerky / slide show
C6 Exit ................. yes / no / partly
C7 Two computers ........ yes / no / partly / not done
   Waited: ____ s        Network: cable / Wi-Fi

Installation: what was unclear:

Remarks (what you did, what you saw):
```

## 5. If something is wrong

No picture, no OLC item, a DirectX error — [PACKAGE.md](PACKAGE.md), section 3. The computers do not
see each other — [TEST-PROCEDURE.md](TEST-PROCEDURE.md), section 7. Write everything else into the
form: any failure is useful to us.
