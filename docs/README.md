**English** · [Русский](ru/README.md)

# orbiter-lan-coop (OLC) documentation

OLC is a plugin for the Orbiter space flight simulator that lets several people fly in one
simulation from different computers on a local network. Version 0.2 works on the official
Orbiter 2026 and is ready for tests by people: a pilot connects with a button in Launchpad, gets the host's world and flies their own
vessel, everyone sees the dockings and vessel mechanisms, the flight director sets a shared pause and
time acceleration, saves the world and records the flight with the stock Orbiter recorder; the host computes the physics. What is done
and what is next — `PLAN.md` and `CHANGELOG.md`.

## Contents

### For pilots and testers

Read in this order: installation, computer check, pilot guide, tests.

| File | What it covers |
|---|---|
| [PACKAGE.md](PACKAGE.md) | The test package: what to download, installation, common errors, building the archive |
| [PC-CHECK.md](PC-CHECK.md) | Computer check: the picture, the frame rate, the link between two machines; no knowledge of Orbiter needed |
| [PILOT-GUIDE.md](PILOT-GUIDE.md) | Pilot guide: scenarios, controls, docking, the Moon, the flight director |
| [TEST-PROCEDURE.md](TEST-PROCEDURE.md) | The procedure of space tests by people: roles, what to press, what is expected, the report form |
| [ORBITER-VERSIONS.md](ORBITER-VERSIONS.md) | Orbiter 2016, 2024 and the OLC build: what changed, what OLC is and its history — for testers |

### For developers

| File | What it covers |
|---|---|
| [QUICKSTART.md](QUICKSTART.md) | Setting up a developer environment and building Orbiter from source |
| [ARCHITECTURE.md](ARCHITECTURE.md) | How the plugin is built and why it is done this way |
| [PROTOCOL.md](PROTOCOL.md) | Network protocol version 7: channels, messages, fields |
| [PLAN.md](PLAN.md) | Work stages, prototype criteria, test rigs |
| [TEXTURES.md](TEXTURES.md) | Where textures and kernels come from, sizes, licenses and the contents of the test archive |
| [SMOOTHING.md](SMOOTHING.md) | Motion smoothing: state rate, buffer delay and interpolation method based on the model results |
| [RESEARCH.md](RESEARCH.md) | Research: Orbiter, other multiplayer projects, Linux and macOS, licenses, releases |
| [ORBITER-INTERNALS.md](ORBITER-INTERNALS.md) | Map of the Orbiter core: what the plugin relies on, with references to the code |
| [SDK-CHEATSHEET.md](SDK-CHEATSHEET.md) | Cheat sheet: which SDK function to call for a specific task and what the catch is |
| [SECURITY.md](SECURITY.md) | What is protected, what is not, and why LAN only |
| [STANDS.md](STANDS.md) | Test rigs: supported systems, machine roles, agent access, preparation. Your own machines go into `stands.yaml` (not in git, example — `stands.example.yaml`) |
| [CREDITS.md](CREDITS.md) | Third-party components and their terms |
| [DECISIONS.md](DECISIONS.md) | Log of decisions made |
| [QUESTIONS.md](QUESTIONS.md) | Open questions to the project owner |

---

## For AI agents and developers

This page is the entry point. Read it first, then the file you need from the contents.
Do not rescan the whole repository: the map below is enough.

### What is where

