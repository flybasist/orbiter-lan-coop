**English** · [Русский](CHANGELOG.ru.md)

# CHANGELOG

## Unreleased (branch `dev-0.3`)

The protocol is the same, version 7.

- **The client comes back by itself after a lost connection** (task 3.41): it connects again every 5 seconds, says so
  on the screen and asks for its own vessel. Orbiter no longer has to be restarted, also after a host failure.
- **The host gives the vessel to the pilot who came back**, even if it noticed the loss of the old connection later.
- **The host's goodbye is not lost:** on Windows a client could take the end of the session for a lost connection.
- **The host saves the world between time steps** (task 3.42): before, the vessels in the file were one step behind the
  saved time, which shows under time acceleration. This covers the autosave, `Ctrl+Alt+S` and the world for a new participant.
- **Linux is checked with Orbiter 2026:** the server without graphics in Wine and a client with graphics on a Steam Deck in
  Proton (tasks 3.30 and 3.43). The Microsoft libraries are needed, the recipe is in `docs/STANDS.md`.
- **README for a newcomer:** the "Try it" section with a link to the ready plugin, pictures, a separate list for pilots
  and testers in `docs/`.
- **Documents:** other multiplayer projects are described with respect and more precisely (decision 66).

## v0.2 — The official Orbiter 2026, the Moon and the squadron (2026-12-30)

The `v0.2` tag on GitHub. Changes after `v0.1`. The protocol has not changed, but the Orbiter
version has: a 0.2 server refuses a participant with the 0.1 package ("Orbiter version mismatch").

- **Plugin version `0.2`.**
- **The round 2 package** (decision 65): the official Orbiter 2026 and one archive, `olc-plugin-0.2.zip`. It is
  built by `tools/package/make-package.sh`; the old `make-package.ps1` with three archives is removed.
- **Documents for testers** are updated for Orbiter 2026; the computer check is now separate,
  `docs/PC-CHECK.md`, and the procedure has the Moon and the squadron.
- **Scenario** `tools/scenarios/Shuttle-A squadron Moon.scn` — six Shuttle-A on all the pads of Brighton Beach.
  The settings in the package have `MaxPlayers = 8` (the default in the code is still 4).
- **Orbiter base commit** — `df8e7281`, the release tag `2026` (pinned 2026-12-30, decision 62; the
  daily check no longer moves it). Before: `cc986191` (check of 2026-12-28). The new Orbiter command line options
  (check of 2026-11-23) are described in `docs/ORBITER-INTERNALS.md`, section 15; the Map MFD crash
  fix (2026-12-01) does not touch OLC.
- **Checked on the Orbiter 2026 release** (2026-12-30): with the official Orbiter archive docking, landing
  on the Earth and the Moon, pause, warp, input and an installation from scratch work; the results are in `docs/PLAN.md`.
- **Checked on `2026-rc1`** (2026-12-28): docking, landing, pause, warp and input work on the rigs, the
  results are in `docs/PLAN.md`. The official archive already has the Moon textures, so the
  Moon scenario no longer needs a separate folder.
- **Core build on Linux in GitHub Actions:** the `linux` job builds `olc-core` and runs the tests.
- **The OLC server without graphics under Wine** on Linux x86 is checked with docking (task 3.29).
- **Clean client exit** (task 3.33): after `BYE`, `ClientLink::stop` reads and drops the incoming TCP
  data, then closes the socket. Windows sends RST when a socket with unread data is closed, and the host
  lost `BYE` ("client left (connection lost)" instead of "client session ended"). The test
  `testClientStopWithUnreadData` failed on Windows before the fix and passes after it.
- **The plugin version in the host log** (task 3.32): the line about a joining player now reads
  `player 'Ann' joined as client 1 (own scenario, plugin 0.1)` — the log shows who came with a different package.
- **No code duplicates** (task 3.31): building a UDP packet, comparing `DOCK` links, what the host and
  the client share in the plugin (`plugin/common.h`), the settings defaults come from the core
  constants. The behaviour is the same, checked on the rig.
- **Scenario** `tools/scenarios/Two Shuttle-A Moon.scn` — two Shuttle-A on the Moon; not part of the
  round 1 package.
- **Documents:** `docs/ORBITER-VERSIONS.md` (Orbiter 2016, 2024 and the OLC build for the testers),
  agent permissions for autonomous work (`docs/README.md`), a check of the documents against the code.

## v0.1 — The first version for tests by people (2026-11-19)

The `v0.1` tag on GitHub. This version goes to the space club: the round 1 test package and the
procedure. The detailed history of the work is in `docs/PLAN.md` and git; this is what goes into the version.

### What is there

- **The `OrbiterLanCoop` plugin** on the official Orbiter SDK (base commit `a7a3396e`, Windows x64):
  host and client roles, the "OLC - LAN co-op" item in the Launchpad, settings in `Config\OrbiterLanCoop.cfg`.
- **A shared world over LAN.** Only the host computes physics; 60 times a second it sends vessel
  states, the client shows them with a 30 ms delay and smoothing. Shared time and pause. The "Connect"
  button: the client gets the host's world and starts it itself; vessels of unknown classes are removed first.
- **Every pilot has their own vessel.** Take a free vessel with the focus (F3), release with Ctrl+Alt+U;
  someone else's is view only. The pilot's keys and joystick go to the host, single key presses
  (autopilots, gear, cone) too. A lost connection: the controls are released, the vessel waits 60 s.
- **Docking and undocking** are repeated for everyone, including a client that joins later.
- **Mechanisms and frequencies.** All participants see the gear, the cone and other animations, the
  NAV and transponder frequencies of a vessel.
- **The flight director** (the name is the host setting `Director`): shared pause and time acceleration,
  the player summary on the screen, saving the world with Ctrl+Alt+S and autosave, flight recording with
  the stock Ctrl+C key. The server can run without graphics, also on one machine with the FD client.
- **Protocol version 7** — `docs/PROTOCOL.md`; the host does not accept a client with another protocol version.
- **The test package** — `tools/package/make-package.ps1` (three archives), installation — `docs/PACKAGE.md`,
  the procedure — `docs/TEST-PROCEDURE.md`, the guide — `docs/PILOT-GUIDE.md`.
- **Tools:** `olc-netcheck` (network check), `olc-smoothing` (smoothing model), `olc-doccheck` (RU and
  EN document pairs), `OlcRigTest` and the rig scripts in `tools/stands/`.
- **Core tests** without third-party libraries (`ctest`), a build in GitHub Actions.

### Known limitations

- Windows x64 and a local network only; the protocol is not secured and not for the internet.
- The key layout must match between participants; clicks on the cockpit panel are not passed (the
  DeltaGlider retro doors cannot be opened on a client).
- Time acceleration near vessels works only with `VesselCollision = FALSE`.
- The internal module state on a vessel copy does not change (for example, the gear touchdown points on a client).
- The plugin interface is in English.
