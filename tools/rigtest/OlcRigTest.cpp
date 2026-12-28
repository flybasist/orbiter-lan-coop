// OlcRigTest - a helper plugin for checks on test rigs (docs/STANDS.md), not part of OLC.
//
// Creates and deletes vessels at given sim times, so that a host session can be checked
// without a person: OLC must send these changes to clients (VESSEL_ADDED, VESSEL_REMOVED).
// On a client it can switch the focus, as F3 would (the F3 dialog is drawn by ImGui and cannot be
// clicked by the rig scripts).
// A Lua scenario script would do the same, but in a session without graphics started over SSH
// Orbiter hangs when such a script creates and deletes vessels (checked 2026-11-17, without OLC
// too), while a plugin works.
//
// Actions are read from Config\OlcRigTest.cfg at session start, one per line:
//   <sim time, s> create <name> <class> <existing vessel>
//   <sim time, s> delete <name>
//   <sim time, s> dock <vessel> <its port> <other vessel> <its port>
//   <sim time, s> undock <vessel> <its port>
//   <sim time, s> focus <vessel>
//   <sim time, s> nav <vessel> <NAV receiver> <channel>
//   <sim time, s> xpdr <vessel> <channel>
//   <sim time, s> shownav <vessel>
//   <sim time, s> pause <real seconds>
//   <sim time, s> warp <time acceleration>
//   <sim time, s> pair <vessel> <other vessel>
// "nav" and "xpdr" tune a NAV receiver (from 0) and the transponder, as the pilot does in their MFD;
// "shownav" writes the channels of the vessel to the log (frequencies are shared in NAV_STATE).
// "pause" pauses the session and resumes it after the given real time.
// "pair" watches where the other vessel is relative to the first one: once per real second, on pause
// too, it writes to the log the offset (metres, axes of the first vessel) and how far the offset and
// the relative attitude have gone from their values at the start of watching. A docked pair must stay
// at zero. A new "pair" starts again.
// "dock" brings the other vessel to the first one and docks them (mode 1), so the vessels may start
// far apart; port numbers start from 0.
// A created vessel takes the state of the existing vessel, shifted 200 m along x so that the
// two do not collide. Empty lines and lines starting with ; are skipped.
// Load it only on rigs: Orbiter.exe ... -p OlcRigTest

#define ORBITER_MODULE
#include "Orbitersdk.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

// Offset of a created vessel from the vessel it is copied from, metres.
constexpr double kCreateOffset = 200.0;

// The timer runs on pause too, when Orbiter does not call clbkPreStep.
constexpr UINT kTimerIntervalMs = 100;
constexpr int kTicksPerLine = 10;  // "pair" writes one line per second

void CALLBACK onTimer(HWND, UINT, UINT_PTR, DWORD);

struct Action {
    double simTime = 0.0;
    std::string command;  // one of the commands listed at the top of the file
    std::string name;
    std::string className;  // create only
    std::string nearVessel;  // create: vessel to copy; dock, pair: the other vessel
    int port = 0;            // dock, undock: port of the vessel `name`
    int otherPort = 0;       // dock: port of the other vessel; nav, xpdr: the channel
    double value = 0.0;      // pause: real seconds; warp: time acceleration
    bool done = false;
};

class RigTestModule : public oapi::Module {
public:
    explicit RigTestModule(HINSTANCE hDLL) : oapi::Module(hDLL) {}

    void clbkSimulationStart(RenderMode mode) override {
        (void)mode;
        actions_.clear();
        std::ifstream file("Config\\OlcRigTest.cfg");
        std::string line;
        while (std::getline(file, line)) {
            if (line.empty() || line[0] == ';' || line[0] == '\r') {
                continue;
            }
            std::istringstream words(line);
            Action action;
            words >> action.simTime >> action.command;
            if (action.command == "pause" || action.command == "warp") {
                words >> action.value;
            } else {
                words >> action.name;
            }
            if (action.command == "create") {
                words >> action.className >> action.nearVessel;
            }
            if (action.command == "dock") {
                words >> action.port >> action.nearVessel >> action.otherPort;
            } else if (action.command == "undock") {
                words >> action.port;
            } else if (action.command == "pair") {
                words >> action.nearVessel;
            } else if (action.command == "nav") {
                words >> action.port >> action.otherPort;
            } else if (action.command == "xpdr") {
                words >> action.otherPort;
            }
            const bool known = action.command == "create" || action.command == "delete" ||
                               action.command == "dock" || action.command == "undock" ||
                               action.command == "focus" || action.command == "nav" ||
                               action.command == "xpdr" || action.command == "shownav" ||
                               action.command == "pause" || action.command == "warp" ||
                               action.command == "pair";
            if (words.fail() || !known) {
                oapiWriteLogV("OLC rig test: bad line '%s'", line.c_str());
                continue;
            }
            actions_.push_back(action);
        }
        oapiWriteLogV("OLC rig test: %d action(s) loaded", static_cast<int>(actions_.size()));
        resumeAt_ = 0;
        pairFirst_.clear();
        timer_ = SetTimer(nullptr, 0, kTimerIntervalMs, onTimer);
    }

