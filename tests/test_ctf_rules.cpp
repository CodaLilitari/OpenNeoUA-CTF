#include "../Data/src/world/ctf_rules.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
unsigned checks = 0;
#define CHECK(expr) do { ++checks; if (!(expr)) throw std::runtime_error( \
    std::string(__FILE__) + ":" + std::to_string(__LINE__) + ": " #expr); } while (false)

using Bytes = std::array<uint8_t, Ctf::Match::WireSize>;

Ctf::Config Rules()
{
    Ctf::Config config;
    config.enabled = true;
    config.baseSet = {{true, true}};
    config.bases[0] = {0, 0, 0};
    config.bases[1] = {1000, 0, 0};
    config.radius = 100;
    config.returnMs = 1000;
    return config;
}

Ctf::Vehicle V(uint32_t id, uint8_t owner, Ctf::Position position, bool eligible = true)
{
    return {id, owner, position, eligible};
}

Bytes Encode(const Ctf::Match &match)
{
    Bytes bytes;
    CHECK(Ctf::EncodeSnapshot(match.Rules(), match.State(), &bytes));
    return bytes;
}

void Put32(Bytes &bytes, size_t offset, uint32_t value)
{
    bytes[offset] = static_cast<uint8_t>(value);
    bytes[offset + 1] = static_cast<uint8_t>(value >> 8);
    bytes[offset + 2] = static_cast<uint8_t>(value >> 16);
    bytes[offset + 3] = static_cast<uint8_t>(value >> 24);
}

void CheckRejectedWire(const Ctf::Config &config, const Bytes &bytes)
{
    Ctf::Snapshot output;
    output.serial = 0x12345678;
    output.scores = {{123, 456}};
    output.winner = 1;
    CHECK(!Ctf::DecodeSnapshot(config, bytes.data(), bytes.size(), &output));
    CHECK(output.serial == 0x12345678 && output.scores[0] == 123 &&
          output.scores[1] == 456 && output.winner == 1);
}

void TestConfigAndStart()
{
    Ctf::Match match;
    CHECK(!match.Active());
    CHECK(!match.Start(Ctf::Config{}));
    CHECK(!match.Step(1, {}));
    const Ctf::Config config = Rules();
    CHECK(config.Valid());
    CHECK(config.Fingerprint() != 0);
    CHECK(match.Start(config));
    CHECK(match.Active() && match.State().serial == 1);
    CHECK(match.State().winner == -1 && match.State().phase == Ctf::Phase::Running);
    CHECK(match.State().flags[1].position.x == 1000);
    const Bytes before = Encode(match);

    std::vector<Ctf::Config> invalid;
    auto bad = config; bad.enabled = false; invalid.push_back(bad);
    bad = config; bad.baseSet[0] = false; invalid.push_back(bad);
    bad = config; bad.baseSet[1] = false; invalid.push_back(bad);
    bad = config; bad.owners[0] = 0; invalid.push_back(bad);
    bad = config; bad.owners[1] = 8; invalid.push_back(bad);
    bad = config; bad.owners[1] = bad.owners[0]; invalid.push_back(bad);
    bad = config; bad.radius = 0; invalid.push_back(bad);
    bad = config; bad.radius = -1; invalid.push_back(bad);
    bad = config; bad.radius = std::numeric_limits<float>::infinity(); invalid.push_back(bad);
    bad = config; bad.radius = std::numeric_limits<float>::quiet_NaN(); invalid.push_back(bad);
    bad = config; bad.bases[0].y = std::numeric_limits<float>::quiet_NaN(); invalid.push_back(bad);
    bad = config; bad.bases[1].z = -std::numeric_limits<float>::infinity(); invalid.push_back(bad);
    bad = config; bad.bases[1].x = 200; invalid.push_back(bad); // Touching base spheres rejected.
    bad = config; bad.bases[1] = bad.bases[0]; invalid.push_back(bad);
    bad = config; bad.returnMs = 0; invalid.push_back(bad);
    bad = config; bad.returnMs = 0x80000000u; invalid.push_back(bad);
    bad = config; bad.scoreLimit = 0; invalid.push_back(bad);
    for (const auto &entry : invalid)
    {
        CHECK(!entry.Valid() && entry.Fingerprint() == 0);
        CHECK(!match.Start(entry));
        CHECK(Encode(match) == before);
    }

    bad = config; bad.bases[1].x = std::nextafter(200.0f, 300.0f);
    CHECK(bad.Valid());
    bad = config; bad.bases[0].x = -0.0f;
    CHECK(bad.Fingerprint() == config.Fingerprint());
    bad = config; ++bad.returnMs; CHECK(bad.Fingerprint() != config.Fingerprint());
    bad = config; ++bad.scoreLimit; CHECK(bad.Fingerprint() != config.Fingerprint());
    bad = config; ++bad.radius; CHECK(bad.Fingerprint() != config.Fingerprint());
    bad = config; bad.owners[0] = 2; CHECK(bad.Fingerprint() != config.Fingerprint());
    bad = config; ++bad.bases[1].z; CHECK(bad.Fingerprint() != config.Fingerprint());
    match.Reset();
    CHECK(!match.Active() && match.State().serial == 0 && !match.Rules().enabled);
    match.Abort();
    CHECK(match.State().phase == Ctf::Phase::Running);
}

