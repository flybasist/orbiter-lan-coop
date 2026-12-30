**English** · [Русский](ru/ORBITER-VERSIONS.md)

# Orbiter 2016, 2024, 2026 and the OLC plugin

For those who flew Orbiter 2016 and will now test OLC: what happened to Orbiter itself over these years,
how the 2026 release differs from the familiar 2016 and what OLC is. Installation — [PACKAGE.md](PACKAGE.md),
tests — [TEST-PROCEDURE.md](TEST-PROCEDURE.md).

## 1. Orbiter in short

Orbiter is a free space flight simulator with realistic physics. The author is Martin Schweiger of
University College London; Orbiter has long been used to teach the physics of flight.

| Release | When | What matters |
|---|---|---|
| First version | November 2000 | A free simulator with Newtonian physics |
| 2006, 2010 | 2006, 2010 | Big releases by the author; 2006 brought the scenario editor |
| **2016** | August 2016 | Terrain of the Earth, the Moon and Mars, new planet textures. The last release by the author alone; closed source, 32 bits only |
| Source opened | July 2021 | The author published the sources on GitHub under the free MIT license so that others could develop the project |
| **2024** | 31 December 2024 | The first release built by the community: 64 bits, the D3D9 graphics client and XRSound sound included |
| **2026** | 29 December 2026 | The second community release. Planet textures and SPICE kernels included. **OLC works on it** |

## 2. How 2024 and 2026 differ from 2016

| | Orbiter 2016 | Orbiter 2024 | Orbiter 2026 with OLC (round 2) |
|---|---|---|---|
| Bits | 32 bits | 64 bits (32 also available) | 64 bits (32 also available, but OLC does not work in it) |
| Graphics | Built-in DirectX 7; D3D9Client was installed separately | D3D9Client included | D3D9Client included; switched on by the settings in the plugin archive |
| Earth, Moon, Mars textures | Included | No, taken from 2016 | Included |
| Planet ephemerides | Built in | Built in | SPICE kernels, included |
| Archive size | about 2.4 GB | 0.4 GB without textures | 4.25 GB |
| Stock vessels | DeltaGlider, Shuttle-A, Atlantis, ISS and others | The same | The same |
| Add-ons | A huge choice over many years | Only those rebuilt for the new version | Only those rebuilt for the new version; not needed for the tests |
| Code | Closed | Open (MIT) | Open (MIT), plus the OLC plugin (GPLv3) |

What this means in practice:

- **In look and controls** it is the same Orbiter: Launchpad, scenarios, MFDs, keys, DeltaGlider.
- **Add-ons from 2016 most likely will not work:** 32-bit modules do not load in a 64-bit
  Orbiter. The tests do not need add-ons — only stock vessels (DeltaGlider, Shuttle-A) and the ISS.
- **There is no need to remove Orbiter 2016.** Orbiter 2026 goes into a separate folder (for example `C:\OLC`)
  and does not touch 2016.
- **Why 2026 and not 2024 or the newest code from GitHub:** it is an official release, it does not change from
  day to day, and all participants have the same one. OLC has not been checked in 2024. The round 1 package
  used a development build because the 2026 release did not exist yet.

## 3. What OLC is

OLC (Orbiter LAN Co-op) is a plugin that lets several people fly in one shared Orbiter world from different
computers on one local network. It goes into an ordinary official Orbiter; Orbiter itself is not changed.

- **One computes, the others see.** One computer — the host — computes the physics of all vessels. The others
  get the world state from it and send it their pilot's commands. So everyone has the same world, and docking
  two vessels works just as in a single-player game.
- **Everyone flies their own vessel:** a free vessel is taken with the focus (F3); someone else's vessel is
  view only.
- **Everyone sees the mechanisms:** the gear, the nose cone, the navigation frequencies of the pilot's vessel.
- **The flight director** sets a shared pause and time acceleration, saves the world and records the flight
  for a debrief.
- **Up to eight people** in one world; six have been checked on the test computers.
- **Local network only** — a classroom, cable or Wi-Fi. It does not work over the internet and is not meant to.

There were attempts at an Orbiter multiplayer before: the best known is OMP (2006–2017), but it was never
finished, and in it everyone computed the physics of their own vessel. In OLC there is one physics for everyone.

## 4. The history of OLC

| When | What |
|---|---|
| 5 November 2026 | The start: studying the Orbiter sources and past multiplayer attempts |
| 7–12 November | The design, the protocol, the network core, the first plugin |
| 17 November | The first checks on computers: the host's world on a client, connecting with one button |
| 18 November | Every pilot's own vessel, docking, a server without graphics |
| 19 November | The flight director, vessel mechanisms for everyone, a check of the code and documents, the test package — **version 0.1** |
| 23 November – 28 December | A clean client exit, a server on Linux (Wine), a daily comparison with Orbiter, a run on a pre-release build of 2026 |
| 30 December | OLC moved to the official Orbiter 2026: docking, landing on the Earth and the Moon, six players at once, a new test package — **version 0.2** |

Everything is checked on test computers (virtual machines with Windows over a network). What only people can
check is not checked: docking by hand, smoothness by eye, a real classroom network, different graphics cards.
That is why the tests in the club matter so much.

## 5. What is next

- **Tests by the procedure** — the main next step; the form and the logs go to the developer after the lesson.
- **Fixes from the test results** — in the next version.
- **Later:** two people in one vessel (pilot and navigator) and whatever else the testers ask for.