    void clbkSimulationEnd() override {
        KillTimer(nullptr, timer_);
    }

    // Called by the timer, on pause too.
    void tick() {
        if (resumeAt_ != 0 && GetTickCount64() >= resumeAt_) {
            resumeAt_ = 0;
            oapiSetPause(false);
            oapiWriteLogV("OLC rig test: pause off");
        }
        if (!pairFirst_.empty()) {
            watchPair();
        }
    }

    void clbkPreStep(double simt, double simdt, double mjd) override {
        (void)simdt;
        (void)mjd;
        for (Action& action : actions_) {
            if (action.done || simt < action.simTime) {
                continue;
            }
            action.done = true;
            if (action.command == "create") {
                create(action);
            } else if (action.command == "delete") {
                remove(action);
            } else if (action.command == "dock") {
                dock(action);
            } else if (action.command == "undock") {
                undock(action);
            } else if (action.command == "focus") {
                focus(action);
            } else if (action.command == "pause") {
                resumeAt_ = GetTickCount64() + static_cast<ULONGLONG>(action.value * 1000.0);
                oapiSetPause(true);
                oapiWriteLogV("OLC rig test: pause on for %.0f s", action.value);
            } else if (action.command == "warp") {
                oapiSetTimeAcceleration(action.value);
                oapiWriteLogV("OLC rig test: time acceleration x%g", action.value);
            } else if (action.command == "pair") {
                pairFirst_ = action.name;
                pairSecond_ = action.nearVessel;
                pairStarted_ = false;
            } else {
                radio(action);
            }
        }
    }

private:
    void create(const Action& action) {
        OBJHANDLE nearHandle = oapiGetVesselByName(const_cast<char*>(action.nearVessel.c_str()));
        if (!nearHandle) {
            oapiWriteLogV("OLC rig test: no vessel '%s' to copy", action.nearVessel.c_str());
            return;
        }
        VESSELSTATUS2 status;
        std::memset(&status, 0, sizeof(status));
        status.version = 2;
        oapiGetVesselInterface(nearHandle)->GetStatusEx(&status);
        status.rpos.x += kCreateOffset;
        // Without the class file Orbiter terminates; the rig scenario must use installed classes.
        if (oapiCreateVesselEx(action.name.c_str(), action.className.c_str(), &status)) {
            oapiWriteLogV("OLC rig test: created '%s'", action.name.c_str());
        }
    }

    void dock(const Action& action) {
        OBJHANDLE first = oapiGetVesselByName(const_cast<char*>(action.name.c_str()));
        OBJHANDLE second = oapiGetVesselByName(const_cast<char*>(action.nearVessel.c_str()));
        if (!first || !second) {
            oapiWriteLogV("OLC rig test: dock: no vessel '%s' or '%s'", action.name.c_str(),
                          action.nearVessel.c_str());
            return;
        }
        const int result = oapiGetVesselInterface(first)->Dock(second, action.port, action.otherPort, 1);
        oapiWriteLogV("OLC rig test: dock '%s' and '%s': code %d", action.name.c_str(),
                      action.nearVessel.c_str(), result);
    }

    void undock(const Action& action) {
        OBJHANDLE handle = oapiGetVesselByName(const_cast<char*>(action.name.c_str()));
        const bool done = handle && oapiGetVesselInterface(handle)->Undock(action.port);
        oapiWriteLogV("OLC rig test: undock '%s' port %d: %s", action.name.c_str(), action.port,
                      done ? "done" : "failed");
    }

    void focus(const Action& action) {
        OBJHANDLE handle = oapiGetVesselByName(const_cast<char*>(action.name.c_str()));
        const bool done = handle && oapiSetFocusObject(handle) != nullptr;
        oapiWriteLogV("OLC rig test: focus '%s': %s", action.name.c_str(), done ? "done" : "failed");
    }