void TestCaptureBothTeamsAndFinish()
{
    for (size_t team = 0; team < 2; ++team)
    {
        const auto config = Rules();
        Ctf::Match match;
        CHECK(match.Start(config));
        auto carrier = V(123, config.owners[team], config.bases[1 - team]);
        for (uint32_t score = 1; score <= config.scoreLimit; ++score)
        {
            carrier.position = config.bases[1 - team];
            CHECK(match.Step(16, {carrier}));
            CHECK(match.State().flags[1 - team].state == Ctf::FlagState::Carried);
            CHECK(match.State().flags[1 - team].carrier == carrier.id);
            CHECK(match.State().scores[team] == score - 1);
            carrier.position = config.bases[team];
            CHECK(match.Step(16, {carrier}));
            CHECK(match.State().scores[team] == score);
            CHECK(match.State().flags[0].state == Ctf::FlagState::Home);
            CHECK(match.State().flags[1].state == Ctf::FlagState::Home);
            if (score < config.scoreLimit)
                CHECK(!match.Step(0, {carrier})); // No duplicate score.
        }
        CHECK(match.Active());
        CHECK(match.State().phase == Ctf::Phase::Won);
        CHECK(match.State().winner == static_cast<int8_t>(team));
        const auto end = Encode(match);
        carrier.position = config.bases[1 - team];
        CHECK(!match.Step(UINT32_MAX, {carrier}));
        match.Abort();
        CHECK(Encode(match) == end);
        auto reopen = match.State();
        ++reopen.serial;
        reopen.phase = Ctf::Phase::Running;
        reopen.scores = {{0, 0}};
        reopen.winner = -1;
        CHECK(!match.ApplySnapshot(reopen));
        CHECK(match.Start(config));
        CHECK(match.State().serial == 1 && match.State().scores[team] == 0);
    }
}