| File | Purpose |
|---|---|
| `README.md`, `README.ru.md` | A short description for a human (English and Russian versions). |
| `CHANGELOG.md`, `CHANGELOG.ru.md` | Change history. |
| `docs/`, `docs/ru/` | All other documentation: the English version is in `docs/`, the Russian one (the source) is in `docs/ru/`. It must always match the code. |
| `docs/images/` | Pictures for the README. |
| `local/` | The owner's own files, not in git: reports, original screenshots, test packages. Do not run `git clean -x`: it would erase this folder. |
| `CMakeLists.txt` | Root CMake build. The build folder is always `orbiter-lan-coop.out`. |
| `core/` | The `olc-core` network core: the protocol and everything that does not depend on Orbiter (`ARCHITECTURE.md`, section 6). |
| `tests/` | Core tests on CTest without third-party libraries; checks are in `tests/check.h`. |
| `plugin/` | The `OrbiterLanCoop.dll` plugin for Orbiter (Windows only): host and client roles (connecting with a button, each pilot's own vessel, dockings, mechanisms and frequencies, the flight director), settings from `Config\OrbiterLanCoop.cfg` (example — `plugin/OrbiterLanCoop.cfg`). Build — `QUICKSTART.md`, section 5, running — section 6. |
| `.github/workflows/build.yml` | GitHub Actions build: the Orbiter core from the base commit (cached), then the OLC core with tests and the plugin for Windows x64; a separate Linux job builds and tests the OLC core only. |
| `tools/smoothing/` | The `olc-smoothing` smoothing model: simulates host packets with delay and loss and compares ways of reconstructing motion on the client; `run-grid.sh` runs it over a parameter grid. Does not depend on Orbiter. Conclusions — `SMOOTHING.md`. |
| `tools/netcheck/` | The `olc-netcheck` utility: a network check between two machines on the OLC network core — TCP handshake, UDP `PING`/`PONG`, loss and delay. How to use it — `STANDS.md`, section 10. |
| `tools/doccheck/` | The `olc-doccheck` check: every document has a version in the other language and the structure of the pair matches (headings, tables, code blocks). Runs in CI. |
| `tools/scenarios/` | Scenarios for the docking check by people (`Station approach`, `Two DG 20 m`, `Two DG 3 km`) and on the Moon (`Two Shuttle-A Moon`, `Shuttle-A squadron Moon` — up to six pilots); copy them to `Scenarios\OLC-test` on the host. Described in `PILOT-GUIDE.md`. |
| `tools/rigtest/` | The helper plugin `OlcRigTest.dll` for test rigs, not part of OLC: creates, deletes and docks vessels and moves the focus on a schedule from `Config\OlcRigTest.cfg`. How to use it — `STANDS.md`, section 11. |
| `tools/stands/` | Scripts for a Windows test rig: `setup-windows.ps1` — preparation for building Orbiter and OLC (Git, Visual Studio, DirectX SDK, firewall); `setup-autologon.ps1` — automatic sign-in of the user (the owner types the password); `register-run-task.ps1` and `run-orbiter.ps1` — starting Orbiter on the visible desktop on a command from SSH, with screenshots and presses in windows (Launchpad, the OLC dialog); `console-send.ps1` — console commands for Orbiter without graphics (pause, time acceleration). Test rig layout — `STANDS.md`. |
| `tools/package/` | The `make-package.sh` script builds the plugin archive `olc-plugin-<version>.zip`, which is unpacked over the official Orbiter 2026 ([PACKAGE.md](PACKAGE.md)). |

The Orbiter source code is not part of this repository. A separate clone of
`orbitersim/orbiter` is used for reading (the owner's is `~/Documents/github/orbiter`), see "Conditions" below.

### Conditions that must not be broken

1. **A plugin, not a fork.** OLC works through the official Orbiter SDK (`Orbitersdk/include`)
   and does not need a modified core. If a hook in the core is unavoidable, that is a separate
   decision made as a request or a PR to `orbitersim/orbiter`, not as a local change. A person writes the
   code and the description of such a PR: they are not accepted from AI (decision 63).
2. **The Orbiter clone is read-only.** Nothing is changed in it and nothing is built "for us".
   The only allowed action is updating from GitHub (`git pull --ff-only`) during an upstream
   check. The core map and all conclusions about it live here, in `docs/ORBITER-INTERNALS.md`.
3. **The Orbiter base commit is the release tag `2026`:** `df8e7281` (2026-12-29, decision 62).
   All references to core code in the documentation are for it. The daily upstream check
   (the "Check against Orbiter" section in `docs/ORBITER-INTERNALS.md`) only watches `main`
   and reports; it does not move the base. The base moves only to 2026 fixes (for example
   2026.1), and only by the owner's decision.
4. **Only the host computes physics.** The client makes no decisions about vessel motion: it
   shows the state it receives and sends input. The client has no "physics of its own".
5. **LAN only.** The protocol is not designed for the internet and is not secured (see `SECURITY.md`).

### Where to change what

The paths below are to the Russian version (the source); the English version of the same file is
changed in the same commit (decision 29).

| What needs changing | Where to edit |
|---|---|
| How the plugin is made | `docs/ru/ARCHITECTURE.md` |
| The protocol (together with `core/messages.h`) | `docs/ru/PROTOCOL.md` |
| Decisions | `docs/ru/DECISIONS.md` |
| Stages, criteria, test rigs | `docs/ru/PLAN.md` |
| Facts about the Orbiter core, the base commit | `docs/ru/ORBITER-INTERNALS.md` and condition 3 above |
| Environment setup | `docs/ru/QUICKSTART.md` |
| The network core and its tests | `core/`, `tests/`; design — `docs/ru/ARCHITECTURE.md`, section 6 |
| State rate, buffer delay, smoothing | `docs/ru/SMOOTHING.md` (based on the `tools/smoothing/` model) |

### Rules for working on the project

- **Languages (decision 29).** Documentation is in Russian and English, both versions complete.
  The source is the Russian one (`README.ru.md`, `CHANGELOG.ru.md`, `docs/ru/`), the English one
  (`README.md`, `CHANGELOG.md`, `docs/`) is its full translation. Any document change goes into
  both versions at once, in one commit; the structure of the pairs (headings, tables, code blocks)
  is checked by `tools/doccheck` in CI. Orbiter and SDK terms are not translated.
- Comments in code, scripts and example settings are in English only. Everything the
  plugin writes to the Orbiter log, to windows and to error messages is in English too.
- Code must work and be good: simple, clear and easy for people and AI agents to extend.
  Clarity matters more than elegance; complexity only when it is needed.
- After any change, check `README.md`, `docs/` and the comments against the code. They must
  describe the current state, not the past.
- Do not leave unused functions, files or dependencies.
- On test rigs (Windows, Linux) the AI agent builds, starts and stops Orbiter and
  OLC over SSH and reads logs. Installing programs, system settings, snapshots and docker are done
  by the owner only (decision 20, layout — `STANDS.md`). The agent works only with machines from
  `stands.yaml`; no file — no test rigs (decision 26). The exception is machines with
  `access: full`: the owner has given them to the agent entirely, and there it installs packages and
  reboots itself (decision 27).
- Git: until version 0.1 the agent committed finished tasks straight to `main`. Since version 0.1
  (decision 60) `main` changes only by a merge: the work goes on in a separate branch of the next
  version, the merge into `main` and the tag (`v0.2` and on) are done by the owner. Commit messages are in English (decision 38). The version
  number, tags, releases and branch merges are decided only by the owner (decision 59): the agent
  does not invent numbers.
- The check build folder is always the same — `orbiter-lan-coop.out` — and it is
  listed in `.gitignore`.

### Autonomous work

The owner is busy during the day, so the AI agent works on the project by itself on a batch of tasks
the owner approved. Rules:

1. **Only what is approved.** The agent does items of `PLAN.md` and tasks agreed in
   chat. Code research and the core map are added to the queue and done by the agent itself
   (decision 21); anything else new goes through a question.
2. **A fork in the road is a question, not a guess.** A question with options and a recommendation is
   written to `QUESTIONS.md`, the agent reports it to the owner's main session (decision 42) and switches to another independent
   task. The decision made is recorded in `DECISIONS.md`.
3. **What to do without hardware and people** (decision 53). We do everything that gives a real
   result on our rigs (the virtual machines from `stands.yaml`): core tests, logs, screenshots. No
   work for the sake of work and no workarounds: if a hardware rig or people settle a question in
   minutes, while without them it takes crutches and extra code with no real answer, the task waits
   ("waits for hardware", "waits for people"). Always in place: auditing the code and documentation
   (fewer documents, but true ones) and researching the sources for future tasks.
4. **Models** (decision 48). The owner's main session runs on Opus: architecture, task setting,
   checking results and tasks with the "(main session)" status — it does them itself. A scheduled
   run works on Sonnet: implementation and code analysis from a ready task description. Haiku — code
   search. An Opus subagent — only when a second parallel piece of Opus-level work is needed. Whoever
   called a subagent always checks its result. The main session decides as the team lead which
   model gets which task: a simple task goes to Sonnet, a hard one is marked "(main session)" and
   done by the main session itself (decision 49).
5. **Schedule (UTC+5).**
   - The scheduled run fires every hour at :00 (decision 45). It cheaply checks the lock, the
     limits and the queue and goes back to sleep at once if there is no work; if there is, it works
     in a row while there is work and limit. A run that broke off is picked up by the next one.
     The main session, having finished its own task or got an owner's answer that opens work,
     starts the task at once ("Run now") instead of waiting for the hour: if work is still going at
     :00, the regular run sees the lock and finishes (decision 51).
   - The lock `orbiter-lan-coop.out/.agent-lock` is shared by everyone: a line "time who"
     (`scheduled` or `main`). The main session sets it too when it edits project files. Whoever
     works updates the time before each step; a lock older than 40 minutes counts as abandoned.
   - A task taken gets the "in progress" status at once in a separate commit. A stop in the middle
     of a task gets a "stopped at: …" note in its `PLAN.md` row, also in a commit. This way the
     next run continues the task instead of taking one that is already done.
   - There are no other limits by time of day or day of the week: work is limited only by the
     window and week limits (decision 41).
6. **Limits** (decisions 22, 40, 41 and 45). Before each piece of work the agent checks usage:
   - the 5-hour window: new work only below 90%; a step already started is brought to a whole state,
     but not above 95%: the owner can always write a message;
   - the week is spent by the reset (Saturday, 18:00): at any moment no more than
     (share of the week passed) × 100% + 5% is used. Running out a few hours before the reset is fine,
     a day before is not;
   - the limit is not spent for the sake of spending: if there is no useful work (everything waits for test rigs or
     the owner's answer), the agent stops;
   - if the threshold is crossed in the middle of work, the agent brings the step to a whole state and
     writes down where it stopped; the check repeats by itself an hour later.
7. **Check against Orbiter.** If the check log (`ORBITER-INTERNALS.md`, section 13) has no
   entry for today, the first thing is an upstream check following the procedure described there.
8. **No needless stops** (decision 37). The agent works through the queue in a row and does not wait
   for the owner after every batch. It waits in two cases only: it hit a limit, or an owner's decision is
   needed (a costly workaround, a risk of breaking something, a choice of path). Work for the sake of work
   is not done.
9. **Report.** Every batch ends with a report: what was done, what was checked, what was not,
   how much limit was used. A scheduled run that did work sends its report to the owner's main
   session, and that session decides when to notify the owner (decision 42); empty checks are not
   reported.
10. **Git.** The agent commits a finished task to the branch of the next version and pushes it to
   GitHub (see "Rules for working on the project"); it does not commit to `main`; unfinished work
   does not go into a commit.
11. **Agent permissions** (2026-11-23). The agent's sessions run in `auto` mode: a command without an explicit
   permission is judged by Claude Code's automatic permission check, and it may refuse a scheduled run even
   what the owner has allowed in words. So the owner writes the permissions for autonomous work into their own
   `~/.claude/settings.json` (not into the repository): ssh and scp to the rigs given to the agent entirely,
   `git add`, `git commit`, `git push origin dev-*` are allowed; a push to `main`, a push with `--force` and
   docker are hard-denied; the owner's machine (`access: limited`) goes through the check. The agent does not
   change its own permissions: it prepares the text, the owner pastes it. Commands are written in the form the
   rule is written for (`ssh <machine> '<command>'`, with no options before the machine name). A refusal of the
   check is no reason to work around it: a "stopped" note, a report to the main session, another task.
