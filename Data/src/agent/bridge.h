#ifndef OPENNEOUA_AGENT_BRIDGE_H
#define OPENNEOUA_AGENT_BRIDGE_H
#include <cstdint>
#include <string>
#include <vector>
#include "fork_protocol.h"
#include "net_observation.h"
union SDL_Event;
struct SDL_Window;
namespace Agent {
struct Snapshot {
    const char *screen = "unknown";
    int level = -1, owner = 0;
    bool localUnit = false, localHost = false;
    uint32_t unitId = 0;
    int prototype = 0, unitOwner = 0, energy = 0, hostEnergy = 0;
    double x = 0, y = 0, z = 0;
    NetState net;  // reported under "net" when valid
};
// Disabled unless OPENNEOUA_AGENT_DIR names an existing absolute directory.
struct ForkResult {
    bool ok = false;
    std::string json;  // JSON object merged into the response under "fork"
    std::string error;
};
using ForkHandler = ForkResult (*)(const ForkCommand &command);
// Engine registers its fork session before Init; without a handler fork_*
// requests fail with fork_unavailable and are not advertised in session.json.
void SetForkHandler(ForkHandler handler);
// Reads the frame that was shown last: RGB, rows from the bottom up. The sizes
// go in as the most that is wanted and come back as what was read.
using CaptureHandler = bool (*)(std::vector<uint8_t> *rgb, int *width, int *height);
void Init(SDL_Window *gameWindow, CaptureHandler capture);
bool Enabled();  // an agent directory is active; the engine fills Snapshot::net only then
void BeforeEvents();
void AfterFrame(const Snapshot &snapshot);
void Shutdown();
bool EventFilter(void *, SDL_Event *event);
}
#endif