void TestVehicleBindingAndCarrierLoss()
{
    for (unsigned kind = 0; kind < 3; ++kind)
    {
        auto config = Rules();
        Ctf::Match match;
        CHECK(match.Start(config));
        auto carrier = V(19, 1, config.bases[1]);
        CHECK(match.Step(1, {carrier}));
        auto possessedElsewhere = V(1, 1, config.bases[0]);
        CHECK(!match.Step(50, {carrier, possessedElsewhere}));
        CHECK(match.State().flags[1].carrier == 19 && match.State().scores[0] == 0);
        carrier.position = {600, 25, 50};
        CHECK(match.Step(50, {carrier, possessedElsewhere}));
        auto invalid = carrier;
        invalid.position = {900, 30, 75};
        std::vector<Ctf::Vehicle> vehicles;
        if (kind == 1) { invalid.eligible = false; vehicles.push_back(invalid); }
        if (kind == 2) { invalid.owner = 6; vehicles.push_back(invalid); }
        CHECK(match.Step(UINT32_MAX, vehicles));
        CHECK(match.State().flags[1].state == Ctf::FlagState::Dropped);
        CHECK(match.State().flags[1].position.x == 600 && match.State().flags[1].position.y == 25);
        CHECK(match.State().flags[1].carrier == 0 && match.State().flags[1].remainingMs == 1000);
        CHECK(match.Step(999, {}));
        CHECK(match.State().flags[1].remainingMs == 1);
        CHECK(match.Step(1, {V(1, 1, config.bases[1])}));
        CHECK(match.State().flags[1].state == Ctf::FlagState::Home); // Timeout wins this frame.
        CHECK(match.Step(0, {V(1, 1, config.bases[1])}));
        CHECK(match.State().flags[1].state == Ctf::FlagState::Carried);
    }
}

void TestOwnFlagReturnCapturePhases()
{
    const auto config = Rules();
    Ctf::Match match;
    CHECK(match.Start(config));
    auto a = V(10, 1, config.bases[1]);
    auto b = V(20, 6, config.bases[0]);
    CHECK(match.Step(1, {a, b}));
    CHECK(match.State().flags[0].state == Ctf::FlagState::Carried &&
          match.State().flags[1].state == Ctf::FlagState::Carried);
    a.position = config.bases[0];
    b.position = config.bases[1];
    CHECK(match.Step(1, {a, b}));
    CHECK(match.State().scores[0] == 0 && match.State().scores[1] == 0);
    b.eligible = false;
    auto returner = V(30, 1, config.bases[1]);
    CHECK(match.Step(1, {a, b, returner}));
    CHECK(match.State().flags[0].state == Ctf::FlagState::Dropped); // New drop cannot return yet.
    CHECK(match.Step(1, {a, b, returner}));
    CHECK(match.State().flags[0].state == Ctf::FlagState::Home);
    CHECK(match.State().scores[0] == 0); // Friendly return cannot cause a same-frame capture.
    auto thief = V(40, 6, config.bases[0]);
    CHECK(match.Step(1, {a, b, returner, thief}));
    CHECK(match.State().scores[0] == 1);
    CHECK(match.State().flags[0].state == Ctf::FlagState::Home);
    CHECK(match.State().flags[1].state == Ctf::FlagState::Home); // Capture locks both flags this frame.
    CHECK(match.Step(1, {a, b, returner, thief}));
    CHECK(match.State().flags[0].carrier == thief.id && match.State().flags[1].carrier == returner.id);
}

void TestDroppedFriendlyPriorityAndEnemyPickup()
{
    const auto config = Rules();
    for (bool friendly : {false, true})
    {
        Ctf::Match match;
        CHECK(match.Start(config));
        auto carrier = V(10, 1, config.bases[1]);
        CHECK(match.Step(1, {carrier}));
        carrier.position = {500, 0, 0};
        CHECK(match.Step(1, {carrier}));
        CHECK(match.Step(1, {}));
        std::vector<Ctf::Vehicle> touchers{V(1, 1, carrier.position)};
        if (friendly)
            touchers.push_back(V(999, 6, carrier.position));
        CHECK(match.Step(1, touchers));
        CHECK(match.State().flags[1].state == (friendly ? Ctf::FlagState::Home : Ctf::FlagState::Carried));
        CHECK(match.State().flags[1].carrier == (friendly ? 0u : 1u));
    }
}

