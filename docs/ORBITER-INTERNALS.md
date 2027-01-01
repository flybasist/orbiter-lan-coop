**English** · [Русский](ru/ORBITER-INTERNALS.md)

# Map of the Orbiter core

This describes only what OLC relies on. It is not a full description of Orbiter.

- **Base commit:** `df8e7281cb347cfbbd834e82ba25fb82ecf3b0fe` (tag `2026`, 2026-12-29).
  All references like `Src/Orbiter/Orbiter.cpp:1132` are paths and lines in this commit.
- **Where to read:** a clone of `orbitersim/orbiter` (the owner's is `~/Documents/github/orbiter`).
  The clone is read-only: nothing is changed in it, it is only updated from GitHub.
- **When the base commit changes**, the lines are checked again and this file is updated
  (section 13).
- **How it was checked.** Everything below comes from reading the code, without running it. The note "check at
  stage 1" marks a conclusion from the code that needs to be confirmed in a running Orbiter.
- **What to call from the plugin for a specific task** — in [SDK-CHEATSHEET.md](SDK-CHEATSHEET.md).

## 1. Build and launch

| What | Where | Why OLC cares |
|---|---|---|
| `Orbiter.exe` is built with `NOGRAPHICS`: graphics is connected as a separate module (D3D9Client) | `Src/Orbiter/CMakeLists.txt:163` | It can run without graphics |
| Without a graphics client the "Orbiter Server Console" opens | `Src/Orbiter/console_ng.cpp:39`, `Src/Orbiter/Orbiter.h:364` | A candidate for a host without a monitor (a virtual machine without a graphics card) |
| `Orbitersdk.lib` is a static library | `Src/Orbitersdk/CMakeLists.txt:9` | Its code goes into the plugin DLL (license, see `CREDITS.md`) |
| Build presets for Windows and for Linux via `winegcc` | `CMakePresets.json` | A possible Linux build in the future |
| Unit tests on CTest | `Tests/` | An example of how to test independent code |

## 2. Global objects

The core is built on global variables. Important for the plugin:

| Variable | What it is |
|---|---|
| `g_psys` | The planetary system: all bodies and vessels |
| `g_focusobj` | The vessel in focus. About 190 uses in 19 files: the core is designed for one player |
| `td` (`TimeData`) | Simulation time and warp, `Src/Orbiter/TimeData.h:8` |
| `g_pOrbiter` | The main application object |
| `g_bStateUpdate` | `true` only inside the world update phase (section 3) |

## 3. The simulation frame

`Orbiter::SingleFrame` — `Src/Orbiter/Orbiter.cpp:1132`:

1. `BeginTimeStep` (`Orbiter.cpp:1787`): handle a pause request, compute the step.
   `td.BeginStep` (`:1821`) computes the new time `SimT1 = SimT0 + SimDT`.
2. `UpdateWorld` (`Orbiter.cpp:1994`):
   1. `ModulePreStep` (`:1997`, implementation `:1964`) — `clbkPreStep` of vessels, then of plugins.
      `g_bStateUpdate = false`;
   2. `g_bStateUpdate = true`; during recording playback — `FRecorder_Play`;
   3. `PlanetarySystem::Update` (`Src/Orbiter/Psys.cpp:822`) — bodies, forces, vessels;
   4. `ModulePostStep` (`:2008`, implementation `:1979`) — `clbkPostStep` of vessels, then of plugins.
      **Still inside the update phase**;
   5. `g_bStateUpdate = false`, `KillVessels` — deleting vessels marked for deletion.
3. `EndTimeStep` (`Orbiter.cpp:1829`): `FinaliseUpdate` (`Psys.cpp:838`) — swapping the state
   buffers, touchdown and landing checks, vessel collisions, auto-docking, flight recording.
   `td.EndStep` (`:1837`) — `SimT0 = SimT1`.
4. `UserInput` (`Orbiter.cpp:2028`) — keyboard, mouse, joystick (section 7).
5. Rendering.

Input is processed **after** the physics, so it affects the next frame.

### Two state buffers — the main rule for OLC

Every body has two state buffers (`Src/Orbiter/Body.cpp:35-40`), this way since commit `84a4c7d8`
(#738, 2026-12-27):

- **`S0`** is the published state at moment `SimT0`. Read-only.
- **`S1`** is the working state, during a step — at moment `SimT1`. All setters write here.
- **At the end of the frame** `EndStateUpdate` (`Body.cpp:125`) copies `S1` into `S0`.
- **Outside the update phase** (including in `clbkPreStep`) `S1` is published by `SyncStateVectors`
  (`Body.cpp:136`); inside the phase it does nothing.

Consequences confirmed by reading the code:

- `InitOrbiting` writes into `S1` both attitude with rotation (`Vessel.cpp:3639-3644`) and position
  with velocity (`Body::RPlace`, `Body.cpp:91-95`), then publishes them. Before `84a4c7d8` an attitude
  imposed in `clbkPostStep` was lost; now it is not.
- Imposing a state in `clbkPostStep` is still wrong: the update phase is still on, the position is
  added to the planet position from `S0`, that is, at the start of the step, and for an assembly
  (`SuperVessel::RPlace`, `SuperVessel.cpp:293`) and a landing a debug check forbids it.
- `SetAngularVel` of a single vessel writes into `S1` and does not publish: `S0` is updated at the end
  of the step.
- `GetStatusEx` and `GPos()` read `S0` (`Body.h:67`, `Vesselstatus.cpp:667`), and
  `oapiGetSimTime` returns `td.SimT0` (`OrbiterAPI.cpp:984`). In both callbacks they
  agree: this is the state at moment `SimT0`, that is, at the start of the current step.
- `InitLanded` is explicitly forbidden inside the update phase (`dCHECK(!g_bStateUpdate)`,
  `Vessel.cpp:3532`).

**Conclusion: both capturing the state on the host and imposing it on the client must happen in `clbkPreStep`.**
Check at stage 1.

## 4. Time

- The step comes from the real clock (`std::chrono::steady_clock`) — `Orbiter.cpp:1787`.
  The first three frames after loading are a fixed 10 ms, the step is capped at 0.1 s.
  So two computers never compute the same way: deterministic lockstep is impossible.
- `oapiGetSysTime` is the sum of these steps (`td.SysT0`, `OrbiterAPI.cpp:994`), so a frame longer
  than 0.1 s counts as 0.1 s there; latency measurements need the real clock.
- Warp — `Orbiter::SetWarpFactor` (`Orbiter.cpp:1406`) → `TimeData::SetWarp`
  (`TimeData.h:31`). A smooth transition (`TWarpDelay`, `TimeData.cpp:55-63`) happens only with
  a non-zero delay; `oapiSetTimeAcceleration` passes a delay of 0 (`OrbiterAPI.cpp:1034-1037`),
  that is, it changes the warp at once (checked on a test rig on 2026-11-17).
- Pause — `Orbiter::Pause` (`Orbiter.cpp:1232`): the request is applied at the start of the next frame.
  While paused, `clbkPreStep` and `clbkPostStep` are not called (`Orbiter.cpp:1997, 2008`).
- A time jump — `Orbiter::Timejump` (`Orbiter.cpp:1867`), for vessels —
  `PlanetarySystem::Timejump` (`Psys.cpp:848`).

SDK functions (`Orbitersdk/include/OrbiterAPI.h`):

| Function | Line | Note |
|---|---|---|
| `oapiGetSimTime`, `oapiGetSimStep`, `oapiGetSysTime`, `oapiGetSimMJD` | 4239–4273 | Reading time; `oapiGetSimTime` = `SimT0` |
| `oapiSetSimMJD (mjd, pmode)` | 4314 | A time jump — only for large differences |
| `oapiGetTimeAcceleration`, `oapiSetTimeAcceleration` | 4331, 4341 | Warp |
| `oapiGetPause`, `oapiSetPause` | 4354, 4361 | Pause |

## 5. Vessels: imposing a state

### Reading

`VESSEL::GetStatusEx` (`VesselAPI.h:611`) → `Vessel::GetState2` (`Vesselstatus.cpp:667`).
The `VESSELSTATUS2` structure: the reference body, position and velocity relative to it (in the
ecliptic frame), attitude (Euler angles), rotation, status (0 — flying, 1 — landed),
for a landed vessel — longitude, latitude, heading, base and pad. With the flags `VS_FUELLIST`,
`VS_THRUSTLIST`, `VS_DOCKINFOLIST` the core allocates the lists itself, the caller frees them.

### Writing: `DefSetStateEx`

`VESSEL::DefSetStateEx` (`Vessel.cpp:10144`) → `Vessel::SetStateEx` (`:8534`) →
`Vessel::SetState2` (`Vesselstatus.cpp:510`).

Always, on every call:

- the reference body changes directly (`:511-512`), `landtgt`, `nport`, `lstatus`
  (the link to a base and pad, `:518-520`) are reset, the orbital elements are recomputed (`:539`);
- at the end, if collisions are on and the position changed, `MarkCollisionOverlapDirty`
  (`:601-602`): the hull overlap check with other vessels is postponed. It is done by
  `FlushPendingCollisionOverlapStates` (`Vessel.cpp:6174-6200`) at the start of the collision
  check in `Vessel::PostUpdate` (`Vessel.cpp:7490`), once per step for all
  marked vessels. Overlapping pairs are temporarily excluded from collisions. Before
  commit `b0c518ab` the check ran at once on every call — now frequent `DefSetStateEx`
  calls on the client do not cost a full iteration over vessels.

For status 0 (flying) — `InitOrbiting` (`Vessel.cpp:3613-3648`):

- if the point is below the terrain, the vessel is **lifted to the surface** (a terrain elevation query,
  `:3616-3624`);
- attitude and rotation go into `S1`, everything is published at the end (section 3);
- `RPlace` → `RPlace_individual` (`Vessel.cpp:899`): the "flying" status, clearing surface
  contact, recomputing gravity, `UpdateAttachments`, `UpdateProxies` (iterating over all bodies,
  bases and vessels), `UpdateSurfParams`. For a docked vessel `RPlace` goes to the
  superstructure (section 9).

It does not touch: autopilot modes (`navmode`), accumulated forces, thruster levels and fuel
(only with the `VS_THRUSTLIST`, `VS_FUELLIST` flags). It sends no events to plugins and writes nothing to the log.

The cost of a call from reading the code: recomputing elements and gravity, iterating over bodies and bases, a terrain
elevation query and a check of neighbouring vessels' hulls. For several vessels at 20–30 Hz
it is most likely acceptable; vessels standing close (docking, formation) are more expensive. Check at stage 1.

### What happens to a vessel between two calls

The vessel is not "frozen": the core integrates it one step from the imposed state
(gravity, thrust, aerodynamics, ground contact) — `Vessel::Update` (`Vessel.cpp:7203`),
`RigidBody::Update` (`Rigidbody.cpp:182`). The integrator keeps no step history, so
the imposed state does not conflict with it. The next call overwrites the result.

What may argue with the imposed state:

- **Vessel collisions** (`PostUpdate`, `bVesselCollision`). Turned off on the client
  (`VesselCollision = FALSE`).
- **Auto-docking**: if the ports of two vessels end up close, the client's core docks them itself.
  The SDK has no switch for it.
- **Ground contact**: the reaction forces of the legs of a vessel right at the surface.
- **Auto-landing** (section 6).

### Light setters

| SDK function | Line in `VesselAPI.h` | What it does |
|---|---|---|
| `SetGlobalOrientation` | 802 | Attitude, takes the superstructure into account. Without `InitOrbiting` |
| `SetRotationMatrix` | 4238 | The same, with a matrix |
| `SetAngularVel` | 764 | Only the angular velocity, takes the superstructure into account |

Position and velocity cannot be set separately: the SDK has no public `SetGlobalPos`/`SetRelVel`,
only `DefSetStateEx`. `ShiftCentreOfMass` and `ShiftCG` are not state setters but a shift
of the centre of mass.

## 6. A vessel on the surface

- The status in the core is `fstatus`: `FLIGHTSTATUS_FREEFLIGHT` or `FLIGHTSTATUS_LANDED`.
- `SetState2` with status 1 (`Vesselstatus.cpp:573-593`) → `InitLanded`
  (`Vessel.cpp:3530-3611`). It puts the vessel at a point by longitude, latitude and heading and computes
  the equilibrium position on the legs. If a base is given, it occupies a pad (`OccupyPad`) and
  tells the base about the touchdown.
- A landed vessel is not integrated: every frame the core puts it at the same point on
  the rotating planet (`Vessel.cpp:7226-7252`). It "lifts off" only from forces — thrust,
  a collision (`bForceActive`).
- **Auto-landing** (`CheckLanded`, `Vesselbase.cpp:253-310`): a vessel that touches the
  surface, without thrust and almost motionless for 5 s, is switched by the core itself to the "landed" status.
  This will also trigger on the client for a vessel on which a motionless state is imposed.
- The core has no crashes or destruction: only dynamic ground contact (by default
  `bDynamicGroundContact = true`, `Vesselbase.cpp:199`).

For OLC:

- do not impose status 1 every frame: set it once, when the host reports the landing;
- drive a vessel rolling along the runway as a flying one (status 0);
- the `SetState2` code has a latent bug `if (proxybase = landtgt)` (assignment instead of
  comparison, `Vesselstatus.cpp:595`). It does not affect us, but could be a separate PR.

## 7. Input

### Processing order

`Orbiter::UserInput` (`Orbiter.cpp:2028`):

1. Clear `simkstate` and the `ctrlKeyboard`, `ctrlJoystick` arrays (`:2037-2038`).
2. Read the DirectInput keyboard into `simkstate` (`:2062`).
3. `clbkProcessKeyboardImmediate` of all plugins (`BroadcastImmediateKeyboardEvent`, `:2063`, implementation `:2528`).
   `simkstate` itself is passed, not a copy. If at least one returned `true`, standard processing
   of held keys is skipped **for the whole frame** (`:2063-2067`).
4. Single presses: `clbkProcessKeyboardBuffered` of plugins (`:2074`, implementation `:2539`), on press only;
   a consumed key is removed from the queue.
5. Joystick: `PollJoystick`, then `UserJoyInput_OnRunning` (`:2087`, `:2461`).
6. The sum of keyboard and joystick → `g_focusobj->ApplyUserAttitudeControls` (`:2096`).

All standard control is addressed **only to the vessel in focus**.

### Held keys

`KbdInputImmediate_OnRunning` (`Orbiter.cpp:2252`) first gives the keys to the vessel
(`ConsumeDirectKey` → `VESSEL2::clbkConsumeDirectKey`), and only then processes them itself.
The table mapping keys to SDK calls is in [SDK-CHEATSHEET.md](SDK-CHEATSHEET.md), section 3.

Important details:

- RCS keys do not "ramp up": in a frame while the key is held the level is 1.0 (or 0.1 with Ctrl).
  This is an `override` that is reset after every step (`Vessel.cpp:4071`).
  The exact SDK counterpart is `IncThrusterGroupLevel_SingleStep`.
- `SetAttitudeRotLevel` and `SetAttitudeLinLevel` write a **permanent** level: it must be
  reset when the key is released.
- Control surfaces: the core writes into a "temporary" target, while `SetControlSurfaceLevel` from the SDK
  always writes into the permanent one, overwriting the trim (`Vessel.cpp:11350`). We will have to drive the trim ourselves.
- **The core itself delivers held keys to `clbkConsumeDirectKey` only for the vessel in
  focus.** Add-ons' own held keys will not work on the host by themselves; the workaround is
  that the host plugin calls the public callback itself (section 23).

### Single presses

`VESSEL::SendBufferedKey` (`VesselAPI.h:3311`, `Vessel.cpp:11504`) →
`Vessel::ConsumeBufferedKey` (`Vessel.cpp:3764`), on **any** vessel:

- first `clbkConsumeBufferedKey` of the vessel itself (add-on keys);
- then the vessel's standard processing: autopilot modes, RCS on and mode, undocking,
  aerodynamic control mode (Alt+Numpad/), a clearance request (Ctrl+C);
- HUD keys are here too, but they act on the focus vessel's HUD — do not forward them.

`oapiSimulateBufferedKey` and `oapiSimulateImmediateKey` work only with the focus vessel.

### Joystick

- The core opens the joystick in `DISCL_EXCLUSIVE | DISCL_FOREGROUND` mode
  (`Src/Orbiter/Di7frame.cpp:190-191`), only if it is set in the settings.
- There is no callback for plugins. But the polling result is available: on the client
  `VESSEL::GetManualControlLevel (group, MANCTRL_ANYMODE, MANCTRL_JOYSTICK)` returns
  the stick deflection per RCS group (`VesselAPI.h:3139`, `Vessel.cpp:8930`).
  The throttle lever sets a permanent main engine level of the focus vessel
  (`Orbiter.cpp:2483-2493`), it is visible through `GetThrusterGroupLevel`.
- A plugin's own DirectInput polling will most likely not get the device while the core's joystick
  is on (exclusive mode). Not checked.

### PR #735 with the new input is closed (2026-12-29)

PR orbitersim/orbiter#735 (TheGondos, "[Prototype] Support for multiple input controllers") changed input:
DirectInput → SDL3, a graph of "actions" for controllers, an action API for add-ons. The author closed it
without merging: part of the rendering was made with the help of an LLM, which the Orbiter rules
forbid (decision 63).

Nothing changes for OLC: the Orbiter input stays as it is, and the workaround for add-ons' held keys
(section 23) did not depend on the PR. The PR did not solve cockpit clicks. If a similar input is offered
again, check:

- whether an action reaches a vessel not in focus: in the prototype only the vessel in focus on this
  machine got it, and the host would not learn about the pilot's action on the client;
- whether the plugin callbacks are called: the controller buttons of the prototype acted on the vessel in
  focus bypassing them, and such a press would not get into `KEY`;
- whether `GetManualControlLevel` on the client sees the joystick.

### `oapiGetKeyState`

`OrbiterAPI.h:6695`, implementation `OrbiterAPI.cpp:2492`: returns the same `simkstate`.
In `clbkPreStep` this is the state of the **previous frame**: `UserInput` comes after `UpdateWorld`.
Empty when an ImGui window has taken the keyboard.

### Mouse and MFD

- `clbkProcessMouse` is called before the core; `true` blocks the event for the core.
- The SDK's MFD functions (`oapiSendMFDKey`, `oapiProcessMFDButton`, `OrbiterAPI.h:5127, 5158`)
  work with the MFDs of the focus vessel. For the "crew" mode the second participant's MFD is their
  own Orbiter instance, where this vessel is in focus.

## 8. Scenarios, sessions, creating vessels

### Scenarios

- `oapiSaveScenario (fname, desc)` (`OrbiterAPI.h:6375`, `Orbiter.cpp:1496`) writes **only to
  a file** in the `Scenarios` folder. Contents: description, system and date, focus, camera, panel,
  all vessels (`Vessel::Write`, `Vessel.cpp:8650`: name, class, `clbkSaveState` lines).
- **The world must be saved between time steps.** In the middle of a step (`clbkPreStep`, `clbkPostStep`) Orbiter
  writes the new time (`td.MJD1`) but still the old vessel positions (`GPos ()` takes them from `s0`, and the new ones
  get there in `EndTimeStep`). The vessels in the file are one step behind: in a low orbit about 130 m at x1 and 60
  frames per second, and as many times more under time acceleration (confirmed by a measurement, task 3.42). This is
  issue [792](https://github.com/orbitersim/orbiter/issues/792) in Orbiter. The OLC host saves the world from the window
  timer: Orbiter handles Windows messages between steps (`Orbiter.cpp:1087-1095`), and its own quick save works there too.
- **A scenario cannot be loaded from a plugin at run time through the SDK.** There is no function;
  the internal `Orbiter::Launch` (`Orbiter.cpp:707`) is called only from Launchpad and from the
  command line (`-s`). `oapiExitOrbiter` simply ends the process. But the plugin can
  close the session and press "Launch" in Launchpad itself — checked on a test rig, section 18.

### Plugin life

- Plugins are loaded once when Orbiter starts and live between sessions. Every session is
  a pair of `clbkSimulationStart` / `clbkSimulationEnd` on the same module object. All session
  state (vessel handles, tables) is reset in these callbacks.
- `clbkSimulationEnd` is called **after** the world is destroyed (`Orbiter.cpp:970`, after
  `DestroyWorld`), contrary to the description in `ModuleAPI.h:127`. Vessels must not be touched in it.
- `clbkNewVessel` is not called for vessels from the scenario, only for those created at
  run time, and before their setup is finished (`Orbiter.cpp:1296-1313`).

### Creating and deleting

- `oapiCreateVesselEx (name, classname, VESSELSTATUS2*)` (`OrbiterAPI.h:2868`) creates
  at once, the handle is valid immediately.
- **If there is no class file, Orbiter terminates abnormally** (`TerminateOnError` → `exit(1)`,
  `Vessel.cpp:129-130`). The client must check that `Config\Vessels\<class>.cfg` exists before
  creating.
- An add-on's internal state (the `clbkSaveState` lines) cannot be passed to a new vessel:
  `clbkLoadStateEx` is called only when a scenario is read.
- `oapiDeleteVessel` (`OrbiterAPI.h:2886`) only marks the vessel; deletion happens at the end of the frame
  (`KillVessels`, `Orbiter.cpp:1320`). Deleting the last vessel that can have the
  focus closes the session.

### How to recognize "the same vessel"

- `OBJHANDLE` is just a pointer inside the process (`OrbiterAPI.h:145`). It is not sent over the network.
- Vessels are matched by **name** (`oapiGetVesselByName`, case-insensitive search,
  `Psys.cpp:126-131`). The core does not check name uniqueness, and a vessel cannot be renamed from the SDK.
  The host makes sure names are unique itself.
- The reference body, base and docking target in `VESSELSTATUS2` are handles too; their names go over the network.

## 9. Docking and superstructures

- Docked vessels are merged into a superstructure (`Src/Orbiter/SuperVessel.h`): it is
  integrated as one body, and the positions of the parts are derived from it.
- `DefSetStateEx` on a part of a superstructure: position and velocity move **the whole assembly**
  (`SuperVessel::RPlace`, `SuperVessel.cpp:291-314`), while the attitude is written only into the part and
  overwritten on the next step. The assembly's attitude is set by `SetGlobalOrientation` and
  `SetAngularVel` — they take the superstructure into account. Checked on the stand (stage 3.5): the client flies the stack through one vessel and leaves the others alone.
- `VS_DOCKINFOLIST` in `DefSetStateEx` at run time only rearranges pointers and does not
  create a superstructure — do not use it.
- `VESSEL::Dock (target, n, tgtn, mode)` and `Undock (n)` (`VesselAPI.h:4566, 4581`) work
  on any vessel. Mode 0 — no teleport, for vessels that are already aligned.
- The partner's ports — through `GetStatusEx` with `VS_DOCKINFOLIST` (`dockinfo[].idx`, `ridx`, `rvessel`).

For OLC: docking on the client is repeated only after the host's message, in mode 0, when the
vessels are already aligned; after that the assembly is driven through one vessel.

## 10. Flight recording playback

Orbiter already has "a vessel controlled from outside": the recording playback mode.

- `Vessel::FRecorder_Play` (`Src/Orbiter/FlightRecorder.cpp:479`): position and velocity
  are interpolated with a cubic polynomial between recorded points, attitude with
  quaternion interpolation.
- While playback runs (the `bFRplayback` flag), the core ignores attempts to change thruster
  levels (`Src/Orbiter/Vessel.h:441` and further), direct position setting
  (`Vessel.cpp:904`) and surface contact calculation (`Vessel.cpp:7294`).
- This mode is not available from the SDK.

For OLC this is a model of how the client should drive "foreign" vessels. If `DefSetStateEx`
turns out too crude, the natural hook for a PR to the core is "an external vessel state
source" modelled on playback.

### Can playback be adapted for the OLC client (2026-12-19, base `1f4bde6e`)

No: it would be a workaround worse than the original problem.

- The recording is read **once**, when the vessel is created: `FRecorder_Read`
  (`FlightRecorder.cpp:357`) loads `.pos`/`.att` into memory in full, and then `FRecorder_Play`
  only interpolates. Live data from the network cannot be fed in, except through the core's
  private memory.
- The mode is switched on **only by the scenario**: the vessel's `FLIGHTDATA` line
  (`Vesselstatus.cpp:380-381`) → `bRequestPlayback` → reading at creation (`Vessel.cpp:769-772`).
  It cannot be switched on from the SDK. If the vessel in focus is in playback, the whole of
  Orbiter goes into playback mode (`Orbiter.cpp:844-845`).
- The mode blocks what OLC relies on: `DefSetStateEx` → `InitOrbiting` → `RPlace` →
  `RPlace_individual` returns at once (`Vessel.cpp:904`, "ignore explicit state vector setting
  during playback"); thruster levels (`Vessel.cpp:11023-11049`) and autopilot modes
  (`:3666`, `:8034`) are ignored.

What the code confirms for the forum request: in playback the core does skip
`RigidBody::Update` (`Vessel.cpp:7215`, for a supervessel `SuperVessel.cpp:733`), surface
contact (`:7265`, `:7276`, `:7294`) and collisions (`:7487`). The branch already exists; the
request should be for **a separate flag** next to it (the post's example is
`VESSEL::SetExternalState`) under which the core skips the dynamics but accepts the state from
the plugin, not for reusing playback. The main benefit is not saving computation (small for a
few vessels) but that the core stops fighting the plugin over collisions and surface contact.

## 11. Vessel collisions

- The new collision core is `Src/Orbiter/CollisionCore.h` (GJK and EPA for convex hulls),
  added on 25.10.2026 as the first of three parts. It is used in `Vessel.cpp:6320` and further
  (hull intersection) and `Vessel.cpp:6653` (penetration depth when resolving a collision).
- Commit `b0c518ab` (07.11.2026) fixed mesh collision bugs: the hull
  is recomputed on an animation change if the animation moves part of the collider
  (`SetAnimation`, `Vessel.cpp:8396-8419`); in a superstructure stabilization is turned off right after a collision
  (`SuperVessel.cpp:758-766`); the overlap check when
  imposing a state became deferred (section 5).
- Turned on by the `VesselCollision` parameter in `Orbiter.cfg`, on by default
  (`Src/Orbiter/Config.cpp:50`, `:617`).
- There are unit tests: `Tests/Collision.CollisionCore.cpp`.

For OLC: on the host collisions are part of the shared physics. On the client they must be turned off so that
they do not argue with the host's states.

## 12. Stage 1 questions

Answers obtained by reading the code (to be confirmed in operation):

1. **How often `DefSetStateEx` can be called.** No side effects accumulating from frequent
   calls were found; the cost is the recalculations from section 5. Call it in `clbkPreStep` (section 3).
2. **A vessel on the surface.** Status 1 — once on landing, after that the core holds the vessel
   itself; a rolling vessel — like a flying one (section 6).
3. **Loading a scenario from the plugin** — impossible through the SDK (section 8); a working path through
   Launchpad was checked on a test rig (section 18).
4. **Superstructures** — position through any vessel of the assembly, attitude through
   `SetGlobalOrientation` (section 9).
5. **Joystick** — on the client it is read through `GetManualControlLevel` and the main engine
   level (section 7).

Still open:

1. The real smoothness and load of `DefSetStateEx` at 20–30 Hz.
2. The attitude behaviour of a part of a superstructure.
3. The client's own control: the client's core applies the player's input to the local copy of the vessel
   (it is in focus), and that copy has time to move before the host's state arrives. This may work as
   free "prediction" or may give jerks. Decided after stage 1.

## 13. Check against Orbiter (upstream)

Orbiter evolves, and OLC must not get stuck on a random commit between releases. So the main
project is checked regularly. Since 2026-12-30 (decision 62) the base is pinned to the release tag
`2026`: the check only watches `main` and reports; it does not move the base.

### When

- The AI agent — on the first scheduled run of every working day;
- the owner — when they have updated the clone themselves;
- always — before the start of every stage and when an Orbiter release comes out.

### How

1. Update the clone: `git -C ~/Documents/github/orbiter pull --ff-only`. Only if the clone is clean
   (`git status` is empty) and on the `main` branch; otherwise do not touch it and ask the owner.
2. See what is new: `git log --oneline <base>..HEAD` and `git diff --stat <base>..HEAD`.
3. Pick what matters for OLC: `Orbitersdk/include/`, `Src/Orbiter/` (frame, time, input,
   vessel state, superstructures, collisions, scenarios, Launchpad, command line),
   `CMakeLists.txt` and `CMakePresets.json`, and also new releases, tags and milestones on GitHub.
4. Sort it out. The base is pinned to the tag `2026` (decision 62), so no outcome moves it:
   - **nothing important** (documentation, CI, other people's add-ons) — a line in the log;
   - **places from this map are affected** — write in the log what changed and what it means for moving to
     the next release. Do not recompute the line references: they belong to the base;
   - **the concept changes** (a new API that replaces our workaround; an SDK change
     breaking compatibility; a maintainers' decision contradicting the OLC plan) or **a fix of 2026 is
     out** (for example, 2026.1) — a question to the owner in `QUESTIONS.md`, a report to the main session
     and an entry in `DECISIONS.md` after the answer.
5. Look at the fork [OrbiterXR](https://github.com/OrbiterXR/orbiter-xr) (the subsection below) and add the
   outcome to the same line of the log.
6. Look at the feedback on OLC: the forum thread and the issues (the subsection "Feedback from people" below), the outcome goes into the same line.
   Also see what is new in the issues from the subsection "Orbiter issues we watch".
7. Moving the base commit (only by the owner's decision, see above): replace the hash in both language versions of `README.md` from `docs/`
   (condition 3), this file, `SDK-CHEATSHEET.md`, `QUICKSTART.md`, `CREDITS.md`, `tools/package/THIRD-PARTY-NOTICES.txt`, the `ORBITER_COMMIT` variable in
   `.github/workflows/build.yml` (the full hash) and add a line to the log below.

### Orbiter issues we watch

- **[792](https://github.com/orbitersim/orbiter/issues/792): saving in the middle of a step** writes the new time with the
  old vessel positions. OLC works around it on its side (task 3.42) and does not need the fix in Orbiter. What matters
  is how it is made: if `oapiSaveScenario` starts to delay writing until the end of the step, the host will read an old
  file or find none, and a new participant will not get the world (`saveWorld` in `plugin/host_side.cpp` reads the file
  right after saving). Then the host must learn to wait for the file before we move to a new release. To look:
  `gh issue view 792 -R orbitersim/orbiter --comments`.

### The OrbiterXR fork

A fork for 64-bit Windows only, created on 2026-12-02, maintained by DarkWanderer and dbeachy1 (the author of
XRSound). OLC has not been checked with it, the base stays the official 2026 release. We look once a day (the
owner, 2026-12-30), read only through `gh`: do not clone, do not build, write nothing there.

- **What is new on `main`** since the last check: `gh api "repos/OrbiterXR/orbiter-xr/commits?since=<date>"`. What
  matters: the SDK, input and cockpit clicks, vessel state, docking, time acceleration, scenarios.
- **Releases:** `gh release list -R OrbiterXR/orbiter-xr -L 3`.
- **Issue [#87](https://github.com/OrbiterXR/orbiter-xr/issues/87):** a list of possible errors in the code of the
  2026 release, found by reading. What matters most for OLC is the coordinates of docked vessels on the surface:
  not checked in OLC.
- **Report to the owner** if a release that is not a pre-release is out, an error from #87 is confirmed and
  affects OLC, or passing clicks to plugins appears. Everything else goes only into the log.

The starting point: `main` at `4ea5445a`, the release `2027.1.0-beta3` (a pre-release). In it time acceleration is no
longer dropped near another vessel.

### Feedback from people

We look once a day (the owner, 2026-12-30), read only: the owner answers people.

- **The forum:** [the OLC thread](https://www.orbiter-forum.com/threads/43945/), messages newer than the last check. The
  page is read in the built-in browser, without signing in.
- **GitHub:** issues and PRs in OLC, new ones and those with new replies: `gh issue list -R flybasist/orbiter-lan-coop --state all`
  and `gh pr list -R flybasist/orbiter-lan-coop --state all`.
- **Any reply from a person** is reported to the main session at once: who, where, the point, a link. Nothing new —
  "no feedback" in the log. If the forum could not be opened, write exactly that, not "no feedback".

### Check log

| Date | Range | What came in | Effect on OLC | New base commit |
|---|---|---|---|---|
| 2026-11-07 | `9721ab8d..b9bd0785` | 3 commits: automatic changelog, `.github/workflows/` files | None: code and SDK did not change, line references are the same | `b9bd0785` |
| 2026-11-08 | `b9bd0785..b0c518ab` | 1 commit: `[CORE] Hotfix mesh collider bugs (#726)` — `Vessel.cpp`, `Vessel.h`, `Vesselstatus.cpp`, `SuperVessel.cpp`, D3D9Client | The map is affected: line references for these files were recomputed; `SetState2` defers the overlap check (section 5), `SetAnimation` recomputes the collision hull (sections 11, 17). The SDK did not change, the OLC concept is the same | `b0c518ab` |
| 2026-11-09 | `b0c518ab..b0c518ab` | No new commits; no new tags or releases | None | `b0c518ab` |
| 2026-11-09 | `b0c518ab..dabade26` | A second check on the same day: 1 commit `Use ImGui for text annotations (#729)` — `Orbiter.cpp`, `GraphicsAPI.cpp`, `DlgMgr.cpp/.h`, `Orbitersdk/include/GraphicsAPI.h`, D3D9Client | The map is affected: `Orbiter.cpp` line references were recomputed (+12 up to line 1590, −9 after 1735); `oapiCreateAnnotation` labels are drawn through ImGui (section 16, cheat sheet). SDK: only deprecation comments, the ABI is the same; the OLC concept is the same | `dabade26` |
| 2026-11-10 | `dabade26..dabade26` | No new commits; no new tags or releases | None. A follow-up of the 2026-11-09 move: in sections 3 and 7 the short `:NNNN` references to `Orbiter.cpp` missed during the move were recomputed; the references to `BroadcastImmediateKeyboardEvent` and `BroadcastBufferedKeyboardEvent` had been wrong before too — now the call and the implementation are given; section 16: `clbkWriteConfig` — `:685-686`. The other references to `Orbiter.cpp`, `DlgMgr.cpp`, `GraphicsAPI.cpp` and in the plugin were checked by line content. A repeated check: section 14 — `Orbiter::Run` `:1027-1087`, `UserInput` in the main loop — line 1060 (the same in `PLAN.md`, I1) | `dabade26` |
| 2026-11-16 | `dabade26..a7a3396e` | 4 commits: `[CORE] Distance display improvement` (#620) — `Astro.cpp`, `Astro.h` (`SciStr` without the `prefix` parameter, scientific notation with `e`), `MenuInfoBar.cpp`; no new tags or releases | None: the distance format in the info panels; the SDK and places from the map are not affected, line references are the same | `a7a3396e` |
| 2026-11-17 | `a7a3396e..a7a3396e` | No new commits; no new tags or releases | None | `a7a3396e` |
| 2026-11-18 | `a7a3396e..a7a3396e` | No new commits; no new tags or releases | None | `a7a3396e` |
| 2026-11-19 | `a7a3396e..a7a3396e` | No new commits; no new tags or releases | None | `a7a3396e` |
| 2026-11-23 | `a7a3396e..48c30c77` | 7 commits: `New CLI options (#721)` — `cmdline.cpp/.h`, `Config.cpp/.h`, `Orbiter.cpp/.h`, `TabVideo.cpp/.h` (new switches `-n --cfgname`, `-o`, `-O`, `-I`, `-i`, `-P`, `-R`, `-G`; `Config.cpp` rewritten to read and write streams); `Fix incorrect menu command ID assignment (#741)` — `RegisterMenuCmd` returned an id one greater than the one issued; `Don't error when several menu items have the same name` — `MenuInfoBar.cpp`; D3D9 `Mesh.cpp` (update flag for the bounding box after a group edit) | The map is affected: line references into `Orbiter.cpp` recalculated (+24 before 1100, +25 after; checked by function names), `Config.cpp` — `:617`; section 15 on the command line rewritten: there is now a settings file choice (`-n`), write protection (`-o`), start paused (`-P`) and without graphics (`-G`). SDK unchanged. Does not change the OLC concept: the switches are a possible improvement for running several instances, the decision is the owner's; `RegisterMenuCmd` is not used by the OLC plugin | `48c30c77` |
| 2026-11-24 | `48c30c77..48c30c77` | No new commits; no new tags or releases | None | `48c30c77` |
| 2026-11-25 | `48c30c77..48c30c77` | No new commits; no new tags or releases | None | `48c30c77` |
| 2026-11-26 | `48c30c77..48c30c77` | No new commits; no new tags or releases | None | `48c30c77` |
| 2026-11-27 | `48c30c77..48c30c77` | No new commits; no new tags or releases | None | `48c30c77` |
| 2026-11-28 | `48c30c77..48c30c77` | No new commits; no new tags or releases | None | `48c30c77` |
| 2026-11-29 | `48c30c77..48c30c77` | No new commits; no new tags or releases | None | `48c30c77` |
| 2026-11-30 | `48c30c77..48c30c77` | No new commits; no new tags or releases | None | `48c30c77` |
| 2026-12-01 | `48c30c77..10e30674` | 1 commit: `Fix Map MFD crash when relaunching a scenario (#757)` — `MfdMap.cpp` (the saved Map MFD parameters are restored only if the reference body is in the current planetary system), `VectorMap.cpp` (`SetCBody` accepts a null body); no new tags or releases | None: the OLC plugin does not use the Map MFD, the SDK has not changed. The reference in section 19 is recounted: `MfdMap.cpp:549` → `:556` (checked by line content) | `10e30674` |
| 2026-12-02 | `10e30674..10e30674` | No new commits; no new tags or releases | None | `10e30674` |
| 2026-12-03 | `10e30674..10e30674` | No new commits; no new tags or releases | None | `10e30674` |
| 2026-12-04 | `10e30674..10e30674` | No new commits; no new tags or releases | None | `10e30674` |
| 2026-12-05 | `10e30674..10e30674` | No new commits; no new tags or releases | None | `10e30674` |
| 2026-12-06 | `10e30674..10e30674` | No new commits; no new tags or releases | None | `10e30674` |
| 2026-12-07 | `10e30674..10e30674` | No new commits; no new tags or releases | None | `10e30674` |
| 2026-12-08 | `10e30674..10e30674` | No new commits; no new tags or releases | None | `10e30674` |
| 2026-12-09 | `10e30674..10e30674` | No new commits; no new tags or releases | None | `10e30674` |
| 2026-12-10 | `10e30674..10e30674` | No new commits; no new tags or releases | None | `10e30674` |
| 2026-12-11 | `10e30674..10e30674` | No new commits; no new tags or releases; #735: draft, updated 2026-12-09 | None | `10e30674` |
| 2026-12-12 | `10e30674..10e30674` | No new commits; no new tags or releases; #735: draft, updated 2026-12-11 | None | `10e30674` |
| 2026-12-13 | `10e30674..10e30674` | No new commits; no new tags or releases; #735: draft, updated 2026-12-12 | None | `10e30674` |
| 2026-12-14 | `10e30674..10e30674` | No new commits; no new tags or releases; #735: draft, updated 2026-12-13 | None | `10e30674` |
| 2026-12-15 | `10e30674..10e30674` | No new commits; no new tags or releases; #735: draft, updated 2026-12-13 | None | `10e30674` |
| 2026-12-16 | `10e30674..10e30674` | No new commits; no new tags or releases; #735: draft, updated 2026-12-13 | None | `10e30674` |
| 2026-12-17 | `10e30674..1f4bde6e` | 1 commit: `Fix external MFDs detaching strangely (#767)` — `DlgMgr.cpp`, two lines in `InitImGui` (`ConfigViewportsNoDefaultParent = false`: detached windows stay owned by the main window); no new tags or releases; #735: draft, updated 2026-12-16 | None: the SDK and the paths OLC uses did not change; the `DlgMgr.cpp` reference below the insertion is shifted by 2 lines | `1f4bde6e` |
| 2026-12-18 | `1f4bde6e..1f4bde6e` | No new commits; no new tags or releases; #735: draft, updated 2026-12-16 | None | `1f4bde6e` |
| 2026-12-19 | `1f4bde6e..1f4bde6e` | No new commits; no new tags or releases; #735: draft, updated 2026-12-18; it contains a prototype action API for add-ons (`oapiRegisterActionGroup`, `VESSEL::SubscribeActionGroup`) | None yet: the PR is not merged; once merged, review how add-on keys are forwarded (`INPUT`/`KEY`) | `1f4bde6e` |
| 2026-12-20 | `1f4bde6e..1f4bde6e` | No new commits; no new tags or releases; #735: draft, updated 2026-12-19 | None | `1f4bde6e` |
| 2026-12-21 | `1f4bde6e..1f4bde6e` | No new commits; no new tags or releases; #735: draft, updated 2026-12-20 | None | `1f4bde6e` |
| 2026-12-22 | `1f4bde6e..1f4bde6e` | No new commits; no new tags or releases; #735: draft, updated 2026-12-21 | None | `1f4bde6e` |
| 2026-12-23 | `1f4bde6e..1f4bde6e` | No new commits; no new tags or releases; #735: draft, updated 2026-12-22 | None | `1f4bde6e` |
| 2026-12-24 | `1f4bde6e..263bf5d3` | 2 commits: `[CORE/OVP] Fix #737 and add more debug visuals for colliders (#743)` — `Vessel.cpp` (~1000 lines: collision hull split into slices, clear zones near docking ports, `ResetDockApproachMask` called from `Psys.cpp FinaliseUpdate`), `Vessel.h`, `VesselAPI.h` (5 new collider debug functions: `GetCollisionClearZoneHullIndices`, `GetDockingCollisionDebug`, etc.), D3D9Client; `fix non-zero SSB position and velocity (#770)` — `spice.cpp`, ephemeris; no new tags or releases; #735: draft, updated 2026-12-23 | Map affected: line references into `Vessel.cpp`, `VesselAPI.h`, `Psys.cpp` recomputed (97 references verified by line text). Vessel state, input, time and protocol untouched; the new SDK functions are collision debugging only, not used by OLC | `263bf5d3` |
| 2026-12-25 | `263bf5d3..263bf5d3` | No new commits; no new tags or releases; #735: draft, updated 2026-12-24 | None | `263bf5d3` |
| 2026-12-26 | `263bf5d3..bd82a723` | 5 commits (branch colliders-2): `[CORE/OVP] Fix docking clearzones, better collider visualization and telemetry`, `[OVP/D3D9] Add visual toggle to Launchpad`, `[CORE] Fix missing colliders for filename-loaded vessel meshes`, `[CORE] Apply colliders to filename-loaded vessels` — `Vessel.cpp` (+45/−20: collision mesh cache in `meshlist`, `GetColliderMesh`, `UpdateDockClearZones`), `Vessel.h`, D3D9Client; no new tags or releases; #735: draft, updated 2026-12-24 | The map is affected only by line shifts: `Vessel.cpp` references after line 3354 recalculated (+2…+22). SDK and protocol untouched | `bd82a723` |
| 2026-12-27 | `bd82a723..bd82a723` | No new commits; no new tags or releases; #735: draft, updated 2026-12-24 | None | `bd82a723` |
| 2026-12-28 | `bd82a723..bd82a723` | No new commits; no new tags or releases; #735: draft, updated 2026-12-24 | None | `bd82a723` |
| 2026-12-28 | `bd82a723..cc986191` | A second check on the same day (the main session): 6 commits — `Body statevector refactoring (#738)` (`Body`, `Rigidbody`, `SuperVessel`, `Vessel`, `Psys` and others), a crash without a focus vessel (#761), the 2026 release preparation (#773, #723, #774), CI (#760). The `2026-rc1` tag is set on `cc986191`, but its packaging in GitHub Actions failed, there is no archive; #735: draft, updated 2026-12-24 | The map is affected: sections 3 and 5 are rewritten for the `S0` and `S1` buffers, line references recomputed. The SDK (`Orbitersdk/include`) did not change; by the code `DefSetStateEx`, landing and flying a bundle work as before, the rig check is task 3.35 | `cc986191` |
| 2026-12-29 | `cc986191..d25b9d8e` | 5 commits: release CI (`release.yml`, #776, #777, #778, #779), `CONTRIBUTING.md` and `CODE_OF_CONDUCT.md` (#724), two lines in the Orbiter README; no new tags (`2026-rc1` exists); #735: draft, updated 2026-12-24 | None: code, SDK and the places on the map are untouched | `d25b9d8e` |
| 2026-12-30 | `d25b9d8e..751567d5` | 6 commits: release CI only (`release.yml`, #780–#785); no official 2026 release yet (only tag `2026-rc1`); #735: **closed** unmerged (draft, closed 2026-12-29) | None: code, SDK and places from the map untouched; the action API prototype from #735 will not arrive, so keep our own `INPUT`/`KEY` path | `751567d5` |
| 2026-12-30 | `751567d5..df8e7281` | Pinning the base to the release tag `2026` (task 3.34, decision 62): 3 commits, only `release.yml` (#786–#788); `main` equals the tag | None: code, SDK and places from the map untouched, line references unchanged. From this day the check does not move the base | `df8e7281` |
| 2026-12-31 | `df8e7281..b62b78f3` | 1 commit: `[XRSound] Initialize looping sounds correctly (#789)` — `Sound/XRSound/src/ISound.cpp`; release 2026 unchanged; #735: closed. OrbiterXR fork: no new commits, latest release `2027.1.0-beta3` (pre-release), #87 unchanged. Feedback: no new replies from people on the forum (the last post is the owner's, 2026-12-30; the first post has only likes), no issues or PRs in OLC | None: SDK and mapped places untouched | `df8e7281` (tag `2026`) |
| 2027-01-01 | `b62b78f3..b62b78f3` | No new commits; no new tags or releases. OrbiterXR fork: no new commits, latest release `2027.1.0-beta3` (pre-release), #87 unchanged. Feedback: one reply from a person on the forum — Boxx (author of OMX), 2026-12-31, friendly; the owner has already answered in the same thread; no issues or PRs in OLC | None | `b62b78f3` (tag `2026` — `df8e7281`) |
| 2027-01-02 | `b62b78f3..b62b78f3` | No new commits; no new tags or releases (a rolling pre-release "development build" of 2027-01-01 exists on GitHub). OrbiterXR fork: no new commits, latest release `2027.1.0-beta3` (pre-release), #87 has no new replies. #792 is open, updated 2026-12-31. Feedback: no new replies on the forum; no issues or PRs in OLC | None | `b62b78f3` (tag `2026` is `df8e7281`) |

## 14. The plugin outside the frame: pause, windows, threads

Research I1 (2026-11-07).

### The main loop

`Orbiter::Run` (`Orbiter.cpp:1070-1130`) does one of two things per iteration:

- if the Windows queue has a message, it processes it (`DispatchMessage`);
- otherwise, during a session, it makes a step: `BeginTimeStep` → `UpdateWorld` → `EndTimeStep` →
  `UserInput` (only if the window is active, line 1060) → `Render3DEnvironment`.

During a session the loop does not sleep — neither while paused nor with an inactive window (`PeekMessage`).
The only delay is the frame rate limiter in D3D9Client (`D3D9Client.cpp:1285-1290`)
or VSync; in console mode without graphics there is no limiter. So the host itself thins out
sending states to 20–30 Hz. In Launchpad the loop waits for messages (`GetMessage`).

### What is called while paused

| Callback | While paused |
|---|---|
| `clbkPreStep`, `clbkPostStep` | No: only with `bRunning` (`Orbiter.cpp:1997, 2008`) |
| `clbkProcessKeyboard*` | Yes, but only for the active window |
| `clbkDeleteVessel` | May come: vessel deletion runs every frame (`Orbiter.cpp:2012`) |
| Drawing ImGui windows (`ImGuiDialog::OnDraw`) | Yes, if there is a graphics client and the window is open |
| Messages to your own Windows window (`WM_TIMER`, `WM_APP`) | Yes, always: while paused, with an inactive window, in console mode |

`oapi::Module` has no per-frame callback that would work while paused with any window.
The reliable way is the plugin's own hidden window (`HWND_MESSAGE`) with a timer or
`PostMessage`: otherwise a paused client with an inactive window will not learn that the host released the pause.

### How time commands are applied

- `oapiSetPause` only remembers the request; the pause changes at the start of the next step, where
  `clbkPause` is also called (`Orbiter.cpp:1232-1236, 1789-1798`).
- `oapiSetTimeAcceleration` takes effect at once, including while paused, and calls
  `clbkTimeAccChanged` at once. A core bug: both callback arguments are the new value
  (`Orbiter.cpp:1461-1465`), so the plugin must remember the previous warp itself.
- `oapiSetSimMJD` performs the time jump at once and calls `clbkTimeJump`.

### Threads

- There are no locks around the core state. `oapi*` functions and `VESSEL` methods are called only
  from the main thread.
- An example of linking threads with the main one is the server console (`console_ng.cpp:75-78, 277-289`):
  a command queue under a mutex, parsed in the main loop.
- The OLC scheme has no separate thread, everything is in the main one (decision 23 in [DECISIONS.md](DECISIONS.md)).

### DLL life

- `InitModule` and `ExitModule` are called from `DllMain` (`Orbitersdk.cpp:24-31`), under
  the Windows loader lock. Creating a thread in them, waiting for it or calling
  `WSAStartup` is not allowed. The network and the hidden window are created in `clbkSimulationStart` and
  destroyed in `clbkSimulationEnd`.
- `clbkFocusChanged` and loading vessel state from the scenario come before
  `clbkSimulationStart`.

Not confirmed by the code: whether D3D9 draws a minimized window; whether the loop stops while
the user drags the main window (for dialogs the core compensates with a timer,
`DlgMgr.cpp:337-346`). Checked at stage 0.

## 15. Two Orbiter instances on one machine

Research I2 (2026-11-07).

- **There is no protection against a second copy.** All mutexes in the core are unnamed (`console_ng.cpp:277`,
  `Interpreter.cpp:70`), there is no search for another copy's window.
- **The root is the process's current folder**, not the exe folder. All paths are relative:
  `Orbiter.cfg`, `Orbiter.log`, `Config\`, `Scenarios\`, `Modules\Plugin\`
  (`Orbiter.cpp:74, 210, 402, 459`, `Config.cpp:35-42`). The settings file name can now be changed with `-n/--cfgname` (see below).
- **There are no switches to choose folders, but the settings file name can be chosen** (since 2026-11-23, #721).
  All switches (`cmdline.cpp:165-188`): `-S/--scenario`, `-s/--scenariox` (a scenario and exit after the
  session), `-x/--fastexit`, `-v/--openvideotab`, `-l/--keeplog`, `-f/--fixedstep`,
  `-T/--maxsystime`, `-t/--maxsimtime`, `--maxframes`, `-p/--plugin` (enable the plugin
  `Modules\Plugin\<name>.dll`), `-h/--help`; new ones: `-n/--cfgname=<name>` (settings file instead of
  `Orbiter.cfg`), `-o/--cfgreadonly` (do not write settings), `-O/--cfgcoutonly` (write to stdout),
  `-I/--cfgcinonly` and `-i/--cfgcinadd` (read settings from stdin), `-P/--paused` and
  `-R/--unpaused` (start paused or not; `-t` and `--maxframes` imply "unpaused"),
  `-G/--nographics` (do not load a graphics client, console mode only).
  OLC does not use these switches yet; `-n` and `-o` would allow several instances with
  different settings from one folder (see the next item); the decision is the owner's.
- **Two instances from one folder get in each other's way:**
  - `Orbiter.cfg` is overwritten;
  - `Orbiter.log` is truncated by the second instance;
  - shared `Scenarios\(Current state).scn` and `Scenarios\Quicksave\` (each process has its own
    counter — files get overwritten);
  - the flight recording folder `Flights\` may be deleted entirely (`FlightRecorder.cpp:776-789`);
  - the D3D9Client log and cache.
- **The registry** is not written by Orbiter; it opens no network ports — there are no conflicts there.
- **Input.** Keyboard and mouse are non-exclusive and only for the window in focus (`Di7frame.cpp:151, 171`).
  The joystick is captured exclusively (`Di7frame.cpp:191`), but only if it is enabled in the
  settings; it must be turned off in the second instance.

**The procedure for stage 0:** two copies of the `install` folder (`host` and `client`), each
started from its own folder, in windowed mode. Folders Orbiter only reads
(textures, meshes, sound) need not be copied, they can be linked. How DirectInput and D3D9
behave with two processes is checked on a test rig.

**Checked on a test rig (2026-11-17, Windows 11 ARM, without a graphics client):** two copies
(`C:\olc\host`, `C:\olc\client`, a shared `orbiter.bsp` via a hard link) were started
at the same time with the `Checklists\Quickstart` scenario and the `-p OrbiterLanCoop` switch. Both
loaded the plugin, ran for 20 s and exited with code 0, the logs did not mix. With D3D9Client
it was checked the same day: two copies side by side on screen ([PLAN.md](PLAN.md), stage 1).

## 16. The plugin interface: Launchpad and windows in the simulation

Research I4 (2026-11-07).

### Launchpad

- The plugin adds an item to the "Extra" tab: the `LaunchpadItem` class
  (`OrbiterAPI.h:2284`), registered with `oapiRegisterLaunchpadItem` in `InitModule`, removed in
  `ExitModule`. `Name`, `Description`, `clbkOpen`, `clbkWriteConfig` are overridden.
- The item's window is an ordinary modal Win32 dialog from the DLL resources: there is no ImGui in Launchpad,
  it is created only for a session. Examples: `Orbitersdk/samples/LaunchpadParamTemplate`,
  `Src/Plugin/LaunchpadExtensions/AtmConfig`.
- `clbkWriteConfig` is called before every session starts (`Orbiter.cpp:713-714`): this is
  the only "a scenario is starting now" moment, and the start cannot be cancelled from it.
- **There is no public API to start a scenario**, but Launchpad is an ordinary Win32 dialog in the same
  process, and the plugin can select a scenario and press "Launch" itself (section 18, checked on a
  test rig). The fallback is restarting `orbiter.exe -s <scenario>`; the exe path is
  `GetModuleFileName(oapiGetOrbiterInstance())`, the Orbiter root is the process's current folder.

### Windows in the simulation (ImGui)

- The `ImGuiDialog` class (`OnDraw` is overridden), opened with `oapiOpenDialog(ImGuiDialog*)`.
  Drawing happens from `Render3DEnvironment` every frame, including while paused
  (`Orbiter.cpp:1040-1049`).
- The example is `Src/Plugin/Framerate/Framerate.cpp`: the module inherits both `Module` and
  `ImGuiDialog`. The plugin includes `imgui.h` and links with ImGui from the Orbiter build.
- Opening a window for the player: `oapiRegisterCustomCmd` (the Ctrl+F4 list) and
  `oapiRegisterCustomMenuCmd` (a menu button). While an ImGui window has focus, it takes the
  keyboard (`Orbiter.cpp:2571-2579`).
- Catches: `oapiOpenDialog` crashes outside a session — there is no window manager
  (`OrbiterAPI.cpp:2182-2186`); the window manager is recreated in every session; without a
  graphics client there is no ImGui.
- Old Win32 dialogs (`oapiOpenDialog` with `DLGPROC`) still work, but new Orbiter windows
  are written with ImGui.

### Text without a window

- `oapiAddNotification` — pop-up notifications (connected, disconnected).
- `oapiCreateAnnotation` — permanent text on screen, only in a session and with a graphics
  client. Since commit `dabade26` the label is drawn through ImGui: `DialogManager::ImGuiNewFrame`
  goes over all labels (`DlgMgr.cpp:573-575`), so it is visible while paused too, but disappears
  together with the windows when the interface is hidden (`Orbiter.cpp:1043-1044`). The text is expected in UTF-8;
  a string that is not valid UTF-8 is treated as Windows-1252 and converted
  (`ScreenAnnotation::SetText`, `GraphicsAPI.cpp:837`). The SDK call and the ABI are the same; `GraphicsClient::clbkCreateAnnotation`
  is marked deprecated and no longer used by the core.
- `oapiDebugString` — one line for debugging; not recommended in released
  modules.

## 17. Vessel state beyond motion

Research I5 (2026-11-07). What else the client needs to see the same as the host.

### What `VESSELSTATUS2` contains and what `DefSetStateEx` does with it

- **Contains:** position, velocities, attitude, status, fuel per tank, thruster levels,
  dockings, transponder (`OrbiterAPI.h:1241-1369`).
- **Does not contain:** total and empty mass, autopilot modes, RCS mode, navigation frequencies,
  attachments (`AttachChild`), animations, lights and beacons, wheel brakes, the internal
  state of the vessel module.
- **Fuel** is stored in the status as a level 0…1 (`Vesselstatus.cpp:688-695`), the total
  mass is computed by the client itself. The empty mass (`emass`) is changed by add-ons themselves (DeltaGlider
  passengers, Atlantis cargo) — it must be sent separately.
- **Dockings** via `VS_DOCKINFOLIST` are only recorded, no assembly is created —
  this is for creating a vessel. During a session — `Dock` and `Undock` (section 9).
- `DefSetStateEx` does not call the vessel module's callbacks (`clbkLoadStateEx` and others).

### Thrusters, fuel and exhaust

- The exhaust is drawn by the level of each thruster (`Vessel.cpp:1402`), so the protocol carries
  thruster levels, not group levels.
- **The core zeroes a thruster without fuel every step** (`Vessel.cpp:4069`). If the client's copy of the
  vessel has an empty tank, there will be no exhaust. So fuel is applied before thrust
  and must not drift far from the host.
- The thrust on the client is real: the client's physics accelerates the vessel between state
  impositions (`Vessel.cpp:3883-3889, 4054-4075`). Since the state is imposed every frame,
  the error is no more than one step — this works as prediction.
- A vessel on the surface with non-zero thrust switches to flight by itself (`Vessel.cpp:7239-7251`).
- Autopilots must not be turned on for the vessel copy on the client: they add their own thrust on top of
  the imposed one.
- Engine sound comes from the XRSound add-on, not the core; it takes the thruster group levels and
  plays for vessels not in focus too.

### Animations, lights, add-on keys

- **Animations** are read and set without knowing the class (`GetAnimPtr`, `SetAnimation`,
  `Vessel.cpp:8396-8419, 10555-10569`), but only as a picture and a collision hull:
  the module's internal state (for example, "gear down" on the DeltaGlider) does not
  change from this, and it affects the physics (touchdown points, `GearSubsys.cpp:244-248`). Animation numbers have no general meaning — each
  class has its own.
- **Lights and beacons** are read and set without knowing the class (`GetBeacon`, `GetLightEmitter`,
  `VesselAPI.h:5158-5165, 5222`).
- **Repeating keys on the client** (`SendBufferedKey`) is dangerous: the gear, nose
  cone and airlock keys are toggles, and a lost press inverts the state forever.
  It is suitable only for known classes and "set state" commands (stage 3).
- **Attachments** (`AttachChild`) are not part of the status; an attached vessel moves together
  with its parent. An "attach/detach" event is sent, not a position.

### What the copy on the client can decide by itself (risk of drift)

- auto-docking (`Vessel.cpp:7503-7554`) — section 9;
- collisions and destruction at a relative speed above 500 m/s
  (`Vessel.cpp:6901-6905`) — collisions are turned off on the client;
- random DeltaGlider failures (`DeltaGlider.cpp:687-727`);
- Atlantis creates and deletes vessels itself (tank, boosters, MMU) — on the client this gives
  extra vessels. This is a stage 4 question (add-on vessels).

A module's internal state as a whole is passed only through a scenario (`clbkSaveState`);
there is no standard way to load it into an already living vessel on the client.

## 18. Starting a scenario sent by the host from the plugin (stage 2 reconnaissance)

Reconnaissance on 2026-11-17: the main risk of stage 2 is whether the client plugin can start the world
sent by the host. Checked with a throwaway plugin on a test rig (Windows 11 ARM, D3D9Client).

**What the core does when a session closes** (`Orbiter::CloseSession`, `Orbiter.cpp:924`), in
order:

1. saves the world to `Scenarios\(Current state).scn` (`Orbiter.cpp:935`);
2. shows Launchpad — when shown, it selects `(Current state)` in the list
   (`TabScenario.cpp:252`, `RefreshList`);
3. deletes the world and only then calls `clbkSimulationEnd` of the plugins (`Orbiter.cpp:970`).

The "Launch" button (`IDLAUNCH = 1000`, `resource.h:135`) takes the scenario selected in the list
(`IDC_SCN_LIST = 1090`) and calls `Orbiter::Launch` (`Launchpad.cpp:339-342`). Launchpad is
an ordinary Win32 dialog in the main thread, so the plugin can drive it itself.

**The checked path (it works):**

1. A session is running; the plugin closes it with a `WM_CLOSE` message to the simulation window (the thread's window titled
   `OpenOrbiter [...]`) — the same as the "Exit" button.
2. In `clbkSimulationEnd` the plugin writes the received scenario to
   `Scenarios\(Current state).scn`: the core has already saved its world there, and the file will not be
   overwritten again.
3. On a timer (Launchpad is already on screen) the plugin finds the Launchpad window (the thread's window with
   the `IDLAUNCH` button), among its child windows the `IDC_SCN_LIST` list, selects
   `(Current state)` in it (`TreeView_SelectItem`) and sends `WM_COMMAND IDLAUNCH`.
4. Orbiter starts a new session in the same process; the plugin stays loaded, its
   `clbkSimulationStart` is called again.

The result of the run: the second session has a vessel that was not in the world saved by the core —
it is exactly the received scenario that started. Between pressing "Launch" and the start of the session
about 17 s pass (the same as the first start: the world and textures are loaded again).

If the client connects from Launchpad (there is no session yet), steps 1–2 are not needed: the scenario
is written to the file, then step 3.

**What remains to be found out:**

- At the start of the second session D3D9Client writes `pDevice->Clear` errors to the log for about 0.6 s
  (code `0x88760868`, `D3DERR_DEVICELOST`), then the picture is normal. Whether this is the behaviour of a
  repeated session start in D3D9Client on the Parallels virtual graphics card or not —
  check on real hardware.
- The element numbers (`1000`, `1090`) and the simulation window title are not part of the SDK; when the
  base commit changes, check them against `resource.h`.
- It is better to write the host's scenario into a separate file (`Scenarios\OLC\...`) and select it in
  the list by path, so as not to overwrite the pilot's `(Current state)`; selecting by path is
  done in `RefreshList` (`TabScenario.cpp:215-233`) — the same tree walk.

**How it is done in the plugin (stage 2, checked 2026-11-17 on Windows 11 ARM with graphics):**

- The file is `Scenarios\OLC\Host world.scn`. Launchpad fills the list only when it is shown, so a
  file written later is not in it: the plugin adds the items `OLC` and `Host world` to the tree itself.
  Launchpad tells a file from a folder only by the "has children" flag (`GetSelScenario`,
  `TabScenario.cpp:541`), and builds the path from the item texts — a hand-added item works the same.
- The number `1090` is used twice in `resource.h`: `IDC_SCN_LIST` and the check box
  `IDC_OPT_VIS_SPECULAR` on another tab. The list is looked up by the number and the class
  `SysTreeView32`.
- "Launch" is pressed by a 0.3 s timer after the OLC dialog is closed, as in the reconnaissance, not
  from inside the modal dialog. The first attempt (from inside the dialog and looking up the list by the
  number only) started nothing; both places were fixed at once, which one was the cause was not found out.
  From "Connect" to the start of the session — 21 s.
- A vessel of an unknown class in a scenario crashes Orbiter the same way as `oapiCreateVesselEx`
  (`Psys.cpp`, `InitState` → `Vessel::Vessel` → `TerminateOnError`). So before starting it, the plugin
  removes from the received scenario the vessels of classes the client lacks
  (`core/scenario_filter.h`).

## 19. What the MFDs and DeltaGlider change in the vessel (reconnaissance 4.1)

Task 3.18 (2026-11-18), base commit `a7a3396e`. What the navigator does locally and what of it must
reach the pilot's vessel on the host.

### Standard MFDs

- Almost all MFDs (Orbit, Map, Align, Sync, Transfer, Landing, HSI, Surface) only **read** the vessel.
  The only writes into the vessel come from Comms and MFD Map.
- **Comms** (`MfdComms.cpp:171-172`) changes the NAV receiver frequencies (`Vessel::IncNavChannel`)
  and the transponder (`IncXpdrChannel`). From the SDK: `VESSEL::SetNavRecv`/`GetNavChannel`
  (`VesselAPI.h:5389`); a frequency is a step 0…NAV_RADIO_NSTEP, `freq = step*0.05 +
  NAV_RADIO_FREQ_MIN` (`Vessel.cpp:1087-1093`). A vessel has `nnav` receivers (2 by default,
  `Vessel.cpp:750`).
- **MFD Map** (`MfdMap.cpp:556`) sets the landing target `SetLandingTarget(Base*)`; it has no public
  SDK access and only affects hints (`Vessel.cpp:7382`). No need to send it.
- **Docking** changes nothing in the vessel except its own port selection (the IDS frequency of a
  port, `SetIDSChannel`, belongs to the target and is not changed by the navigator).
- Other MFD state (mode, target, reference) lives in the navigator's MFD and is not sent.

### Vessel modes

- Autopilots: `ActivateNavmode`/`DeactivateNavmode`/`GetNavmodeState` (`VesselAPI.h:898-925`) are
  readable and settable without knowing the class; the host can apply a mode to the pilot's vessel.
- RCS mode: `GetAttitudeMode`/`SetAttitudeMode` (`VesselAPI.h:3160`).
- Core autopilots must not run on the client copy (section 17), so modes are applied on the host
  and the pilot's client gets the result through the ordinary state.

### DeltaGlider

- Gear, nose cone, airlock, radiators and air brake state is kept in the vessel module and is not
  part of `VESSELSTATUS2` (section 17). It can be read and set through the class's Lua
  interface: `DG:Gear`, `Nosecone`, `Hatch`, `Retro`, `OLock`, `ILock`, `Radiator`, `ABrake`
  (`DGLua.cpp:52-61`); the plugin calls them through `oapiExecScriptCmd` (`OrbiterAPI.h:4512`).
  This only works for the DeltaGlider class.
- Panel and cockpit clicks (`clbkPanelMouseEvent`, `clbkVCMouseEvent`, `DeltaGlider.cpp:1546, 1648`)
  are called by the core only for the focus vessel with a loaded panel (`Pane.cpp:162-170`); a
  plugin cannot call another module's callback (the class is not exposed). Conclusion: **the host
  cannot apply the navigator's clicks**; a "command → Lua or SDK" path is needed.
- The DG control dialog (Ctrl+Space, `DeltaGlider.cpp:1697`) is the vessel's own dialog and is not
  moved to the host.

### What can be synchronized (candidates)

| What | How to read | How to set on the host | Needed |
|---|---|---|---|
| NAV frequencies, transponder | `GetNavChannel`, `GetXpdrChannel` | `SetNavRecv`, `SetXpdrChannel` | yes, stage 4 |
| Autopilots | `GetNavmodeState` | `ActivateNavmode` | per the answer to Q8 item 3 |
| RCS mode | `GetAttitudeMode` | `SetAttitudeMode` | pilot, not navigator |
| DG gear, cone, airlock | DG Lua | DG Lua | pilot only, stage 3 |

The fork is question Q11 in `QUESTIONS.md`.

## 20. The Orbiter flight recorder (reconnaissance 5.6)

Task 3.19 (2026-11-19), base commit `a7a3396e`. Sources: `Src/Orbiter/FlightRecorder.cpp`,
`Orbiter.cpp`, `Vessel.cpp`. Question: can the session flight be recorded so that review uses
Orbiter's stock playback.

### How recording works

- Recording is started only by `Orbiter::ToggleRecorder` (`Orbiter.cpp:1597`): the Ctrl+C key
  (`Keymap.cpp:214`, `Orbiter.cpp:2345`) or the `DlgRecorder` dialog (`DlgRecorder.cpp:38-52`).
  The SDK has no function to start recording, and a plugin cannot call a method of class `Orbiter`.
  The SDK only offers `VESSEL::Recording`/`Playback` and `VESSEL::RecordEvent`
  (`VesselAPI.h:4163-4187`, `Vessel.cpp:10587-10600`), which work when a recording is already
  running.
- The key arrives from the render window, so a server without graphics has nothing to start the
  stock recording with. The SDK does not let a plugin pass a key to the core (`SendBufferedKey`
  acts on a vessel, `VesselAPI.h:3311`). Recording during playback is forbidden (`Orbiter.cpp:1599`).
- Every vessel calls `Vessel::FRecorder_Save` each frame (`Vessel.cpp:7572`) if it has `bFRrecord`;
  only `ToggleRecorder` sets that flag.

### Files

Directory `Flights\<name>\` (`FlightRecorder.cpp:776-790`), all files are text. Times in them are
`SimT - SimT0` at the start of the recording.

| File | Contents |
|---|---|
| `<vessel>.pos` | Headers `STARTMJD`, `REF <body>`, `FRM ECLIPTIC` or `EQUATORIAL`, `CRD CARTESIAN` or `POLAR`; then lines "time x y z vx vy vz" (position and velocity relative to the `REF` body) |
| `<vessel>.att` | `STARTMJD`, `REF`, `FRM ECLIPTIC` or `HORIZON`; lines "time a0 a1 a2" (Euler angles) |
| `<vessel>.atc` | Vessel events: "time ENG 0:0.50 1:…" (engine levels), `NAVMODE`, `RCSMODE`, `UNDOCK`, `ATTACH`, `DETACH`, `LANDED`, `TAKEOFF`, `LIGHTSOURCE` and custom `RecordEvent` events |
| `system.dat` | World events: `TACC` (time acceleration), `CAMERA`, `FOCUS`, `NOTE`, `JUMPTOTIME`, `ENDSESSION` |
| `Playback\<name>.scn` | The scenario at the start of the recording (`SavePlaybackScn`, `Orbiter.cpp:1580`); recorded vessels carry a `FLIGHTDATA` line in it (`Vessel.cpp:8746`) |

- Sampling rate: in free flight a `.pos` line at least every 2 s (`max_step`), more often when the
  velocity vector turns by more than 0.5° (`cddir < 0.995`), and on a state change (landing,
  takeoff, reference body change). Playback interpolates between lines using position and
  velocity (`FlightRecorder.cpp:479+`), so denser writing is not required.
- Playback starts when the scenario has a `Playback <name>` line (`State.cpp:99`) and the vessels
  have `FLIGHTDATA`: vessels read their files (`FRecorder_Read`, `Vessel.cpp:769`), the core
  opens `system.dat` (`Orbiter.cpp:844-846`). The core drives vessels in playback itself and
  ignores their physics and input (`bFRplayback`); playback ends with the end of the file
  (`FRecorder_CheckEnd`).
- The format has no version and no checksums; unknown `.atc` lines are passed to the vessel
  module through `clbkPlaybackEvent`, others are skipped.

### Can a plugin write it

- **The stock recording cannot be started from a plugin** (no SDK function, no access to
  `Orbiter`), and a server without graphics has no key either.
- **Writing files in this format ourselves is possible**: every frame the host already knows the
  position, velocity and angles of all vessels (`GetRelativePos`/`GetRelativeVel`,
  `GetGlobalOrientation`; the reference body via `GetSurfaceRef` or `GetGravityRef`), the time,
  the time acceleration and the dockings. `CRD CARTESIAN`, `FRM ECLIPTIC` and a sample every
  1–2 s are enough. As `.atc` events, engine levels (optional) and `UNDOCK`/`ATTACH` are enough
  for now; without them vessels fly but without exhaust and mode changes. The scenario at the
  start is `oapiSaveScenario` (`OrbiterAPI.h`) plus adding the `Playback` and `FLIGHTDATA`
  lines by hand.
- Limits of this way: playback drives only vessels that existed at the start of the recording
  (vessels created during the session do not get into the start scenario); flights across
  reference bodies need a correct `REF` change; the format is undocumented and may change in new
  Orbiter releases — the daily upstream check (step 4) catches this.

### Checked on the rig (2026-11-19)

The stock recording on an OLC client with graphics works: a host without graphics (Windows 11 x64)
with the `OLC-test\Two DG 20 m` scenario, a Windows 11 ARM client connected with "Connect", Ctrl+C at
the 60th and 90th second. The client wrote `Flights\Host world\GL-01.*` and `GL-02.*` (`.pos` lines
every ~2 s, positions change) and `Scenarios\Playback\Host world.scn` with `FLIGHTDATA` lines. This
scenario, started on the same client without the plugin, plays back normally ("Replay", both
vessels). So the client also records other vessels whose state the plugin imposes.

Not checked: whether playback accepts files not written by the core (the "host writes itself" option).

### The fork

Question Q12 in `QUESTIONS.md`: how to review a flight — write recorder files ourselves
(recommended), an OLC log of our own with its own viewer, or rely on the stock Ctrl+C recording on
the flight director's client with graphics (other vessels there are driven by the received state;
whether such a recording is usable is not verified).

## 21. Vessel mechanisms and frequencies for another participant (research 4A)

Task 3.21 (2026-11-19), base commit `a7a3396e`. The question: what must be transferred so that another
participant sees the deployed gear, an open hatch, a radiator, etc., and can it be done for any vessel class.

### General animation transfer (no knowledge of the class)

- A plugin reads all animations of a vessel: `VESSEL::GetAnimPtr` returns the `ANIMATION` array and
  the number of animations (`Vessel.cpp:10565`), each with a current state 0…1 (`OrbiterAPI.h:1542`).
  The state is set by `SetAnimation(index, value)` (`Vessel.cpp:8396`); the value is just stored, and the
  appearance and the collision hull update themselves.
- Animation indices are defined by the order of `CreateAnimation` in the vessel module. An identical vessel
  (the same class and add-ons, which are in one package for us) gets the same indices on the host and the
  client. The plugin does not know what an index means — a pair "index → value" is transferred.
- Control surface animations are set by the core itself every step from the levels (`Vessel.cpp:2049`);
  transferring them is pointless, the client overwrites the value.
- A module sets its animations itself only while a mechanism is moving: for the DeltaGlider gear
  `SetAnimation` is called only when `gear_state.Process` returned `true`, i.e. the speed is not zero
  (`GearSubsys.cpp:172-178`, `AnimState2::Process`, `Instrument.cpp:221`). If the mechanism stands still on
  the vessel copy, the value set by the plugin stays.
- **What general transfer does not do:** the internal module state does not change. In the DeltaGlider
  `SetGearParameters` (touchdown points and nose wheel steering, `DeltaGlider.cpp:645-660`) is called only
  from the mechanism's own steps, so on a copy whose gear was lowered by animation the touchdown points
  stay "gear up". For a client where vessel physics is not its own and the state is imposed this is
  acceptable (the vessel on the ground keeps the host's state), but the wheels on screen may hang above or sink
  into the surface — not verified on a stand.
- The numbers of gear and other mechanisms must be told apart from noise: most DeltaGlider animations are
  virtual cockpit needles and levers (`GearSubsys.cpp:125`, `AerodynSubsys.cpp:298`, `HudCtrl.cpp:145`,
  etc.), a vessel has dozens. Transfer only the changed ones (with a threshold) — over TCP as an event,
  not every frame.

### DeltaGlider Lua commands (this class only)

- `Gear`, `Nosecone`, `Hatch`, `OLock`, `ILock`, `Retro`, `Radiator`, `ABrake` are "set state" commands,
  not toggles: `dgGear` takes 1 or 0 and calls `LowerGear` or `RaiseGear` (`DGLua.cpp:118-125`),
  `dgNosecone` — `OpenNcone`/`CloseNcone` (`DGLua.cpp:132-141`). Repeating a command is safe.
- Called on a vessel copy, a command starts the **real mechanism of the module**: the animation runs at
  its own speed, touchdown points and the nose wheel update themselves. There is no way to read the state
  through Lua — it has to be read from the animation (the index is known only from the creation order) or
  the fact of the command is transferred from the host.
- Condition: `LowerGear` does not deploy the gear if the vessel already sits on the ground
  (`GearSubsys.cpp:133-137`). On a copy with an imposed state this is possible.

### NAV and transponder frequencies

- NAV receiver frequencies: `GetNavChannel(n)` and `SetNavChannel(n, channel)` (`VesselAPI.h:3346,
  3309`), the number of receivers is `GetNavCount` (`VesselAPI.h:3334`). A channel is a step 0…639.
- Transponder: `SetTransponderChannel` (`VesselAPI.h:3389`); the current step is read through
  `GetTransponder` and `oapiGetNavChannel` (`VesselAPI.h:3431`, `OrbiterAPI.h:4387`). The transponder step is
  part of `VESSELSTATUS2` (`Vesselstatus.cpp:599, 713`), so it is already there when the vessel state is
  transferred, if we fill that field.
- The NAV frequency is not part of `VESSELSTATUS2` (section 17); it is sent as a separate small message on
  an event (changed).

### What is not verified

Everything above is reading the sources. Not verified on a stand: whether a value set by the plugin
stays on a DeltaGlider copy, how the wheels look with general transfer, and whether animation indices match
on the host and the client. This is checked on the Windows stand in a short time during implementation.

### The fork

Question Q13 in `QUESTIONS.md`: how to transfer mechanisms — general animation transfer (any class,
simple, but the internal vessel state does not change), DeltaGlider Lua commands (a real mechanism, but one
class) or a combination (recommended).

## 22. Vessel collisions reset the time acceleration (task 5.2)

Task 5.2 (2026-11-19), base commit `a7a3396e`. With vessel collisions on (`VesselCollision`,
on by default) the core in `Vessel::ResolveCollisionWith` (`Vessel.cpp:6576`) resets the time
acceleration to x1 every frame when two vessels are closer than the sum of their sizes plus
5 m. So a director request for x10 on a host with two vessels nearby bounced back at once.
Rig check (host .163, FD on olc-win-arm, scenario `Two DG 20 m`): with `VesselCollision = FALSE`
in the `Orbiter.cfg` of host and client the x10 and x100 requests arrive and stay, the FD sim
time error grows with the warp. For sessions that warp near vessels set
`VesselCollision = FALSE` (the test package already does).


## 23. What OLC can do without changing Orbiter and where a PR is needed (research 3.25)

Task 3.25 (2026-11-23), reading the sources of the base commit; nothing was checked on a rig. Five places
where the plugin lacked the SDK; for each — whether the plugin can do it and whether a PR to Orbiter is needed.

| Place | What Orbiter does | Can the plugin do it? | PR |
|---|---|---|---|
| An add-on's held keys for a vessel not in focus | The core calls `clbkConsumeDirectKey` only for the vessel in focus (`Orbiter.cpp:2254`) | **Yes.** The `VESSEL2` callbacks are public (`VesselAPI.h:5505`); the host can call `clbkConsumeDirectKey(kstate)` of the pilot's vessel itself, with the pilot's key state. That is how Shuttle-A uses `Ctrl+Num0`/`Ctrl+Num.` (pod tilt, `ShuttleA.cpp:1806`) and DeltaGlider `Alt+Num+` (scramjet thrust, `ScramSubsys.cpp:236`) | Not needed |
| Cockpit clicks of a vessel not in focus | The core passes a click only to the vessel in focus (`Pane.cpp:574, 587, 601`); plugins have no click callback | **Half.** The host can call the public `clbkVCMouseEvent(id, event, p)` itself: in DeltaGlider the element is found by number without a loaded cockpit (`Instrument.cpp:417-423`). But the client cannot **learn** about the pilot's click: a plugin does not see it. A 2D panel click comes with a `context` pointer from the client's process — meaningless on the host | **A small one is needed:** tell plugin modules about a panel or cockpit click (vessel, area number, event, point) — in those three places of `Pane.cpp`. Needed for 4B (navigator) and the retro doors on a client |
| The warp reset near vessels | `Vessel::ResolveCollisionWith` sets x1 while vessels are closer than the sum of their sizes plus 5 m (`Vessel.cpp:6576`) | A workaround exists: `VesselCollision = FALSE` | Not needed now. The behaviour is meant to protect the collision computation; changing it is a question for the Orbiter team, not a fix. Return to it if the host suffers without collisions |
| Loading a scenario at runtime | No such function in the SDK | The workaround works (section 18): 10 connections in a row without failures | Not needed now; `oapiLoadScenario` would be handy, but it is a session rebuild in the core — a big PR |
| A vessel "controlled from outside", without its own physics | Inside there is a similar recording playback mode (`bFRplayback`), not available from the SDK | Imposing the state every frame (`DefSetStateEx`) gives a drift of millimetres | Not needed now; return to it if we hit performance or collisions on the client |

Conclusion: of the five places a PR is needed in one — notifying plugins about panel and cockpit clicks.
The rest is done by the plugin or already worked around. Calling vessel callbacks directly is legitimate
SDK use (the methods are public), but a vessel module may expect to be in focus (for example, Shuttle-A
redraws an area of panel 0); every such use is checked on a rig.

A person writes the code and the description of a PR to Orbiter: they are not accepted from AI (decision 63).

## 24. A plugin or our own Orbiter build: how deep we would have to go (2026-12-30)

The owner's question: if release 2026 lacks changes OLC needs, is it worth shipping our own Orbiter build
next to the plugin. The code of release 2026 was read (`df8e7281`, now the base commit; it differs from the
former base `751567d5` only in `release.yml`) and compared with release 2024. Nothing was run on a rig. Decision 64 is based
on this research.

### Size of the core

`Src/Orbiter` is about 87 thousand lines of C++, 11.8 thousand of them in `Vessel.cpp` alone.

| Part | Lines, approx. | What OLC needs from it | How risky to change |
|---|---|---|---|
| Vessel, assemblies, docking (`Vessel*`, `SuperVessel`) | 16,000 | Imposing the state | High: `Vessel.cpp` has grown by 2.7 thousand lines since 2024 |
| Physics and celestial bodies (`Rigidbody`, `Psys`, `Planet`) | 8,000 | Change nothing | High: state storage was reworked on 2026-12-27 (`84a4c7d8`) |
| Main loop, session, Launchpad, settings | 10,000 | Loading a scenario at run time | Medium: the life of a session would be rebuilt |
| Input, panels, cockpit, camera | 8,500 | A click notification | Low: three places in `Pane.cpp` |
| MFD and HUD | 12,000 | Nothing | — |
| SDK functions (`OrbiterAPI.cpp` and others) | 4,000 | A place for a new function | Low, if we only add |

The inside is tightly coupled: the focus vessel is the global `g_focusobj`, used by 19 files. A small change
in one place is easy; changing how a vessel behaves as a whole is not.

### What is limited by the core

| Change | Size in the core | How the place changed between 2024 and 2026 | Conclusion |
|---|---|---|---|
| Cockpit and panel clicks (needed for 4B) | About 18 lines in two files | The calls are the same, menu lines next to them were removed | The only candidate; first test the workaround below |
| A vessel "controlled from outside" | More than ten places: motion, touchdown, collisions, assembly, engines | `Vessel::Update` and `SuperVessel::Update` were noticeably rewritten | Do not take it into our own build: the gain is millimetres, the price is the most volatile part of the core |
| Time warp reset near vessels | One check (`Vessel.cpp:6576`) | The code appeared in 2026 | Not needed: `VesselCollision = FALSE` |
| Loading a scenario at run time | Large | — | Not needed: the workaround works (section 18) |

Experiment: a trial click patch written on the 2026 code applies unchanged to `main` since May 2026, but
conflicts in `Pane.cpp` on 2024 and on November 2025. The conflict is simple but has to be resolved by hand.
The patch was not compiled and is not in the repository.

### Clicks: a possible workaround without changing the core

The core calls `clbkVCMouseEvent` and `clbkPanelMouseEvent` through the vessel's virtual method table
(`Vessel.cpp:8161-8195`), and the plugin gets a pointer to that object legitimately, from
`oapiGetVesselInterface` (`OrbiterAPI.cpp:292`). So the client plugin can replace this table on its own vessel
with a copy where the two methods first report the click to OLC and then call the original.

- For: the official Orbiter, one version of the plugin, the core is untouched.
- Against: the technique is outside the SDK. It depends on the compiler's table layout; Lua vessels and
  third-party add-ons must be checked separately; the table must be restored before the vessel is deleted.
- A 2D panel click carries a `context` pointer from the client process, meaningless on the host (section 23).
  This limit stays both with the workaround and with a core change.

Not tested. A rig test is cheaper than our own build, so it goes first.

### If our own build is needed after all

- **Replacing `Orbiter.exe` alone is enough** on top of the official release: the exe itself exports the SDK,
  and the other modules are built from the same commit. There is no need to hand out the whole archive
  (4.2 GB). A conclusion from the code.
- **The plugin stays one.** It looks up the new function with `GetProcAddress`: found — clicks work, not
  found — it works as in the official Orbiter. A direct import would stop the plugin from loading there.
- **A new callback must not be added to `oapi::Module`:** `GraphicsClient` derives from it
  (`GraphicsAPI.h:403`), the method table would shift, and a D3D9Client built earlier would stop working.
  Only a separate exported function.
- **The version check on joining.** `oapiGetOrbiterVersion` is the build date of the exe (`Orbiter.cpp:540`), so
  the host now refuses a mix of the official and our own exe (`REJECT`). A setting or another comparison rule
  is needed.
- **The licences allow it:** the core and XRSound are MIT, D3D9Client is LGPL. The build must be named as
  ours, so nobody takes it for the official one.
- **The price:** every check on the rigs and with people has to be done on two variants.
- **Code written by AI for our own build cannot be offered to Orbiter** (decision 63).

### What is known about releases and accepting changes

- Releases: August 2016, 31 December 2024, 29 December 2026. There were no bug-fix releases after 2024, and no
  date is announced for the next one. If a request is accepted into `main`, a release may be years away.
- Between 2024 and 2026 nothing was removed from `OrbiterAPI.h`, `VesselAPI.h` and `ModuleAPI.h`, and 8 `oapi…`
  functions were added. So moving the plugin to the next release will most likely be cheap.
- After release 2024, 10 PRs that changed the SDK headers were merged, all by three contributors, in one day to
  11 months. The rules ask for small PRs, documentation and backward compatibility.

### Scenarios

| Scenario | Assessment |
|---|---|
| Finish the plugin on release 2026 (tasks 3.34–3.40) | The main path: it is needed whatever happens next |
| Move OLC back to `main` until the next release | Not needed: testers would lose a common version. The sync that watches `main` and a trial build of OLC with it are enough |
| Our own build with changes Orbiter does not have | Only if people need the clicks and the workaround failed |
| Our own build with a change **already accepted** into `main` | The best kind of our own build: a temporary bridge that disappears with the next release |
