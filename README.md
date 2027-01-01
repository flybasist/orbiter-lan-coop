**English** · [Русский](README.ru.md)

# orbiter-lan-coop (OLC)

Shared flights in the [Orbiter](https://github.com/orbitersim/orbiter) space flight simulator
over a local network: several people in one simulation from different computers.

![Two docked DeltaGliders above the Earth, the screen of an OLC participant](docs/images/docking.jpg)

> Status: version 0.2 for the official Orbiter 2026, handed over for tests by people. A pilot connects with a button in
> Launchpad, gets the host's world and flies their own vessel; everyone sees the dockings and vessel
> mechanisms; the flight director sets a shared pause and time acceleration, saves the world and records
> the flight with the stock Orbiter recorder. Checked on test rigs over the network between machines; docking of two pilots and a lesson
> are yet to be checked by people.

## How it works

OLC is a plugin for the standard Orbiter, not a modified version of the simulator.

| Role | What it does |
|---|---|
| Host (a server, with or without graphics) | Computes the physics of all vessels, controls time and pause |
| Client (a pilot's computer) | Shows the host's world, sends the host commands for its own vessel |
| Flight director (a client without a vessel) | Sees everyone, sets a shared pause and time acceleration, saves the world |

There is one physics for everyone, so the participants' worlds do not drift apart, and docking
the vessels of two players works the same way as in a single-player game.

## Requirements

- Windows 10/11 x64 on all computers (on Linux the server without graphics is checked in Wine and a client on a Steam Deck in Proton).
- The official Orbiter 2026 x64 and the same set of add-ons on all computers.
- The computers are on one local network.

## Try it

You do not have to build anything. The repository has the source code and the instructions, the ready plugin is on the
releases page.

1. Download the official [Orbiter 2026 x64](https://cdn.openorbiter.space/orbiter-releases/Orbiter-2026-x64.zip) (4.25 GB).
2. Download the OLC archive from the [releases page](https://github.com/flybasist/orbiter-lan-coop/releases/latest). It has the plugin, scenarios and instructions in PDF in
   English and Russian. Start with the file "Read first".
3. Install by [PACKAGE.md](docs/PACKAGE.md).
4. Check the computer by [PC-CHECK.md](docs/PC-CHECK.md): you do not have to be able to fly.
5. Fly in a pair or a group: the [pilot guide](docs/PILOT-GUIDE.md) and the
   [test procedure](docs/TEST-PROCEDURE.md) with a report form.

Write what worked and what did not in [issues](https://github.com/flybasist/orbiter-lan-coop/issues): any feedback
matters to us.

![A group of Shuttle-A above the Moon](docs/images/moon.jpg)

Building from source — [docs/QUICKSTART.md](docs/QUICKSTART.md), the work plan — [docs/PLAN.md](docs/PLAN.md).

## Important

- Local network only. The protocol is not secured and is not meant for the internet.
- An unofficial project, not affiliated with the Orbiter team.

## Documentation

All details are in [docs/README.md](docs/README.md). The change history is in [CHANGELOG.md](CHANGELOG.md).

## Contact

Author: Ognev Aleksandr (FlyBasist) — [github.com/flybasist](https://github.com/flybasist)

## License

GNU General Public License v3.0 — see [LICENSE](LICENSE). Third-party components
and their terms are listed in [docs/CREDITS.md](docs/CREDITS.md).