void TestContactBoundsAndExtremeCoordinates()
{
    const auto config = Rules();
    for (const Ctf::Position p : std::vector<Ctf::Position>{{900, 0, 0}, {1000, 100, 0}, {1000, 0, -100}})
    {
        Ctf::Match match;
        CHECK(match.Start(config));
        CHECK(match.Step(0, {V(1, 1, p)}));
    }
    for (const Ctf::Position p : std::vector<Ctf::Position>{
             {std::nextafter(900.0f, 0.0f), 0, 0}, {1000, 101, 0}, {1000, 0, -101}, {100, 0, 0}})
    {
        Ctf::Match match;
        CHECK(match.Start(config));
        CHECK(!match.Step(0, {V(1, 1, p)}));
    }
    Ctf::Match match;
    CHECK(match.Start(config));
    CHECK(!match.Step(0, {V(1, 0, config.bases[1]), V(2, 2, config.bases[1]), V(3, 1, config.bases[1], false)}));

    auto extreme = config;
    extreme.bases[0] = {-std::numeric_limits<float>::max(), 0, 0};
    extreme.bases[1] = {std::numeric_limits<float>::max(), 0, 0};
    extreme.radius = std::numeric_limits<float>::max() / 4;
    CHECK(extreme.Valid());
    CHECK(match.Start(extreme));
    CHECK(!match.Step(1, {V(1, 1, {0, 0, 0})}));
    CHECK(match.Step(1, {V(1, 1, extreme.bases[1])}));
    CHECK(match.Step(1, {V(1, 1, extreme.bases[0])}));
    CHECK(match.State().scores[0] == 1);
    Encode(match);
}

void TestDeterministicTiesAndRejectedFrames()
{
    const auto config = Rules();
    std::vector<Ctf::Vehicle> candidates{V(UINT32_MAX, 1, config.bases[1]), V(11, 1, config.bases[1]), V(3, 1, config.bases[1])};
    std::array<unsigned, 3> order{{0, 1, 2}};
    Bytes expected{};
    bool first = true;
    do
    {
        Ctf::Match match;
        CHECK(match.Start(config));
        CHECK(match.Step(1, {candidates[order[0]], candidates[order[1]], candidates[order[2]], candidates[order[1]]}));
        CHECK(match.State().flags[1].carrier == 3);
        if (first) { expected = Encode(match); first = false; }
        CHECK(Encode(match) == expected);
    } while (std::next_permutation(order.begin(), order.end()));

    Ctf::Match match;
    CHECK(match.Start(config));
    CHECK(match.Step(1, {V(9, 1, config.bases[1])}));
    CHECK(match.Step(1, {}));
    const auto unchanged = Encode(match);
    const auto duplicate = V(22, 1, {500, 0, 0});
    std::vector<std::vector<Ctf::Vehicle>> invalid;
    auto other = duplicate; other.owner = 6; invalid.push_back({duplicate, other});
    other = duplicate; other.eligible = false; invalid.push_back({duplicate, other});
    other = duplicate; other.position.z = 1; invalid.push_back({duplicate, other});
    other = duplicate; other.id = 0; invalid.push_back({other});
    other = duplicate; other.owner = 8; invalid.push_back({other});
    other = duplicate; other.position.x = std::numeric_limits<float>::quiet_NaN(); invalid.push_back({other});
    other = duplicate; other.position.y = std::numeric_limits<float>::infinity(); invalid.push_back({other});
    for (const auto &input : invalid)
    {
        CHECK(!match.Step(UINT32_MAX, input));
        CHECK(Encode(match) == unchanged); // Even the old drop timer is unchanged.
    }
    CHECK(match.Step(UINT32_MAX, {}));
    CHECK(match.State().flags[1].state == Ctf::FlagState::Home);
}

