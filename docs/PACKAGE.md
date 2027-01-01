**English** · [Русский](ru/PACKAGE.md)

# The test package: installation

For those who install OLC on their computer to check it. Nothing has to be built: the plugin is ready. The package has the OLC
plugin `0.2` for the official Orbiter 2026.

## 1. What you need

| What | Size | Where to get it |
|---|---|---|
| **Orbiter 2026, 64-bit** — `Orbiter-2026-x64.zip` | 4.25 GB | <https://cdn.openorbiter.space/orbiter-releases/Orbiter-2026-x64.zip> — the link from the release page <https://github.com/orbitersim/orbiter/releases/tag/2026>. You may also be given the archive on a flash drive |
| **The OLC plugin** — `olc-plugin-0.2.zip` | about 0.2 MB | In the test package `OLC-test-round2.zip` from the [v0.2 release](https://github.com/flybasist/orbiter-lan-coop/releases/tag/v0.2) page; if you were given the package, it is already there. Inside are the plugin, the `OLC-test` scenarios, starting settings, license texts |
| **DirectX End-User Runtime (June 2010)** | about 100 MB | Microsoft: <https://www.microsoft.com/download/details.aspx?id=8109> |

The computer: Windows 10 or 11, 64-bit, an Intel or AMD processor, a graphics card (an integrated one
will do), 10 GB of free space.

**Do not mix up the Orbiter archives.** `Orbiter-2026-x86.zip` lies next to it — that is the 32-bit
Orbiter, the plugin does not work in it. You need the file with `x64` in its name.

There is no need to download the Earth, Moon and Mars textures, the planet motion data (SPICE) or the Visual C++
libraries: all of them are in the official archive.

## 2. Installation

1. **DirectX.** Start the downloaded `directx_Jun2010_redist.exe`: it asks where to unpack the
   files — choose an empty folder. Start `DXSETUP.exe` in it. Without this step there is no picture.
2. **Folder.** Create an empty folder with no spaces and only Latin letters in the path, for example
   `C:\OLC`. Do not install into `Program Files` or over an old Orbiter: an earlier installation (Orbiter 2016, 2024 or an earlier OLC package) stays intact if the folder is different.
3. **Orbiter.** Unpack `Orbiter-2026-x64.zip` into it: right button → "Extract All" → `C:\OLC`.
   The file `C:\OLC\Orbiter.exe` must lie directly in this folder, not in a nested one.
4. **Plugin.** Unpack `olc-plugin-0.2.zip` **into the same folder**. If Windows asks to replace
   `Orbiter.cfg`, agree.
5. **Start.** Start `C:\OLC\Orbiter.exe`. The Launchpad window opens.
6. **Check.** In the Launchpad open the "Extra" tab: the list must have the item
   "OLC - LAN co-op". The "Video" tab must show "D3D9Client".
7. **Firewall.** When you start a scene for the first time, Windows may ask about network access for
   `Orbiter.exe`: allow it for **private** networks. The port is 47800 (TCP and UDP).

Do not delete the `Textures` folder: it holds the terrain of the
planets, and without it a vessel falls through the runway.

Sound is off by default. You can switch it on with the `XRSound` item on the "Modules" tab; we have not
checked it together with OLC.

Next: [PC-CHECK.md](PC-CHECK.md) — the computer check, no knowledge of Orbiter needed; then
[TEST-PROCEDURE.md](TEST-PROCEDURE.md) — the tests in space.

## 3. If something is wrong

| What you see | What to do |
|---|---|
| A "d3dx9_43.dll" error, or no "D3D9Client" on the "Video" tab | Install DirectX (section 2, step 1) |
| The "Video" tab shows "Console mode (no engine loaded)", a text window instead of a picture | The plugin archive is not unpacked over Orbiter: it has the `Orbiter.cfg` file that switches the picture on. Repeat step 4 (agree to replace the file), or tick `D3D9Client` and `OrbiterLanCoop` on the "Modules" tab |
| No "OLC - LAN co-op" on the "Extra" tab | The same: repeat step 4. If it does not help, check that you downloaded the `x64` archive |
| Windows says "Windows protected your PC" | "More info" → "Run anyway": Orbiter and the plugin have no digital signature |
| "Orbiter version mismatch" on connecting | The computers have different Orbiters. All of them must have the same 2026 archive |

## 4. How to build the archive

You need a built plugin ([QUICKSTART.md](QUICKSTART.md), section 5, or the artifact of the GitHub Actions
build). On macOS, Linux or in Git Bash:

```bash
tools/package/make-package.sh <path>/OrbiterLanCoop.dll <archive folder>
```

The script collects the plugin, `Config\OrbiterLanCoop.cfg`, the scenarios from `tools/scenarios/`, the
license texts and a starting `Orbiter.cfg` (D3D9Client and the plugin on, vessel collisions off). The
number in the archive name comes from `plugin/config.h`. We do not repack Orbiter: the license of the
textures is not confirmed ([TEXTURES.md](TEXTURES.md)), and the official archive works as it is.

The archives are not in the repository. The folder handed to people (the plugin archive, the PDFs,
checksums) is put together separately.

## 5. What has been checked

**The round 2 package (2026-12-30).** On Windows 11 ARM (Parallels) the official archive and the plugin
archive were unpacked into an empty folder. Started with no options: D3D9Client and the plugin switched
on by themselves, "Connect" brought the client into the world of a host without graphics on Windows 11 x64. All items of [PC-CHECK.md](PC-CHECK.md) were
done there too, except C7 on two real computers.
Details — [PLAN.md](PLAN.md), "A run on the Orbiter 2026 release".

**The round 1 package (2026-11-19).** Three archives with our own Orbiter build `a7a3396e` and the
plugin `0.1`. It does not connect to the round 2 package: the Orbiter versions differ.
