#ifndef OPENNEOUA_WORLD_CTF_RULES_H
#define OPENNEOUA_WORLD_CTF_RULES_H

// Original, PSX-inspired CTF rules. These are not recovered historical rules.
// This module deliberately depends on neither the engine nor its wire structs.
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Ctf
{

struct Position
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct Config
{
    bool enabled = false;
    std::array<uint8_t, 2> owners{{1, 6}};
    std::array<Position, 2> bases{};
    std::array<bool, 2> baseSet{{false, false}};
    float radius = 300.0f;
    uint32_t returnMs = 30000;
    uint32_t scoreLimit = 3;

    // Requires enabled, two distinct nonneutral UA owners (1..7), explicit
    // finite bases, positive finite radius, separated XYZ contact spheres,
    // positive score limit, and returnMs in [1, INT32_MAX].
    bool Valid() const;
    // Stable FNV-1a compatibility fingerprint, not an authentication mechanism.
    // Invalid configurations return zero; float negative zero is canonicalized.
    uint32_t Fingerprint() const;
};

struct Vehicle
{
    uint32_t id = 0;
    uint8_t owner = 0;
    Position position{};
    bool eligible = false;
};

enum class FlagState : uint8_t { Home = 0, Carried = 1, Dropped = 2 };

struct Flag
{
    FlagState state = FlagState::Home;
    uint32_t carrier = 0;
    Position position{};
    uint32_t remainingMs = 0;
};

enum class Phase : uint8_t { Running = 0, Won = 1, Aborted = 2 };

struct Snapshot
{
    uint32_t serial = 0;
    std::array<uint32_t, 2> scores{{0, 0}};
    std::array<Flag, 2> flags{};
    Phase phase = Phase::Running;
    int8_t winner = -1; // Team index, not owner ID.
};

class Match
{
public:
    static constexpr size_t WireSize = 76;

    // Invalid Start leaves the existing match unchanged. A successful Start
    // begins a fresh match with serial 1. Reset clears configuration and state.
    bool Start(const Config &config);
    void Reset();
    bool Active() const { return _active; }
    const Config &Rules() const { return _rules; }
    const Snapshot &State() const { return _state; }

    // Returns true only if a state change committed. Contacts use inclusive XYZ
    // radius. Input order has no effect; lowest unsigned vehicle ID wins a tie.
    // Identical duplicate IDs are deduplicated. Conflicting IDs, zero IDs,
    // invalid owners, or nonfinite positions reject the entire frame unchanged.
    // Carrier invalidation -> old drop timeout -> friendly return -> capture ->
    // enemy pickup. A flag transitioned earlier cannot transition again in this
    // frame. Captures require own flag already home at the frame's start;
    // newly acquired flags cannot score until a later frame. Elapsed time is
    // capped at INT32_MAX, and a new drop starts with the full return timer.
    bool Step(uint32_t elapsedMs, const std::vector<Vehicle> &vehicles);
    void Abort();

    // Validates the whole state before committing. Serials use RFC-1982-style
    // unsigned half-range ordering: wrap is allowed, duplicates/rollback and
    // exactly half-range jumps are rejected. Scores cannot decrease. Terminal
    // matches cannot be reopened or mutated; call Start for a new match.
    // The adapter must isolate match/session epochs and avoid reusing vehicle
    // IDs within an epoch. Neither a session nonce nor entity generation is
    // present in this candidate API/wire format.
    bool ApplySnapshot(const Snapshot &snapshot);

private:
    bool _active = false;
    Config _rules{};
    Snapshot _state{};
};

// Wire v1: magic "CTF1", uint16 version, uint16 reserved, uint32 config
// fingerprint, uint32 serial, 2 uint32 scores, uint8 phase, uint8 winner (255
// means none), uint16 reserved, then 2 flags: uint8 state, 3 reserved bytes,
// uint32 carrier, 3 IEEE-754 binary32 positions, uint32 remainingMs.
// All multibyte fields are little endian. Exact size/version/reserved bytes,
// config fingerprint and complete state invariants are checked. Failure leaves
// the caller's output untouched; outputs must not be null.
bool EncodeSnapshot(const Config &config, const Snapshot &snapshot,
                    std::array<uint8_t, Match::WireSize> *output);
bool DecodeSnapshot(const Config &config, const uint8_t *bytes, size_t size,
                    Snapshot *output);

} // namespace Ctf

#endif
