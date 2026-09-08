#include "ctf_rules.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace Ctf
{
namespace
{
constexpr uint32_t MaxElapsedMs = 0x7fffffffu;
constexpr uint16_t WireVersion = 1;
static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559,
              "CTF wire format requires IEEE-754 binary32 floats");

bool Finite(const Position &p)
{
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}

bool SamePosition(const Position &a, const Position &b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

double DistanceSquared(const Position &a, const Position &b)
{
    const double x = static_cast<double>(a.x) - b.x;
    const double y = static_cast<double>(a.y) - b.y;
    const double z = static_cast<double>(a.z) - b.z;
    return x * x + y * y + z * z;
}

bool Contact(const Position &a, const Position &b, float radius)
{
    return DistanceSquared(a, b) <= static_cast<double>(radius) * radius;
}

uint32_t FloatBits(float value)
{
    // +0 and -0 represent the same authored coordinate/radius.
    if (value == 0.0f)
        value = 0.0f;
    uint32_t bits;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

float BitsFloat(uint32_t bits)
{
    float value;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

bool ValidSnapshot(const Config &config, const Snapshot &snapshot)
{
    if (!config.Valid())
        return false;
    for (uint32_t score : snapshot.scores)
        if (score > config.scoreLimit)
            return false;

    switch (snapshot.phase)
    {
    case Phase::Running:
    case Phase::Aborted:
        if (snapshot.winner != -1 ||
            snapshot.scores[0] >= config.scoreLimit ||
            snapshot.scores[1] >= config.scoreLimit)
            return false;
        break;
    case Phase::Won:
        if (snapshot.winner < 0 || snapshot.winner > 1 ||
            snapshot.scores[static_cast<size_t>(snapshot.winner)] != config.scoreLimit ||
            snapshot.scores[1u - static_cast<size_t>(snapshot.winner)] >= config.scoreLimit)
            return false;
        break;
    default:
        return false;
    }

    for (size_t team = 0; team < 2; ++team)
    {
        const Flag &flag = snapshot.flags[team];
        if (!Finite(flag.position))
            return false;
        switch (flag.state)
        {
        case FlagState::Home:
            if (flag.carrier != 0 || flag.remainingMs != 0 ||
                !SamePosition(flag.position, config.bases[team]))
                return false;
            break;
        case FlagState::Carried:
            if (flag.carrier == 0 || flag.remainingMs != 0)
                return false;
            break;
        case FlagState::Dropped:
            if (flag.carrier != 0 || flag.remainingMs == 0 ||
                flag.remainingMs > config.returnMs)
                return false;
            break;
        default:
            return false;
        }
    }
    if (snapshot.flags[0].state == FlagState::Carried &&
        snapshot.flags[1].state == FlagState::Carried &&
        snapshot.flags[0].carrier == snapshot.flags[1].carrier)
        return false;

    // A victory can only follow a capture, which returns the enemy flag while
    // the scoring team's flag is home. Both flags therefore finish at home.
    if (snapshot.phase == Phase::Won &&
        (snapshot.flags[0].state != FlagState::Home ||
         snapshot.flags[1].state != FlagState::Home))
        return false;
    return true;
}

void ReturnHome(Flag &flag, const Position &base)
{
    flag = Flag{};
    flag.position = base;
}

bool SameState(const Snapshot &a, const Snapshot &b)
{
    if (a.scores != b.scores || a.phase != b.phase || a.winner != b.winner)
        return false;
    for (size_t team = 0; team < 2; ++team)
    {
        const Flag &fa = a.flags[team];
        const Flag &fb = b.flags[team];
        if (fa.state != fb.state || fa.carrier != fb.carrier ||
            fa.remainingMs != fb.remainingMs || !SamePosition(fa.position, fb.position))
            return false;
    }
    return true;
}

bool SameVehicle(const Vehicle &a, const Vehicle &b)
{
    return a.id == b.id && a.owner == b.owner && a.eligible == b.eligible &&
           SamePosition(a.position, b.position);
}

bool PrepareVehicles(const std::vector<Vehicle> &input, std::vector<Vehicle> *output)
{
    for (const Vehicle &vehicle : input)
        if (vehicle.id == 0 || vehicle.owner > 7 || !Finite(vehicle.position))
            return false;
    *output = input;
    std::sort(output->begin(), output->end(),
              [](const Vehicle &a, const Vehicle &b) { return a.id < b.id; });
    for (size_t i = 1; i < output->size(); ++i)
        if ((*output)[i - 1].id == (*output)[i].id &&
            !SameVehicle((*output)[i - 1], (*output)[i]))
            return false;
    output->erase(std::unique(output->begin(), output->end(),
                             [](const Vehicle &a, const Vehicle &b) { return a.id == b.id; }),
                  output->end());
    return true;
}

const Vehicle *FindVehicle(const std::vector<Vehicle> &vehicles, uint32_t id)
{
    const auto it = std::lower_bound(vehicles.begin(), vehicles.end(), id,
                                   [](const Vehicle &v, uint32_t key) { return v.id < key; });
    return it != vehicles.end() && it->id == id ? &*it : nullptr;
}

class Writer
{
public:
    explicit Writer(uint8_t *bytes) : _bytes(bytes) {}
    void U8(uint8_t value) { _bytes[_at++] = value; }
    void U16(uint16_t value) { U8(static_cast<uint8_t>(value)); U8(static_cast<uint8_t>(value >> 8)); }
    void U32(uint32_t value)
    {
        for (unsigned shift = 0; shift < 32; shift += 8)
            U8(static_cast<uint8_t>(value >> shift));
    }
    void Pos(const Position &p) { U32(FloatBits(p.x)); U32(FloatBits(p.y)); U32(FloatBits(p.z)); }
private:
    uint8_t *_bytes;
    size_t _at = 0;
};

class Reader
{
public:
    explicit Reader(const uint8_t *bytes) : _bytes(bytes) {}
    uint8_t U8() { return _bytes[_at++]; }
    uint16_t U16()
    {
        const uint16_t low = U8();
        return static_cast<uint16_t>(low | static_cast<uint16_t>(U8()) << 8);
    }
    uint32_t U32()
    {
        uint32_t value = 0;
        for (unsigned shift = 0; shift < 32; shift += 8)
            value |= static_cast<uint32_t>(U8()) << shift;
        return value;
    }
    Position Pos()
    {
        Position p;
        p.x = BitsFloat(U32());
        p.y = BitsFloat(U32());
        p.z = BitsFloat(U32());
        return p;
    }
private:
    const uint8_t *_bytes;
    size_t _at = 0;
};
} // namespace

constexpr size_t Match::WireSize;

bool Config::Valid() const
{
    if (!enabled || !baseSet[0] || !baseSet[1] ||
        owners[0] == 0 || owners[0] > 7 || owners[1] == 0 || owners[1] > 7 ||
        owners[0] == owners[1] || !Finite(bases[0]) || !Finite(bases[1]) ||
        !std::isfinite(radius) || radius <= 0.0f ||
        returnMs == 0 || returnMs > MaxElapsedMs || scoreLimit == 0)
        return false;
    const double separation = 2.0 * static_cast<double>(radius);
    return DistanceSquared(bases[0], bases[1]) > separation * separation;
}

uint32_t Config::Fingerprint() const
{
    if (!Valid())
        return 0;
    std::array<uint8_t, 44> bytes{};
    Writer writer(bytes.data());
    writer.U8('C'); writer.U8('T'); writer.U8('F'); writer.U8('R');
    writer.U16(WireVersion);
    writer.U8(owners[0]); writer.U8(owners[1]);
    writer.Pos(bases[0]); writer.Pos(bases[1]);
    writer.U32(FloatBits(radius));
    writer.U32(returnMs);
    writer.U32(scoreLimit);
    uint32_t hash = 2166136261u;
    for (uint8_t byte : bytes)
    {
        hash ^= byte;
        hash *= 16777619u;
    }
    return hash;
}

bool Match::Start(const Config &config)
{
    if (!config.Valid())
        return false;
    Snapshot initial;
    initial.serial = 1;
    ReturnHome(initial.flags[0], config.bases[0]);
    ReturnHome(initial.flags[1], config.bases[1]);
    _rules = config;
    _state = initial;
    _active = true;
    return true;
}

void Match::Reset()
{
    _active = false;
    _rules = Config{};
    _state = Snapshot{};
}

bool Match::Step(uint32_t elapsedMs, const std::vector<Vehicle> &input)
{
    if (!_active || _state.phase != Phase::Running)
        return false;
    std::vector<Vehicle> vehicles;
    if (!PrepareVehicles(input, &vehicles))
        return false;

    const uint32_t advance = std::min(elapsedMs, MaxElapsedMs);
    Snapshot next = _state;
    std::array<bool, 2> transitioned{{false, false}};

    // Resolve carrier existence/ownership before any spatial contact. Invalid
    // carriers drop at their last accepted position, never at an invalid input.
    for (size_t team = 0; team < 2; ++team)
    {
        Flag &flag = next.flags[team];
        if (flag.state != FlagState::Carried)
            continue;
        const Vehicle *carrier = FindVehicle(vehicles, flag.carrier);
        if (!carrier || !carrier->eligible || carrier->owner != _rules.owners[1 - team])
        {
            flag.state = FlagState::Dropped;
            flag.carrier = 0;
            flag.remainingMs = _rules.returnMs;
            transitioned[team] = true;
        }
        else
            flag.position = carrier->position;
    }

    // Only drops present before this frame consume time or accept a return.
    for (size_t team = 0; team < 2; ++team)
    {
        Flag &flag = next.flags[team];
        if (flag.state != FlagState::Dropped || transitioned[team])
            continue;
        if (advance >= flag.remainingMs)
        {
            ReturnHome(flag, _rules.bases[team]);
            transitioned[team] = true;
            continue;
        }
        flag.remainingMs -= advance;
        for (const Vehicle &vehicle : vehicles)
        {
            if (vehicle.eligible && vehicle.owner == _rules.owners[team] &&
                Contact(vehicle.position, flag.position, _rules.radius))
            {
                ReturnHome(flag, _rules.bases[team]);
                transitioned[team] = true;
                break;
            }
        }
    }

    // Captures precede new pickups. Lock both involved flags for this frame so
    // a capture cannot simultaneously expose a freshly returned or defended flag.
    for (size_t team = 0; team < 2; ++team)
    {
        const size_t enemy = 1 - team;
        if (transitioned[team] || transitioned[enemy] ||
            _state.flags[team].state != FlagState::Home ||
            next.flags[team].state != FlagState::Home ||
            next.flags[enemy].state != FlagState::Carried)
            continue;
        if (!Contact(next.flags[enemy].position, _rules.bases[team], _rules.radius))
            continue;
        ReturnHome(next.flags[enemy], _rules.bases[enemy]);
        ++next.scores[team];
        transitioned[team] = true;
        transitioned[enemy] = true;
        if (next.scores[team] == _rules.scoreLimit)
        {
            next.phase = Phase::Won;
            next.winner = static_cast<int8_t>(team);
        }
    }

    if (next.phase == Phase::Running)
    {
        for (size_t team = 0; team < 2; ++team)
        {
            Flag &flag = next.flags[team];
            if (transitioned[team] || flag.state == FlagState::Carried)
                continue;
            for (const Vehicle &vehicle : vehicles)
            {
                if (!vehicle.eligible || vehicle.owner != _rules.owners[1 - team] ||
                    !Contact(vehicle.position, flag.position, _rules.radius))
                    continue;
                if (next.flags[1 - team].state == FlagState::Carried &&
                    next.flags[1 - team].carrier == vehicle.id)
                    continue;
                flag.state = FlagState::Carried;
                flag.carrier = vehicle.id;
                flag.position = vehicle.position;
                flag.remainingMs = 0;
                break;
            }
        }
    }

    if (SameState(_state, next))
        return false;
    next.serial = _state.serial + 1u;
    _state = next;
    return true;
}

void Match::Abort()
{
    if (_active && _state.phase == Phase::Running)
    {
        _state.phase = Phase::Aborted;
        _state.winner = -1;
        ++_state.serial;
    }
}

bool Match::ApplySnapshot(const Snapshot &snapshot)
{
    if (!_active || _state.phase != Phase::Running || !ValidSnapshot(_rules, snapshot))
        return false;
    const uint32_t delta = snapshot.serial - _state.serial;
    if (delta == 0 || delta >= 0x80000000u ||
        snapshot.scores[0] < _state.scores[0] || snapshot.scores[1] < _state.scores[1])
        return false;
    _state = snapshot;
    return true;
}

bool EncodeSnapshot(const Config &config, const Snapshot &snapshot,
                    std::array<uint8_t, Match::WireSize> *output)
{
    if (!output || !ValidSnapshot(config, snapshot))
        return false;
    std::array<uint8_t, Match::WireSize> bytes{};
    Writer writer(bytes.data());
    writer.U8('C'); writer.U8('T'); writer.U8('F'); writer.U8('1');
    writer.U16(WireVersion);
    writer.U16(0);
    writer.U32(config.Fingerprint());
    writer.U32(snapshot.serial);
    writer.U32(snapshot.scores[0]); writer.U32(snapshot.scores[1]);
    writer.U8(static_cast<uint8_t>(snapshot.phase));
    writer.U8(snapshot.winner < 0 ? 255 : static_cast<uint8_t>(snapshot.winner));
    writer.U16(0);
    for (const Flag &flag : snapshot.flags)
    {
        writer.U8(static_cast<uint8_t>(flag.state));
        writer.U8(0); writer.U16(0);
        writer.U32(flag.carrier);
        writer.Pos(flag.position);
        writer.U32(flag.remainingMs);
    }
    *output = bytes;
    return true;
}

bool DecodeSnapshot(const Config &config, const uint8_t *bytes, size_t size,
                    Snapshot *output)
{
    if (!bytes || !output || size != Match::WireSize || !config.Valid())
        return false;
    Reader reader(bytes);
    if (reader.U8() != 'C' || reader.U8() != 'T' || reader.U8() != 'F' || reader.U8() != '1' ||
        reader.U16() != WireVersion || reader.U16() != 0 || reader.U32() != config.Fingerprint())
        return false;
    Snapshot decoded;
    decoded.serial = reader.U32();
    decoded.scores[0] = reader.U32(); decoded.scores[1] = reader.U32();
    decoded.phase = static_cast<Phase>(reader.U8());
    const uint8_t winner = reader.U8();
    if (winner != 255 && winner > 1)
        return false;
    decoded.winner = winner == 255 ? -1 : static_cast<int8_t>(winner);
    if (reader.U16() != 0)
        return false;
    for (Flag &flag : decoded.flags)
    {
        flag.state = static_cast<FlagState>(reader.U8());
        if (reader.U8() != 0 || reader.U16() != 0)
            return false;
        flag.carrier = reader.U32();
        flag.position = reader.Pos();
        flag.remainingMs = reader.U32();
    }
    if (!ValidSnapshot(config, decoded))
        return false;
    *output = decoded;
    return true;
}

} // namespace Ctf
