**English** · [Русский](ru/TEST-PROCEDURE.md)

# Space tests

For those who check OLC on real computers: who does what, which keys to press, what is checked,
what result is expected and how to record the outcome so that the author understands it.
Installation — [PACKAGE.md](PACKAGE.md), controls — [PILOT-GUIDE.md](PILOT-GUIDE.md), how Orbiter 2026
differs from Orbiter 2016 and what OLC is — [ORBITER-VERSIONS.md](ORBITER-VERSIONS.md).

You need the official Orbiter 2026 and the plugin `0.2`, the same on all computers: the server does not
accept a computer with another version (section 7).

**First — the computer check** ([PC-CHECK.md](PC-CHECK.md)): the picture, the frame rate, the link
between two computers. It is separate because it needs no flying skills. Here is what needs
pilots.

## 1. What is checked

The main thing — **can two people on two computers meet in orbit and dock**, and does it look the
same for both. Along the way — what the author cannot check alone: smoothness of motion by
eye, response to keys, work over an ordinary network. T10, T11 and T13 — the flight
director mode: shared pause and time acceleration, saving the world and recording the flight for a debrief.
T12–T14 — flights over the Moon, two together and a squadron of up to six vessels.

## 2. Who is needed

| Role | Who | What they do |
|---|---|---|
| **Flight director (FD)** | The test leader | Keeps the order of the tests and the time, fills in the form (section 6), collects the logs |
| **Pilot 1** | At computer 1 | Starts the server (`host`) and flies `GL-01` |
| **Pilot 2** | At computer 2 | Connects (`client`) and flies `GL-02` |

The minimum is two computers and two people: the FD can be one of the pilots. If there are more
pairs, each pair goes through tests T1–T13 separately, with its own server. Everyone flies together in T14.

## 3. Preparation (before the tests)

1. **Network.** Both computers are on one local network: preferably by cable through one switch or
   router. Wi-Fi works too (see item 5).
2. **Installation and the computer check.** On both computers — [PACKAGE.md](PACKAGE.md), section 2, into
   a folder without spaces, for example `C:\OLC`, then [PC-CHECK.md](PC-CHECK.md), including C7.
3. **Address of computer 1.** On computer 1: `Win+R` → `cmd` → `ipconfig`; the "IPv4 Address" line,
   for example `192.168.1.10`. Write it into the form.