void TestSnapshotValidationAndSerialOrdering()
{
    const auto config = Rules();
    Ctf::Match match;
    CHECK(match.Start(config));
    auto snapshot = match.State();
    CHECK(!match.ApplySnapshot(snapshot));
    snapshot.serial = 0; CHECK(!match.ApplySnapshot(snapshot));
    snapshot.serial = 0x80000001u; CHECK(!match.ApplySnapshot(snapshot));
    snapshot.serial = 0x7fffffffu; CHECK(match.ApplySnapshot(snapshot));
    snapshot.serial = 0xfffffffeu; CHECK(match.ApplySnapshot(snapshot));
    snapshot.serial = UINT32_MAX; CHECK(match.ApplySnapshot(snapshot));
    snapshot.serial = 0; CHECK(match.ApplySnapshot(snapshot));
    snapshot.serial = UINT32_MAX; CHECK(!match.ApplySnapshot(snapshot));
    snapshot.serial = 0x80000000u; CHECK(!match.ApplySnapshot(snapshot));
    snapshot.serial = 1; snapshot.scores[0] = 1; CHECK(match.ApplySnapshot(snapshot));
    snapshot.serial = 2; snapshot.scores[0] = 0; CHECK(!match.ApplySnapshot(snapshot));

    const auto unchanged = Encode(match);
    auto valid = match.State(); ++valid.serial;
    std::vector<Ctf::Snapshot> invalid;
    auto bad = valid; bad.phase = static_cast<Ctf::Phase>(3); invalid.push_back(bad);
    bad = valid; bad.winner = 0; invalid.push_back(bad);
    bad = valid; bad.flags[0].state = static_cast<Ctf::FlagState>(3); invalid.push_back(bad);
    bad = valid; bad.flags[0].carrier = 2; invalid.push_back(bad);
    bad = valid; bad.flags[0].remainingMs = 1; invalid.push_back(bad);
    bad = valid; bad.flags[0].position.x = 1; invalid.push_back(bad);
    bad = valid; bad.flags[0].position.x = std::numeric_limits<float>::infinity(); invalid.push_back(bad);
    bad = valid; bad.flags[0].state = Ctf::FlagState::Carried; invalid.push_back(bad);
    bad = valid; bad.flags[0].state = Ctf::FlagState::Dropped; invalid.push_back(bad);
    bad = valid; bad.flags[0].state = Ctf::FlagState::Dropped; bad.flags[0].remainingMs = 1001; invalid.push_back(bad);
    bad = valid; bad.scores[0] = config.scoreLimit; invalid.push_back(bad);
    bad = valid; bad.phase = Ctf::Phase::Won; bad.winner = 0; invalid.push_back(bad);
    bad = valid; bad.phase = Ctf::Phase::Won; bad.winner = 0; bad.scores = {{3, 3}}; invalid.push_back(bad);
    bad = valid; bad.flags[0].state = bad.flags[1].state = Ctf::FlagState::Carried;
    bad.flags[0].carrier = bad.flags[1].carrier = 99; invalid.push_back(bad);
    for (const auto &entry : invalid)
    {
        CHECK(!match.ApplySnapshot(entry));
        Bytes output; output.fill(0xa5);
        const auto original = output;
        CHECK(!Ctf::EncodeSnapshot(config, entry, &output));
        CHECK(output == original && Encode(match) == unchanged);
    }

    match.Abort();
    CHECK(match.Active() && match.State().phase == Ctf::Phase::Aborted);
    const auto aborted = Encode(match);
    match.Abort();
    CHECK(!match.Step(UINT32_MAX, {}));
    valid.serial += 50;
    CHECK(!match.ApplySnapshot(valid));
    CHECK(Encode(match) == aborted);
}

