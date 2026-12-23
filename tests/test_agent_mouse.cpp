// Optional test with a real window, which stays hidden. On Linux run under Xvfb.
#include <SDL3/SDL.h>
#include "../Data/src/agent/bridge.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

static void check(bool value, const char *message) {
    if (!value) { std::cerr << message << ": " << SDL_GetError() << '\n'; std::exit(1); }
}
// Stands in for the renderer: a picture whose rows come from the bottom up,
// each pixel holding its column, its row from the top and a fixed value.
static bool capture(std::vector<uint8_t> *rgb, int *width, int *height) {
    rgb->clear();
    for (int y = *height - 1; y >= 0; --y) for (int x = 0; x < *width; ++x) {
        rgb->push_back(static_cast<uint8_t>(x)); rgb->push_back(static_cast<uint8_t>(y)); rgb->push_back(77);
    }
    return true;
}
static std::string read(const std::string &path) {
    std::ifstream file(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(file), {});
}
int main(int argc, char **argv) {
    check(argc == 2, "external fixture directory required");
    check(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS), "SDL init failed");
    SDL_Window *window = SDL_CreateWindow("OpenNeoUA agent mouse regression", 160, 120, SDL_WINDOW_HIDDEN);
    check(window != nullptr, "hidden window failed");
    SDL_Event event; while (SDL_PollEvent(&event)) {}
    SDL_setenv_unsafe("OPENNEOUA_AGENT_DIR", argv[1], 1);
    Agent::Init(window, capture);
    const std::string root = argv[1], meta = read(root + "/session.json");
    const auto marker = meta.find("\"session\":\"");
    check(marker != std::string::npos, "session metadata missing");
    const auto token = meta.substr(marker + 11, 32);
    auto request = [&](int id, const char *body) {
        std::ofstream file(root + "/request.txt", std::ios::binary | std::ios::trunc);
        file << "1 " << token << ' ' << id << " 9999999999999 " << body << '\n';
        file.close(); SDL_Delay(30); Agent::BeforeEvents();
    };
    Agent::Snapshot state; state.screen = "menu";
    // Legacy lists read the position last supplied by motion, not button.x/y.
    // A single click must therefore position the pointer before its press.
    request(1, "click 1 64 48 1");
    int x = -1, y = -1; std::string order;
    while (SDL_PollEvent(&event)) if (Agent::EventFilter(nullptr, &event)) {
        if (event.type == SDL_EVENT_MOUSE_MOTION) {
            x = event.motion.x; y = event.motion.y; order += 'm';
            check(event.motion.xrel == 0 && event.motion.yrel == 0, "click invented relative movement");
        }
        if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            order += 'd';
            check(x == 64 && y == 48, "click used stale legacy list position");
            check(event.button.x == x && event.button.y == y, "press and motion positions differ");
        }
    }
    check(order == "md", "click must send one motion followed by one press");
    Agent::AfterFrame(state); SDL_Delay(3); Agent::BeforeEvents();
    order.clear();
    while (SDL_PollEvent(&event)) if (Agent::EventFilter(nullptr, &event)) {
        if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
            check(event.button.x == 64 && event.button.y == 48, "release position changed");
            order += 'u';
        }
        if (event.type == SDL_EVENT_MOUSE_MOTION || event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) order += '!';
    }
    check(order == "u", "click release missing or repeated motion/press");
    Agent::AfterFrame(state);
    check(read(root + "/response.json").find("\"id\":1,\"ok\":true") != std::string::npos,
          "click did not complete after release");
    request(2, "click 1 160 0 1");
    int emitted = 0;
    while (SDL_PollEvent(&event)) if (Agent::EventFilter(nullptr, &event) &&
        (event.type == SDL_EVENT_MOUSE_MOTION || event.type == SDL_EVENT_MOUSE_BUTTON_DOWN)) ++emitted;
    check(emitted == 0, "out-of-bounds click moved or pressed");
    check(read(root + "/response.json").find("input_dispatch_failed") != std::string::npos,
          "out-of-bounds click lacked failure receipt");
    Agent::AfterFrame(state);
    request(3, "observe"); Agent::AfterFrame(state);
    const std::string response = read(root + "/response.json"), picture = read(root + "/frame.ppm");
    check(response.find("\"id\":3,\"ok\":true") != std::string::npos &&
          response.find("\"screenshot\":\"frame.ppm\"") != std::string::npos, "observation lacks its picture");
    const std::string header = "P6\n160 120\n255\n";
    check(picture.size() == header.size() + 160 * 120 * 3 && picture.compare(0, header.size(), header) == 0,
          "picture has the wrong header or size");
    const auto at = [&](int px, int py, int channel) {
        return static_cast<uint8_t>(picture[header.size() + (static_cast<size_t>(py) * 160 + px) * 3 + channel]);
    };
    check(at(0, 0, 1) == 0 && at(5, 0, 0) == 5 && at(9, 119, 1) == 119 && at(159, 119, 0) == 159 && at(1, 1, 2) == 77,
          "picture rows are not from the top down");
    Agent::Shutdown(); SDL_DestroyWindow(window); SDL_Quit();
    std::cout << "PASS: hidden native window, positioned click, ordered SDL events, release, bounds and the picture\n";
}