4. **OLC settings.** In the Launchpad: the "Extra" tab → "OLC - LAN co-op" → "Edit".
   - Computer 1: role `host`, player name — for example `Pilot1`.
   - Computer 2: role `client`, server address ("Host address") — from item 3, name — for example `Pilot2`.
   - The port is the same on both (47800). **The names must differ.**
   - Computer 1, for T10, T11 and T13: in `C:\OLC\Config\OrbiterLanCoop.cfg` the line `Director = FD`
     (the flight director's name; the "Edit" window does not show this setting).
5. **If Wi-Fi.** On both computers set `StateRate = 30` and `DisplayDelay = 0.1` in
   `C:\OLC\Config\OrbiterLanCoop.cfg` (by cable keep 60 and 0.03). Note in the form which
   network it is.
6. **Check.** Computer 1 starts any scenario, computer 2 presses "Connect". If after a minute
   computer 2 is not in the world of computer 1 — section 7.

## 4. Tests

The order is top to bottom. Each test takes 5–10 minutes. Before each one the FD reads aloud what we
do, after it the pilots say what they saw and the FD writes it into the form (section 6). Keys are the
standard Orbiter ones: digits are on the numeric keypad (`Num`), which must be on (`Num Lock`).

### T1. Connecting

| Who | What they do |
|---|---|
| Pilot 1 | In the Launchpad selects the scenario `OLC-test` → `Two DG 20 m` and presses "Launch Orbiter" |
| Pilot 2 | When pilot 1 has the picture: "Extra" → "OLC - LAN co-op" → "Edit" → "Connect" |
| Pilot 2 | Waits 20–40 s: Orbiter loads the world of computer 1 by itself. Presses F3 and chooses `GL-02` |

**Expected:** pilot 2 has the same world, two DeltaGliders side by side; after choosing `GL-02` the
screen shows "you fly 'GL-02'". Pilot 1 has their own vessel `GL-01`.

### T2. Own vessel

Each pilot in turn, the other one watches their vessel from their own screen.

| Key | What must happen |
|---|---|
| `Num 2` / `Num 8` | Nose up / down (attitude thrusters) |
| `Num 1` / `Num 3`, `Num 4` / `Num 6` | Yaw left / right, bank left / right |
| `Num 5` | Rotation is killed (the Kill rotation autopilot) |
| `Num /` | Attitude thruster mode: rotation ↔ translation; in translation mode `Num 2`/`Num 8` — up/down, `Num 6`/`Num 9` — forward/back |
| `Ctrl` + `Num +` (a few seconds) | The main engine smoothly gains thrust; `Num *` — off |
| `Num 0` / `Num .` | Hover engines: more / less |
| `[` / `]` | Autopilot: nose prograde / retrograde |
| `G` | The landing gear goes down / up |
| `K` | The nose cone (docking port) opens / closes |

**Expected:** the vessel responds at once (by eye — without delay), and for the other pilot it moves
the same way, without jerks; the gear and the cone move the same way for the other pilot, within a
second. Write down if something did not work, worked with a noticeable delay or a mechanism stayed in
the old position for the other pilot.

**Known limitation:** for pilot 2 the retro engines (`Num −`) do not work: on the DeltaGlider they
are closed by doors, and the doors open from the cockpit panel, whose clicks the plugin does not pass
yet. Pilot 1 can check it: `Ctrl+Space` → the DeltaGlider window → open the doors (Retro doors → Open), then `Num −`.

### T3. Smoothness

Pilot 2 manoeuvres for a minute (rotation and translation), pilot 1 watches `GL-02` from an outside
camera (F1 switches the camera). Then the other way round.

**Expected:** the other vessel moves smoothly, without twitching, jumps or freezes. If it twitches —
write down how often and at what moment.

### T4. Someone else's vessel

| Who | What they do |
|---|---|
| Pilot 2 | F3 → `GL-01` (pilot 1's vessel), tries `Num 2` |
| Pilot 2 | `Ctrl+F3` — focus back on `GL-02`, `Num 2` again |
| Pilot 1 | The same with `GL-02` |

**Expected:** on someone else's vessel — the "view only" message, the keys move **neither** it nor the
own vessel. After `Ctrl+F3` the own vessel responds again.

### T5. Docking together (the main test)

The same scenario, `Two DG 20 m` (if the vessels have drifted apart — restart the scenario on
pilot 1's computer and connect again, T1).

1. Both pilots open the nose docking port: the `K` key.
2. The pilots turn the vessels nose to nose (`Num 5` kills the rotation) and slowly close in using
   translation mode (`Num /`, then `Num 6`). Closing speed — below 0.5 m/s.
3. The ports touch — Orbiter docks the vessels by itself.

**Expected:** for **both** pilots the vessels are docked (the stack flies as one), without shaking or drifting apart. Write down how long it took and what each one saw.

### T6. Undocking

Pilot 1 presses `Ctrl+D`, both back off (`Num 9` in translation mode).

**Expected:** for both the vessels separate and drift apart the same way.

### T7. Lost connection

1. The vessels fly side by side. Pilot 2 **closes Orbiter** (the window's close button).
2. Pilot 1 watches `GL-02`. Within a minute pilot 2 starts Orbiter again and presses "Connect"
   with the same name, then F3 → `GL-02`.
3. If the network cable of computer 2 can be pulled — repeat with the cable instead of closing:
   after 15 seconds the server disconnects pilot 2; then plug the cable back. OLC connects by itself, do not restart Orbiter.

**Expected:** without its pilot `GL-02` does not keep firing its engines by itself; the pilot who comes
back with the same name gets `GL-02` back. 60 seconds after leaving, the vessel becomes free.

### T8. Connecting to a docked stack (if there is time)

Dock (T5), then pilot 2 closes Orbiter and connects again.

**Expected:** the returning pilot sees the vessels docked right away.

### T9. NAV frequencies

| Who | What they do |
|---|---|
| Pilot 1 | In the left MFD of their `GL-01` selects the COM/NAV mode and changes the NAV1 frequency |
| Pilot 2 | F3 → `GL-01`, the same COM/NAV mode in their MFD |

**Expected:** pilot 2 sees the same NAV1 frequency of `GL-01` that pilot 1 set. Then the other way round.

An MFD is an instrument screen in the cockpit, NAV1 is the navigation receiver frequency.

### T10. Flight director: pause, time acceleration, save

A computer is needed where the FD connects under the name `FD` (section 3, item 4). If there are two
computers — pilot 2 closes Orbiter, changes the name to `FD` in "Edit" and connects again: now they are the FD.

| Who | What they do |
|---|---|
| FD | Connects: the message "flight director - view only", on the left — the player summary |
| FD | F3 → any vessel, tries `Num 2` |
| FD | `Ctrl+P` — pause, after 10 seconds `Ctrl+P` again |
| FD | `T` — time acceleration x10, after 10 seconds `R` — back to x1 |
| FD | `Ctrl+Alt+S` — save the world |

**Expected:** the FD has no vessel of their own, the control keys move nothing; the summary shows all
players, their vessels and the delay. Pause and acceleration start for everybody at once (within half
a second). On computer 1 a file `save-...scn` appears in `C:\OLC\Scenarios\OLC\Saves\`, and 10 minutes
after the start — `autosave.scn`.

### T11. Recording the flight for a debrief

1. The FD presses `Ctrl+C` — the recording starts.
2. Pilot 1 manoeuvres for a minute, opens and closes the cone.
3. The FD presses `Ctrl+C` again — the recording stops.
4. After the tests, on the FD computer: in the Launchpad on the Modules tab switch `OrbiterLanCoop`
   off, start the scenario from the `Playback` folder (`Host world` if the FD connected with the "Connect" button; otherwise the name of the scenario they started from), watch the recording, then switch
   the module back on.

**Expected:** in the recording the vessels move as they did in the flight.

### T12. The Moon, two together

The scenario `OLC-test` → `Two Shuttle-A Moon`: two Shuttle-A at the Brighton Beach base. SH-03 (pad 2,
with 120 t of payload) is flown by pilot 1, SH-04 (pad 4, empty) by pilot 2. The keys are the same as in T2, but
the Moon has no air: only the hover engines hold the vessel.

| Who | What they do |
|---|---|
| Pilot 2 | "Connect", F3 → `SH-04` |
| Pilot 2 | Holds `Num 0` until the vessel lifts off, then releases it. Height 20–50 m |
| Pilot 2 | Lowers the thrust little by little with `Num .` and lands. Speed at the surface — below 2 m/s |
| Pilot 1 | Watches `SH-04` from outside (F3 → `SH-04`), then takes off and lands too |

**Expected:** both see the take-off and the landing the same way; after landing the vessel stands still, does not
shake and does not sink. `SH-03` with its payload is heavy and climbs more slowly. Write it down if the other
pilot's vessel hangs above the surface or is sunk into it.

### T13. Time acceleration on the Moon (if there is an FD)

Both vessels stand on their pads. The FD (T10) sets x10 for 30 seconds and returns to x1.

**Expected:** everyone's vessels stayed on their pads.

### T14. Squadron

Three to six people. The scenario `OLC-test` → `Shuttle-A squadron Moon`: six empty Shuttle-A on
all six pads.

1. Computer 1 starts the scenario and flies `SH-01`.
2. The others connect **one by one**, each with their own name, and take a free vessel: F3 →
   `SH-02` … `SH-06`.
3. On the FD's command they take off in turn, 10 seconds apart, and hover at 50–100 m.
4. All together they fly to the other side of the base and land.

**Expected:** everyone sees all the vessels, nobody took someone else's, the motion is smooth with six
players too. Write down the number of players and who got it worse. The server does not accept more than
eight players (`MaxPlayers` in `Config\OrbiterLanCoop.cfg`).

### T15. Extra (if there is time)

- `Station approach`: one pilot (on computer 1 or 2) approaches the ISS station and docks.
- `Two DG 3 km`: the vessels are 3 km apart, close in and dock — long, needs orbital rendezvous
  skills.

## 5. What to save after the tests

From **each** computer:

1. `C:\OLC\Orbiter.log` — the log (Orbiter overwrites it at every start, so copy it right after the
   tests, without starting Orbiter again). Rename it: `Orbiter-PC1.log`, `Orbiter-PC2.log`.
2. `C:\OLC\Config\OrbiterLanCoop.cfg` — the settings (rename the same way).
3. From computer 1 — the folder `C:\OLC\Scenarios\OLC\Saves`, from the FD computer — the folder
   `C:\OLC\Flights\Host world` and the file `C:\OLC\Scenarios\Playback\Host world.scn` (the T11 recording).
4. Screenshots or a video of the screen if something went wrong (`Win+Shift+S` or a phone).

Everything together with the form (section 6) — into one folder or archive. Send it to the person who
gave you this package.

## 6. Report form

Copy and fill in. Mark: **yes** — worked as expected, **no** — did not work, **partly** — worked, but
with a remark (describe it).

```text
SPACE TESTS, OLC 0.2, ORBITER 2026
Date and place:
FD:                     Pilot 1:                 Pilot 2:
Computer 1: Windows __, graphics card __________, IP __________
Computer 2: Windows __, graphics card __________
Network: cable / Wi-Fi (StateRate __, DisplayDelay __)
Computer check (C1–C7) passed: yes / no

T1 Connecting ............. yes / no / partly  Waited: __ s
T2 Own vessel, pilot 1 .... yes / no / partly  What did not work:
T2 Own vessel, pilot 2 .... yes / no / partly  What did not work:
T2 Gear and cone for other  yes / no / partly
T3 Smoothness ............. yes / no / partly  How often it twitched:
T4 Someone else's vessel .. yes / no / partly
T5 Docking together ....... yes / no / partly  Took: __ min
T6 Undocking .............. yes / no / partly
T7 Lost connection ........ yes / no / partly  Closing / cable
T8 Connecting to a stack .. yes / no / partly / not done
T9 NAV frequencies ........ yes / no / partly
T10 FD: pause ............. yes / no / partly
T10 FD: acceleration ...... yes / no / partly
T10 FD: save .............. yes / no / partly
T10 FD: player summary .... yes / no / partly
T11 Flight recording ...... yes / no / partly
T12 Moon: take-off ........ yes / no / partly
T12 Moon: landing ......... yes / no / partly
T13 Acceleration on Moon .. yes / no / partly / not done
T14 Squadron .............. yes / no / partly / not done  Players: __
T15 Extra ................. yes / no / partly / not done

Remarks (what was done, what was seen, what was expected):

What was good / what was awkward:
```

## 7. If something is wrong

| What you see | What to do |
|---|---|
| "Connect" does nothing for a long time, then "Not connected" | Check the address and the port; allow Orbiter in the firewall (private network); computer 1 must already be in a scenario |
| "Not connected: rejected by host: ... version ..." | The computers have different versions of Orbiter or the plugin — install the same package |
| "Not connected: rejected by host: no free player slots" | The player limit is reached (`MaxPlayers` on computer 1) |
| The Earth or the Moon is grey and smooth, a vessel falls through the runway | The Orbiter archive was not unpacked completely: unpack it again ([PACKAGE.md](PACKAGE.md), section 2, step 3) |
| The other vessel twitches over Wi-Fi | Set `StateRate = 30`, `DisplayDelay = 0.1` (section 3, item 5) |
| Time acceleration goes back to x1 for everybody at once | `C:\OLC\Orbiter.cfg` on all computers must have the line `VesselCollision = FALSE` (the package has it): otherwise Orbiter itself drops the acceleration while vessels are close |
| Pause and acceleration do not work for the FD, no "flight director" message | The FD name must match the `Director` line on computer 1 (section 3, item 4) |
| Orbiter crashed | Save `Orbiter.log` right away (section 5) and write down what was done before |