void TestCodecAndMalformedPackets()
{
    auto config = Rules();
    Ctf::Match match;
    CHECK(match.Start(config));
    auto snapshot = match.State();
    snapshot.serial = 0x12345678;
    CHECK(match.ApplySnapshot(snapshot));
    const auto bytes = Encode(match);
    CHECK(bytes.size() == 76 && bytes[0] == 'C' && bytes[3] == '1');
    CHECK(bytes[4] == 1 && bytes[5] == 0 && bytes[6] == 0 && bytes[7] == 0);
    CHECK(bytes[12] == 0x78 && bytes[13] == 0x56 && bytes[14] == 0x34 && bytes[15] == 0x12);
    CHECK(bytes[25] == 255);
    CHECK(bytes[60] == 0 && bytes[61] == 0 && bytes[62] == 0x7a && bytes[63] == 0x44); // IEEE float 1000 LE.
    Ctf::Snapshot decoded;
    CHECK(Ctf::DecodeSnapshot(config, bytes.data(), bytes.size(), &decoded));
    Bytes reencoded;
    CHECK(Ctf::EncodeSnapshot(config, decoded, &reencoded) && reencoded == bytes);
    for (size_t size = 0; size < bytes.size(); ++size)
    {
        decoded.serial = 42;
        CHECK(!Ctf::DecodeSnapshot(config, bytes.data(), size, &decoded));
        CHECK(decoded.serial == 42);
    }
    std::array<uint8_t, 77> extra{};
    std::copy(bytes.begin(), bytes.end(), extra.begin());
    CHECK(!Ctf::DecodeSnapshot(config, extra.data(), extra.size(), &decoded));
    CHECK(!Ctf::DecodeSnapshot(config, nullptr, bytes.size(), &decoded));
    CHECK(!Ctf::DecodeSnapshot(config, bytes.data(), bytes.size(), nullptr));
    CHECK(!Ctf::EncodeSnapshot(config, snapshot, nullptr));
    auto different = config; ++different.returnMs;
    CheckRejectedWire(different, bytes);
    different = config; different.enabled = false;
    CheckRejectedWire(different, bytes);

    for (size_t offset : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u,
                          26u, 27u, 29u, 30u, 31u, 53u, 54u, 55u})
    {
        auto bad = bytes; bad[offset] ^= 0x80;
        CheckRejectedWire(config, bad);
    }
    auto bad = bytes; bad[24] = 3; CheckRejectedWire(config, bad);
    bad = bytes; bad[25] = 2; CheckRejectedWire(config, bad);
    bad = bytes; bad[25] = 0; CheckRejectedWire(config, bad);
    bad = bytes; bad[28] = 3; CheckRejectedWire(config, bad);
    bad = bytes; bad[52] = 3; CheckRejectedWire(config, bad);
    bad = bytes; Put32(bad, 16, 4); CheckRejectedWire(config, bad);
    bad = bytes; Put32(bad, 20, 3); CheckRejectedWire(config, bad);
    bad = bytes; Put32(bad, 32, 1); CheckRejectedWire(config, bad);
    bad = bytes; Put32(bad, 48, 1); CheckRejectedWire(config, bad);
    bad = bytes; Put32(bad, 36, 0x3f800000u); CheckRejectedWire(config, bad);
    for (size_t offset : {36u, 40u, 44u, 60u, 64u, 68u})
    {
        for (uint32_t bits : {0x7fc00000u, 0x7f800000u, 0xff800000u})
        {
            bad = bytes; Put32(bad, offset, bits); CheckRejectedWire(config, bad);
        }
    }
    bad = bytes; bad[28] = 1; CheckRejectedWire(config, bad); // Carried ID cannot be zero.
    bad = bytes; bad[28] = 2; CheckRejectedWire(config, bad); // Dropped timer cannot be zero.
    bad = bytes; bad[28] = 2; Put32(bad, 48, 1001); CheckRejectedWire(config, bad);
    bad = bytes; bad[28] = bad[52] = 1;
    Put32(bad, 32, 1); Put32(bad, 56, 1); CheckRejectedWire(config, bad);

    // Round trips must also preserve real carried, moving, dropped and aborted states.
    CHECK(match.Step(1, {V(19, 1, config.bases[1])}));
    for (unsigned phase = 0; phase < 3; ++phase)
    {
        const auto activeBytes = Encode(match);
        CHECK(Ctf::DecodeSnapshot(config, activeBytes.data(), activeBytes.size(), &decoded));
        CHECK(Ctf::EncodeSnapshot(config, decoded, &reencoded) && reencoded == activeBytes);
        if (phase == 0) CHECK(match.Step(1, {}));
        if (phase == 1) match.Abort();
    }
}