    // nav, xpdr and shownav.
    void radio(const Action& action) {
        OBJHANDLE handle = oapiGetVesselByName(const_cast<char*>(action.name.c_str()));
        if (!handle) {
            oapiWriteLogV("OLC rig test: %s: no vessel '%s'", action.command.c_str(),
                          action.name.c_str());
            return;
        }
        VESSEL* vessel = oapiGetVesselInterface(handle);
        if (action.command == "nav") {
            const bool done = vessel->SetNavChannel(action.port, action.otherPort);
            oapiWriteLogV("OLC rig test: nav '%s' receiver %d channel %d: %s", action.name.c_str(),
                          action.port, action.otherPort, done ? "done" : "failed");
        } else if (action.command == "xpdr") {
            const bool done = vessel->SetTransponderChannel(action.otherPort);
            oapiWriteLogV("OLC rig test: xpdr '%s' channel %d: %s", action.name.c_str(),
                          action.otherPort, done ? "done" : "failed");
        } else {
            NAVHANDLE transponder = vessel->GetTransponder();
            std::string text;
            for (DWORD n = 0; n < vessel->GetNavCount(); n++) {
                text += " " + std::to_string(vessel->GetNavChannel(n));
            }
            oapiWriteLogV("OLC rig test: '%s' transponder %d, NAV receivers:%s", action.name.c_str(),
                          transponder ? static_cast<int>(oapiGetNavChannel(transponder)) : -1,
                          text.c_str());
        }
    }

    void remove(const Action& action) {
        OBJHANDLE handle = oapiGetVesselByName(const_cast<char*>(action.name.c_str()));
        if (handle && oapiDeleteVessel(handle)) {
            oapiWriteLogV("OLC rig test: deleted '%s'", action.name.c_str());
        } else {
            oapiWriteLogV("OLC rig test: cannot delete '%s'", action.name.c_str());
        }
    }

    void watchPair() {
        OBJHANDLE first = oapiGetVesselByName(&pairFirst_[0]);
        OBJHANDLE second = oapiGetVesselByName(&pairSecond_[0]);
        if (!first || !second) {
            oapiWriteLogV("OLC rig test: pair: no vessel '%s' or '%s'", pairFirst_.c_str(),
                          pairSecond_.c_str());
            pairFirst_.clear();
            return;
        }
        // Position and axes of the second vessel in the axes of the first one.
        VECTOR3 firstPos, secondPos;
        MATRIX3 firstRot, secondRot;
        oapiGetGlobalPos(first, &firstPos);
        oapiGetGlobalPos(second, &secondPos);
        oapiGetRotationMatrix(first, &firstRot);
        oapiGetRotationMatrix(second, &secondRot);
        const VECTOR3 offset = tmul(firstRot, secondPos - firstPos);
        VECTOR3 axes[3];
        for (int i = 0; i < 3; i++) {
            const VECTOR3 axis = _V(i == 0 ? 1.0 : 0.0, i == 1 ? 1.0 : 0.0, i == 2 ? 1.0 : 0.0);
            axes[i] = tmul(firstRot, mul(secondRot, axis));
        }
        if (!pairStarted_) {
            pairStarted_ = true;
            pairOffset_ = offset;
            std::copy(axes, axes + 3, pairAxes_);
            pairMaxShift_ = 0.0;
            pairMaxTurn_ = 0.0;
            pairTicks_ = 0;
        }
        pairMaxShift_ = (std::max)(pairMaxShift_, length(offset - pairOffset_));
        for (int i = 0; i < 3; i++) {
            // For small turns the shift of a unit vector is the angle in radians.
            pairMaxTurn_ = (std::max)(pairMaxTurn_, length(axes[i] - pairAxes_[i]) * DEG);
        }
        if (pairTicks_++ % kTicksPerLine == 0) {
            oapiWriteLogV("OLC rig test: pair '%s' '%s'%s simt %.2f offset %.4f %.4f %.4f, "
                          "max shift %.4f m, max turn %.4f deg", pairFirst_.c_str(),
                          pairSecond_.c_str(), oapiGetPause() ? " PAUSED" : "", oapiGetSimTime(),
                          offset.x, offset.y, offset.z, pairMaxShift_, pairMaxTurn_);
        }
    }

    std::vector<Action> actions_;
    UINT_PTR timer_ = 0;
    ULONGLONG resumeAt_ = 0;  // GetTickCount64 when "pause" ends, 0 - no pause of ours

    std::string pairFirst_;  // empty - no pair is watched
    std::string pairSecond_;
    bool pairStarted_ = false;
    VECTOR3 pairOffset_ = {};
    VECTOR3 pairAxes_[3] = {};
    double pairMaxShift_ = 0.0;
    double pairMaxTurn_ = 0.0;
    int pairTicks_ = 0;
};

RigTestModule* g_module = nullptr;

void CALLBACK onTimer(HWND, UINT, UINT_PTR, DWORD) {
    if (g_module) {
        g_module->tick();
    }
}

}  // namespace

DLLCLBK void InitModule(HINSTANCE hDLL) {
    g_module = new RigTestModule(hDLL);
    oapiRegisterModule(g_module);
}

// The core does not delete a module registered with oapiRegisterModule, so it is deleted here.
DLLCLBK void ExitModule(HINSTANCE hDLL) {
    (void)hDLL;
    delete g_module;
    g_module = nullptr;
}
