#include "bridge.h"
#include "protocol.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <locale>
#include <map>
#include <random>
#include <sstream>
#include <vector>
#ifndef OPENNEOUA_AGENT_FORK
#define OPENNEOUA_AGENT_FORK "openneoua"
#endif
#ifndef OPENNEOUA_AGENT_REVISION
#define OPENNEOUA_AGENT_REVISION "unknown"
#endif
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <limits.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace Agent {
namespace {
bool enabled = false, pending = false, held = false;
bool responseDirty = false;
std::string directory, session, lastRequest, cachedResponse;
std::string completionError;
uint64_t frame = 0, acknowledgeFrame = 0, nextPoll = 0, temporarySerial = 0;
uint64_t appliedFrame = 0;
uint32_t envelopeType = 0; // SDL_RegisterEvents returns 0 when no type is left
SDL_Window *window = nullptr;
CaptureHandler captureHandler = nullptr;
int envelopeSerial = 0;
char envelopeTag;
struct Envelope { SDL_Event event; bool agent; uint32_t request; };
std::map<int, Envelope> envelopes;
Command current, heldCommand;
Sequence sequence;
Hold hold;
TextPacer textPacer;
Snapshot latest;
ForkHandler forkHandler = nullptr;
std::string forkJson;
#ifdef _WIN32
const char *platformName = "windows";
#elif defined(__linux__)
const char *platformName = "linux";
#else
const char *platformName = "other";
#endif
#if defined(__x86_64__) || defined(_M_X64)
const char *architecture = "x86_64";
#elif defined(__aarch64__) || defined(_M_ARM64)
const char *architecture = "aarch64";
#else
const char *architecture = "other";
#endif
#ifdef _WIN32
HANDLE directoryLock = INVALID_HANDLE_VALUE;
#else
int directoryLock = -1;
#endif
uint64_t Now() {
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}
uint64_t UtcNow() {
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count());
}
std::string Path(const std::string &name) { return directory + "/" + name; }
bool Exists(const std::string &path) {
#ifdef _WIN32
    return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES;
#else
    struct stat st;
    return lstat(path.c_str(), &st) == 0;
#endif
}
bool ResolveDirectory(const char *input) {
#ifdef _WIN32
    if (!input || !(std::strlen(input) > 2 && input[1] == ':' && (input[2] == '/' || input[2] == '\\'))) return false;
    char buffer[32768];
    const DWORD n = GetFullPathNameA(input, sizeof(buffer), buffer, nullptr);
    if (!n || n >= sizeof(buffer)) return false;
    const DWORD attrs = GetFileAttributesA(buffer);
    if (attrs == INVALID_FILE_ATTRIBUTES || !(attrs & FILE_ATTRIBUTE_DIRECTORY) || (attrs & FILE_ATTRIBUTE_REPARSE_POINT)) return false;
    directory = buffer;
    std::replace(directory.begin(), directory.end(), '\\', '/');
#else
    if (!input || input[0] != '/') return false;
    char buffer[PATH_MAX];
    if (!realpath(input, buffer)) return false;
    struct stat st;
    if (lstat(input, &st) || !S_ISDIR(st.st_mode) || S_ISLNK(st.st_mode)) return false;
    directory = buffer;
#endif
    while (directory.size() > 1 && directory.back() == '/') directory.pop_back();
    // Refuse source checkout ancestry. Runtime/capture trees stay external.
    for (std::string parent = directory; !parent.empty();) {
        if (Exists(parent + "/.git")) return false;
#ifdef _WIN32
        if (GetFileAttributesA(parent.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT) return false;
#endif
        const auto slash = parent.find_last_of('/');
        if (slash == std::string::npos || slash == 0) break;
        parent.resize(slash);
    }
    return true;
}
bool LockDirectory() {
#ifdef _WIN32
    directoryLock = CreateFileA(Path("engine.lock").c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr,
        OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (directoryLock == INVALID_HANDLE_VALUE) return false;
    BY_HANDLE_FILE_INFORMATION info;
    return GetFileInformationByHandle(directoryLock, &info) && !(info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT);
#else
    directoryLock = open(Path("engine.lock").c_str(), O_CREAT | O_RDWR | O_NOFOLLOW, 0600);
    struct stat st;
    return directoryLock >= 0 && !fstat(directoryLock, &st) && S_ISREG(st.st_mode) &&
           flock(directoryLock, LOCK_EX | LOCK_NB) == 0;
#endif
}
bool WriteAtomic(const char *name, const std::string &data) {
    const std::string temporary = Path(std::string(name) + "." + session + "." + std::to_string(++temporarySerial) + ".tmp");
    const std::string destination = Path(name);
    bool good = false;
#ifdef _WIN32
    HANDLE file = CreateFileA(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    good = WriteFile(file, data.data(), static_cast<DWORD>(data.size()), &written, nullptr) && written == data.size();
    if (good) good = FlushFileBuffers(file) != 0;
    CloseHandle(file);
    if (good) good = MoveFileExA(temporary.c_str(), destination.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
    if (!good) DeleteFileA(temporary.c_str());
#else
    int file = open(temporary.c_str(), O_CREAT | O_EXCL | O_WRONLY | O_NOFOLLOW, 0600);
    if (file < 0) return false;
    size_t offset = 0;
    while (offset < data.size()) {
        const ssize_t n = write(file, data.data() + offset, data.size() - offset);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        offset += static_cast<size_t>(n);
    }
    good = offset == data.size();
    if (close(file)) good = false;
    if (good) good = rename(temporary.c_str(), destination.c_str()) == 0;
    if (!good) unlink(temporary.c_str());
#endif
    return good;
}
bool ReadRequest(std::string &result) {
    char buffer[4097];
    size_t size = 0;
#ifdef _WIN32
    HANDLE file = CreateFileA(Path("request.txt").c_str(), GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    BY_HANDLE_FILE_INFORMATION info;
    DWORD read = 0;
    const bool good = GetFileType(file) == FILE_TYPE_DISK && GetFileInformationByHandle(file, &info) &&
        !(info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) &&
        ReadFile(file, buffer, sizeof(buffer), &read, nullptr);
    CloseHandle(file);
    if (!good) return false;
    size = read;
#else
    int file = open(Path("request.txt").c_str(), O_RDONLY | O_NONBLOCK | O_NOFOLLOW);
    if (file < 0) return false;
    struct stat st;
    if (fstat(file, &st) || !S_ISREG(st.st_mode)) { close(file); return false; }
    while (size < sizeof(buffer)) {
        const ssize_t n = read(file, buffer + size, sizeof(buffer) - size);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
        size += static_cast<size_t>(n);
    }
    close(file);
#endif
    if (!size || size > 4096) return false;
    result.assign(buffer, size);
    return true;
}
SDL_WindowID WindowId() { return window ? SDL_GetWindowID(window) : 0; }
bool Queue(const SDL_Event &event, bool agent = true) {
    if (envelopes.size() >= 16 || !envelopeType) return false;
    if (envelopeSerial == 2147483647) envelopeSerial = 0;
    const int serial = ++envelopeSerial;
    envelopes.emplace(serial, Envelope{event, agent, current.id});
    SDL_Event wrapper = {};
    wrapper.type = envelopeType;
    wrapper.user.code = serial;
    wrapper.user.data1 = &envelopeTag;
    if (SDL_PushEvent(&wrapper)) return true;
    envelopes.erase(serial);
    return false;
}
void DiscardQueuedAgentEvents() {
    for (auto i = envelopes.begin(); i != envelopes.end();) {
        if (i->second.agent) i = envelopes.erase(i); else ++i;
    }
}
SDL_Event KeyEvent(const Command &command, bool down) {
    SDL_Event event = {};
    event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    event.key.windowID = WindowId();
    event.key.down = down;
    event.key.scancode = static_cast<SDL_Scancode>(command.a);
    event.key.key = SDL_GetKeyFromScancode(event.key.scancode, SDL_KMOD_NONE, false);
    return event;
}
SDL_Event ButtonEvent(const Command &command, bool down) {
    SDL_Event event = {};
    event.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.windowID = WindowId();
    event.button.down = down;
    event.button.button = static_cast<uint8_t>(command.a);
    event.button.clicks = 1;
    event.button.x = static_cast<float>(command.b); event.button.y = static_cast<float>(command.c);
    return event;
}
void ReleaseHeld() {
    if (held) {
        const bool released = Queue(heldCommand.op == Op::Key ? KeyEvent(heldCommand, false) : ButtonEvent(heldCommand, false));
        if (!released) return; // Retry after normal dispatch drains the event queue.
    }
    held = false;
    hold.Stop();
}
bool SendTextCharacter() {
    char character = 0;
    if (!textPacer.Next(frame, character)) return true;
    // The event only points to its text, which has to outlive the queue.
    static char texts[128][2];
    char *text = texts[static_cast<unsigned char>(character) & 127];
    text[0] = character;
    SDL_Event event = {};
    event.type = SDL_EVENT_TEXT_INPUT; event.text.windowID = WindowId();
    event.text.text = text;
    acknowledgeFrame = frame + 1;
    return Queue(event);
}
bool Coordinates(Command &command) {
    if (!window) return false;
    int w = 0, h = 0, dw = 0, dh = 0;
    SDL_GetWindowSize(window, &w, &h);
    SDL_GetWindowSizeInPixels(window, &dw, &dh);
    const int x = command.op == Op::Move ? command.a : command.b;
    const int y = command.op == Op::Move ? command.b : command.c;
    if (dw <= 0 || dh <= 0 || x >= dw || y >= dh) return false;
    if (command.op == Op::Move) {
        command.a = x * w / dw; command.b = y * h / dh;
        command.c = command.c * w / dw; command.d = command.d * h / dh;
    } else { command.b = x * w / dw; command.c = y * h / dh; }
    return true;
}
bool Dispatch(Command command) {
    if ((command.op == Op::Move || command.op == Op::Click) && !Coordinates(command)) return false;
    if (command.op == Op::Click) {
        // Legacy menus track their pointer in OnMouseMove, not OnMouseDown.
        // Position it before the press without inventing relative camera input.
        SDL_Event motion = {};
        motion.type = SDL_EVENT_MOUSE_MOTION; motion.motion.windowID = WindowId();
        motion.motion.x = static_cast<float>(command.b); motion.motion.y = static_cast<float>(command.c);
        if (!Queue(motion)) return false;
    }
    if (command.op == Op::Key || command.op == Op::Click) {
        heldCommand = command;
        held = Queue(command.op == Op::Key ? KeyEvent(command, true) : ButtonEvent(command, true));
        if (held) hold.Start(Now(), frame, command.ms);
        return held;
    }
    if (command.op == Op::Move) {
        SDL_Event event = {};
        event.type = SDL_EVENT_MOUSE_MOTION; event.motion.windowID = WindowId();
        event.motion.x = static_cast<float>(command.a); event.motion.y = static_cast<float>(command.b);
        event.motion.xrel = static_cast<float>(command.c); event.motion.yrel = static_cast<float>(command.d);
        return Queue(event);
    }
    if (command.op == Op::Text) {
        textPacer.Start(command.text);
        return SendTextCharacter();
    }
    return true;
}
// The frame on the screen as a binary PPM. AfterFrame runs once it has been shown.
bool Screenshot(std::string &data, int &width, int &height) {
    if (!window || !captureHandler) return false;
    SDL_GetWindowSizeInPixels(window, &width, &height);
    if (width <= 0 || height <= 0 || width > 4096 || height > 4096) return false;
    std::vector<uint8_t> pixels; // rows from the bottom up
    if (!captureHandler(&pixels, &width, &height)) return false;
    const size_t row = static_cast<size_t>(width) * 3;
    if (width <= 0 || height <= 0 || pixels.size() < row * height) return false;
    data = "P6\n" + std::to_string(width) + " " + std::to_string(height) + "\n255\n";
    for (int y = height - 1; y >= 0; --y)
        data.append(reinterpret_cast<const char *>(pixels.data() + row * y), row);
    return true;
}
double Finite(double value) { return std::isfinite(value) ? value : 0.0; }
void Respond(const char *error = nullptr, bool screenshot = false) {
    int width = 0, height = 0;
    if (window) SDL_GetWindowSizeInPixels(window, &width, &height);
    if (screenshot) {
        bool captured = false;
        try {
            std::string picture;
            captured = Screenshot(picture, width, height) && WriteAtomic("frame.ppm", picture);
        } catch (...) {}
        if (!captured) error = "screenshot_failed";
    }
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << "{\"protocol\":1,\"session\":\"" << session << "\",\"id\":" << current.id
        << ",\"ok\":" << (error ? "false" : "true") << ",\"frame\":" << frame
        << ",\"applied_frame\":" << appliedFrame << ",\"completed_frame\":" << frame
        << ",\"time_ms\":" << Now() << ",\"screen\":\"" << latest.screen << "\",\"level_id\":" << latest.level
        << ",\"owner\":" << latest.owner << ",\"width\":" << width << ",\"height\":" << height;
    if (error) out << ",\"error\":\"" << error << '"';
    if (screenshot && !error) out << ",\"screenshot\":\"frame.ppm\"";
    if (!forkJson.empty()) { out << ",\"fork\":" << forkJson; forkJson.clear(); }
    if (latest.localUnit) out << ",\"local_unit\":{\"id\":" << latest.unitId << ",\"prototype\":" << latest.prototype
        << ",\"owner\":" << latest.unitOwner << ",\"energy\":" << latest.energy
        << ",\"position\":[" << Finite(latest.x) << ',' << Finite(latest.y) << ',' << Finite(latest.z) << "]}";
    if (latest.localHost) out << ",\"host_energy\":" << latest.hostEnergy;
    if (latest.net.valid) out << ",\"net\":" << NetStateJson(latest.net);
    out << "}\n";
    cachedResponse = out.str();
    responseDirty = !WriteAtomic("response.json", cachedResponse);
    pending = false;
    sequence.Complete();
}
} // namespace

void SetForkHandler(ForkHandler handler) { forkHandler = handler; }
bool Enabled() { return enabled; }
void Init(SDL_Window *gameWindow, CaptureHandler capture) {
    window = gameWindow;
    captureHandler = capture;
    const char *input = SDL_getenv("OPENNEOUA_AGENT_DIR");
    if (!input || !*input) return;
    if (!ResolveDirectory(input) || !LockDirectory()) {
        std::fprintf(stderr, "Agent bridge disabled: invalid, in-checkout or occupied directory.\n");
        Shutdown(); return;
    }
    try {
        std::random_device random;
        std::ostringstream id;
        id << std::hex << std::setfill('0');
        for (int i = 0; i < 4; ++i) id << std::setw(8) << static_cast<uint32_t>(random());
        session = id.str();
    } catch (...) { Shutdown(); return; }
    if (!envelopeType) envelopeType = SDL_RegisterEvents(1);
    if (!envelopeType) { Shutdown(); return; }
    sequence = Sequence(); pending = held = responseDirty = false; frame = 0;
    lastRequest.clear(); cachedResponse.clear(); nextPoll = 0; completionError.clear(); envelopes.clear();
    // protocol_minor 1 adds the "status" operation; observation_schema 2 adds "net".
    enabled = WriteAtomic("session.json", "{\"protocol\":1,\"session\":\"" + session +
        "\",\"protocol_major\":1,\"protocol_minor\":1,\"observation_schema\":2,\"fork\":\"" OPENNEOUA_AGENT_FORK
        "\",\"revision\":\"" OPENNEOUA_AGENT_REVISION "\",\"platform\":\"" + platformName +
        "\",\"architecture\":\"" + architecture + "\",\"capture_available\":" +
        (window && captureHandler ? "true" : "false") +
        ",\"max_hold_ms\":2000,\"max_request_bytes\":4096,\"coordinates\":\"screenshot_pixels\","
        + std::string("\"operations\":[\"observe\",\"status\",\"key\",\"move\",\"click\",\"text\",\"release\"") +
        (forkHandler ? ",\"fork_create\",\"fork_step\",\"fork_observe\",\"fork_commit\",\"fork_discard\",\"fork_clone\"" : "") + "]}\n");
    if (!enabled) Shutdown();
}
void BeforeEvents() {
    if (!enabled) return;
    const uint64_t now = Now();
    if (held && (current.op == Op::Release || !completionError.empty() || hold.Due(now, frame))) {
        ReleaseHeld(); acknowledgeFrame = frame + 1;
    }
    if (pending && completionError.empty() && current.op == Op::Text && !SendTextCharacter()) Respond("input_dispatch_failed");
    if (now < nextPoll) return;
    nextPoll = now + 25;
    if (responseDirty) {
        responseDirty = !WriteAtomic("response.json", cachedResponse);
        if (responseDirty) return;
    }
    std::string line;
    if (!ReadRequest(line)) {
        if (pending) {
            completionError = "agent_io_failure";
            DiscardQueuedAgentEvents(); ReleaseHeld(); acknowledgeFrame = frame + 1;
        }
        return;
    }
    if (line == lastRequest) return;
    const ForkParsed forkParsed = ParseFork(line, session);
    if (forkParsed.addressed && forkParsed.valid)
    {
        const Decision decision = sequence.Begin(forkParsed.command.id, false);
        if (decision == Decision::Defer) return;
        lastRequest = line;
        if (decision == Decision::Ignore) return;
        if (decision == Decision::Repeat)
        {
            if (!cachedResponse.empty()) responseDirty = !WriteAtomic("response.json", cachedResponse);
            return;
        }
        current = Command();
        current.id = forkParsed.command.id;
        completionError.clear(); appliedFrame = 0;
        pending = true;
        acknowledgeFrame = frame + 1;
        if (forkParsed.command.expires <= UtcNow()) { Respond("expired"); return; }
        if (!forkHandler) { Respond("fork_unavailable"); return; }
        const ForkResult forkResult = forkHandler(forkParsed.command);
        if (!forkResult.ok) { Respond(forkResult.error.empty() ? "fork_failed" : forkResult.error.c_str()); return; }
        forkJson = forkResult.json;
        Respond();
        return;
    }
    const Parsed parsed = Parse(line, session);
    if (!parsed.addressed || !parsed.command.id) { lastRequest = line; return; }
    const bool expired = parsed.valid && parsed.command.expires <= UtcNow();
    const Decision decision = sequence.Begin(parsed.command.id, parsed.valid && !expired && parsed.command.op == Op::Release);
    if (decision == Decision::Defer) return;
    lastRequest = line;
    if (decision == Decision::Ignore) return;
    if (decision == Decision::Repeat) {
        if (!cachedResponse.empty()) responseDirty = !WriteAtomic("response.json", cachedResponse);
        return;
    }
    if (parsed.valid && parsed.command.op == Op::Release) ReleaseHeld();
    current = parsed.command;
    completionError.clear(); appliedFrame = 0;
    if (current.op == Op::Observe || current.op == Op::Status || current.op == Op::Release) appliedFrame = frame + 1;
    pending = true;
    acknowledgeFrame = frame + 1;
    if (!parsed.valid) { Respond(parsed.error.c_str()); return; }
    if (expired) { Respond("expired"); return; }
    if (!Dispatch(current)) { ReleaseHeld(); Respond("input_dispatch_failed"); }
}
void AfterFrame(const Snapshot &snapshot) {
    if (!enabled) return;
    ++frame;
    latest = snapshot;
    if (pending && !held && envelopes.empty() && frame >= acknowledgeFrame &&
        (!completionError.empty() || current.op != Op::Text || textPacer.Done()))
        Respond(completionError.empty() ? nullptr : completionError.c_str(), current.op == Op::Observe && completionError.empty());
}
void Shutdown() {
    DiscardQueuedAgentEvents();
    ReleaseHeld();
    enabled = false; pending = false;
#ifdef _WIN32
    if (directoryLock != INVALID_HANDLE_VALUE) { CloseHandle(directoryLock); directoryLock = INVALID_HANDLE_VALUE; }
#else
    if (directoryLock >= 0) { close(directoryLock); directoryLock = -1; }
#endif
}
bool EventFilter(void *, SDL_Event *event) {
    if (envelopeType && event->type == envelopeType) {
        if (event->user.data1 != &envelopeTag) return false;
        const auto found = envelopes.find(event->user.code);
        if (found == envelopes.end()) return false; // Canceled/flushed envelope has no dangling payload.
        const Envelope value = found->second;
        envelopes.erase(found);
        *event = value.event;
        if (value.agent && value.request == current.id && !appliedFrame) appliedFrame = frame + 1;
        return true;
    }
    const bool focusLost = event->type == SDL_EVENT_WINDOW_FOCUS_LOST || event->type == SDL_EVENT_WINDOW_CLOSE_REQUESTED;
    const bool physical = event->type == SDL_EVENT_KEY_DOWN || event->type == SDL_EVENT_KEY_UP || event->type == SDL_EVENT_TEXT_INPUT ||
        event->type == SDL_EVENT_MOUSE_BUTTON_DOWN || event->type == SDL_EVENT_MOUSE_BUTTON_UP || event->type == SDL_EVENT_MOUSE_WHEEL ||
        (event->type == SDL_EVENT_MOUSE_MOTION && (event->motion.xrel != 0 || event->motion.yrel != 0)) ||
        event->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || event->type == SDL_EVENT_GAMEPAD_BUTTON_UP ||
        event->type == SDL_EVENT_GAMEPAD_AXIS_MOTION || event->type == SDL_EVENT_JOYSTICK_BUTTON_DOWN || event->type == SDL_EVENT_JOYSTICK_BUTTON_UP;
    if (!enabled || !pending || (!focusLost && !physical) || current.op == Op::Observe ||
        current.op == Op::Status) return true;
    completionError = focusLost ? "focus_lost" : "human_override";
    DiscardQueuedAgentEvents();
    acknowledgeFrame = frame + 1;
    if (held && Queue(*event, false)) {
        // The release goes through remaining normal handlers now; human input follows it.
        *event = heldCommand.op == Op::Key ? KeyEvent(heldCommand, false) : ButtonEvent(heldCommand, false);
        held = false; hold.Stop();
    } else ReleaseHeld();
    return true;
}
} // namespace Agent