void TestCounterLimitsAndLocalSerialWrap()
{
    auto config = Rules();
    config.scoreLimit = UINT32_MAX;
    config.returnMs = 0x7fffffffu;
    Ctf::Match match;
    CHECK(match.Start(config));
    auto snapshot = match.State();
    snapshot.serial = 0x7fffffffu;
    snapshot.scores[0] = UINT32_MAX - 1;
    CHECK(match.ApplySnapshot(snapshot));
    snapshot.serial = 0xfffffffeu;
    CHECK(match.ApplySnapshot(snapshot));
    CHECK(match.Step(1, {V(1, 1, config.bases[1])}));
    CHECK(match.State().serial == UINT32_MAX);
    CHECK(match.Step(1, {V(1, 1, config.bases[0])}));
    CHECK(match.State().serial == 0 && match.State().scores[0] == UINT32_MAX);
    CHECK(match.State().phase == Ctf::Phase::Won);
    Encode(match);
    CHECK(match.Start(config));
    CHECK(match.Step(1, {V(1, 1, config.bases[1])}));
    CHECK(match.Step(1, {}));
    CHECK(match.State().flags[1].remainingMs == 0x7fffffffu);
    CHECK(match.Step(UINT32_MAX, {}));
    CHECK(match.State().flags[1].state == Ctf::FlagState::Home);
}

void TestSeededPermutationTrace()
{
    auto config = Rules();
    config.scoreLimit = 100;
    Ctf::Match a, b;
    CHECK(a.Start(config) && b.Start(config));
    std::mt19937 rng(0x43544631u);
    for (unsigned tick = 0; tick < 1000; ++tick)
    {
        std::vector<Ctf::Vehicle> vehicles;
        for (uint32_t id = 1; id <= 12; ++id)
        {
            const auto x = static_cast<float>((rng() % 11) * 100);
            const auto y = static_cast<float>((rng() % 3) * 50);
            vehicles.push_back(V(id, id & 1 ? 1 : 6, {x, y, 0}, rng() % 8 != 0));
        }
        const uint32_t elapsed = rng() % 100;
        const bool changedA = a.Step(elapsed, vehicles);
        std::shuffle(vehicles.begin(), vehicles.end(), rng);
        vehicles.push_back(vehicles.front());
        const bool changedB = b.Step(elapsed, vehicles);
        CHECK(changedA == changedB);
        const auto bytes = Encode(a);
        CHECK(Encode(b) == bytes);
        Ctf::Snapshot decoded;
        CHECK(Ctf::DecodeSnapshot(config, bytes.data(), bytes.size(), &decoded));
        Bytes roundTrip;
        CHECK(Ctf::EncodeSnapshot(config, decoded, &roundTrip) && roundTrip == bytes);
    }
}
} // namespace

int main()
{
    const std::vector<std::pair<const char *, std::function<void()>>> tests{
        {"config, atomic start and reset", TestConfigAndStart},
        {"both teams capture and terminal victory", TestCaptureBothTeamsAndFinish},
        {"vehicle binding, death, beam and ownership loss", TestVehicleBindingAndCarrierLoss},
        {"own flag policy and ordered contact phases", TestOwnFlagReturnCapturePhases},
        {"friendly return priority and dropped enemy pickup", TestDroppedFriendlyPriorityAndEnemyPickup},
        {"inclusive XYZ contacts and extreme finite coordinates", TestContactBoundsAndExtremeCoordinates},
        {"contact ID ties, duplicate IDs and atomic invalid frames", TestDeterministicTiesAndRejectedFrames},
        {"atomic snapshots, serial wrap and rollback rejection", TestSnapshotValidationAndSerialOrdering},
        {"wire codec, truncation, version and malformed state", TestCodecAndMalformedPackets},
        {"maximum counters and local serial wrap", TestCounterLimitsAndLocalSerialWrap},
        {"1000-frame deterministic permutation trace", TestSeededPermutationTrace},
    };
    try
    {
        for (const auto &test : tests)
        {
            test.second();
            std::cout << "PASS " << test.first << '\n';
        }
    }
    catch (const std::exception &error)
    {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
    std::cout << "PASS " << tests.size() << " test groups; " << checks << " checks\n";
    return 0;
}
