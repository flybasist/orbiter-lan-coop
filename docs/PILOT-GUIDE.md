**English** · [Русский](ru/PILOT-GUIDE.md)

# Pilot guide

For people who check OLC (plugin `0.2`, Orbiter 2026): two pilots on two computers in one
network, each flying their own DeltaGlider, then both dock, and on the Moon they fly the Shuttle-A; the flight director sets a shared pause and time
acceleration and records the flight (section 5). These are tests: if something is wrong, write down what you
did and what you saw.

## 1. Preparation

Installation — [PACKAGE.md](PACKAGE.md), the computer check — [PC-CHECK.md](PC-CHECK.md), the order of the tests — [TEST-PROCEDURE.md](TEST-PROCEDURE.md). In short:

1. On both computers the "Extra" tab has the item "OLC - LAN co-op".
2. The scenarios are in the `OLC-test` folder on the "Scenarios" tab.
3. One computer is the server: in the "OLC - LAN co-op" window it has the role `host`. The others have the role `client` and the server address.
4. The server starts a scenario, the others press "Connect" and wait 20–40 seconds.

## 2. Scenarios

| Scenario | What is in it | What to do |
|---|---|---|
| `Station approach` | The ISS and a DeltaGlider 150 m from it on the same orbit | Approach the station and dock |
| `Two DG 20 m` | Two DeltaGliders 20 m apart | Dock nose to nose |
| `Two DG 3 km` | Two DeltaGliders 3 km apart, on slightly different orbits | Close in with the attitude thrusters and dock |
| `Two Shuttle-A Moon` | Two Shuttle-A at the Brighton Beach lunar base: SH-03 (the server, with payload) and SH-04 (the second pilot) | Take off and land on the Moon together |
| `Shuttle-A squadron Moon` | Six empty Shuttle-A on all six pads of Brighton Beach: SH-01 (the server), SH-02…SH-06 (the others) | Take off and land as a group, up to six pilots |

The pilot on the server flies `GL-01`. The others get their own vessel by switching the focus (F3) to a free one: in the scenarios with two DeltaGliders it is `GL-02`. On the Moon
the server flies `SH-03` (two together) or `SH-01` (squadron).

## 3. Controls

The keys are the same as in ordinary Orbiter (the layout comes from `keymap.cfg`, and it must be the same for everyone). What to know about OLC:

| What | How |
|---|---|
| Take a free vessel | Switch the focus to it (F3) if you have no vessel yet |
| Release your vessel | Ctrl+Alt+U |
| Someone else's vessel in focus | View only: the controls are off, a message is on the screen |
| Autopilots | As in Orbiter: `[` — Prograde, `]` — Retrograde, Num 5 — kill rotation |
| Open the DeltaGlider's nose docking port | K (open it before docking) |
| Undock | Ctrl+D |
| Take-off and landing on the Moon (Shuttle-A) | Num 0 — more hover thrust, Num . — less; the thrust stays when the key is released |
| Camera | Works as usual |
| Positions of the mechanisms (gear `G`, cone `K`) and NAV frequencies | All participants see them: the pilot's vessel is in the same state for them |

If the connection is lost, do not press anything: OLC connects again by itself every 5 seconds and says so on the
screen. The vessel stays with the pilot for 60 seconds, the controls are released.

## 4. What to write down

- Whether docking worked for both: whether both pilots see the vessels docked, and whether there are jerks or jitter.
- How many seconds after a key press the vessel responded (by eye).
- Any messages on the screen and failures. The log is `Orbiter.log` in the Orbiter folder, lines with `OLC`.

## 5. For the flight director

**Preparation.** On the server `Config\OrbiterLanCoop.cfg` has the line `Director = <FD name>`;
the FD connects under this name. The FD has no vessel: F3 selects any vessel
for viewing only (the "flight director - view only" message), the control keys go nowhere. Vessel collisions
must be off everywhere (`VesselCollision = FALSE` in `Orbiter.cfg`, the package has it so): otherwise
Orbiter itself sets the time acceleration back to x1 while vessels are close.

| FD key | What it does |
|---|---|
| `Ctrl+P` | Pause for everybody / resume |
| `T` / `R` | Time acceleration for everybody: x10 up / down |
| `Ctrl+Alt+S` | Save the world on the server: `Scenarios\OLC\Saves\save-YYYYMMDD-HHMMSS.scn` |
| `Ctrl+C` | Flight recording (below) |

The server itself saves the world to `Scenarios\OLC\Saves\autosave.scn` every 10 minutes (`AutosaveMinutes`).
On the left of the FD screen is a summary: who is connected, in which vessel, the delay to the server.

**Recording the flight.**

Ctrl+C on the FD's computer starts the recording, pressing it again stops it.
All vessels of the world are recorded, other players' vessels too. The files are `Flights\<scenario name>\`
and `Scenarios\Playback\<scenario name>.scn` on the FD's computer. To review, switch `OrbiterLanCoop`
off on the "Modules" tab, start that scenario, then switch the plugin back on. Vessels created during the
recording are not in it. Step by step — [TEST-PROCEDURE.md](TEST-PROCEDURE.md), T11.
