# Experimental CTF rules: tests and integration limits

> This is about the independent module, now in `Data/src/world/ctf_rules.*`. The game's own
> mode uses `Data/src/world/flagmatch.*`: [how that was checked](../docs/psx-ctf.md#how-it-was-checked).

Verified locally on 2026-09-08 against branch `ctf`, with baseline HEAD
`e9a3c7880f7a3a3689ab4fcfbb9a6b39b6a18014` and the uncommitted candidate files
listed below. This receipt covers the standalone C++14 rules module and codec.
It does not establish a playable game mode, working multiplayer, Windows
runtime behavior, or fidelity to the PSX prototype. These rules are original
experimental work; the default score limit of 3 is a configurable convenience.

## Reproducible normal build and test receipt

Environment: WSL, GNU C++ 15.2.0 (`Ubuntu 15.2.0-16ubuntu1`), CMake 4.2.3.
The following commands ran successfully inside WSL; the source directory is
the Windows checkout mounted at `/mnt/e`.

```sh
cmake -S '/mnt/e/OpenUA Standalone Package/OpenNeoUA-CTF/engine/tests' \
  -B /opt/openneoua-ctf-rules-test-20260908/cmake-build \
  -DCMAKE_BUILD_TYPE=Release
cmake --build /opt/openneoua-ctf-rules-test-20260908/cmake-build --parallel 2
ctest --test-dir /opt/openneoua-ctf-rules-test-20260908/cmake-build \
  --output-on-failure -V
```

Result: configuration and compilation exited 0; **1/1 CTest tests passed**.
The executable reported **11 test groups and 6,693 successful checks**, including
a deterministic 1,000-frame trace with permuted and duplicated vehicle inputs.
The test binary is a Linux executable, not the full Windows game.

The same sources separately compiled and passed with the following diagnostic
build. It emitted no compiler warnings or AddressSanitizer/UndefinedBehaviorSanitizer
diagnostics during the test run.

```sh
g++ -std=c++14 -Wall -Wextra -Wpedantic -Werror -O1 -g \
  -fsanitize=address,undefined -fno-omit-frame-pointer \
  '/mnt/e/OpenUA Standalone Package/OpenNeoUA-CTF/engine/src/world/ctf_rules.cpp' \
  '/mnt/e/OpenUA Standalone Package/OpenNeoUA-CTF/engine/tests/test_ctf_rules.cpp' \
  -o /tmp/openneoua-ctf-rules-tests
/tmp/openneoua-ctf-rules-tests
```

Coverage includes captures by both teams, score-limit termination, vehicle-bound
carrying, absence/ineligibility/observed ownership loss, drops and timer expiry,
friendly-return priority, own-flag-home requirements, ordered simultaneous
contacts, inclusive XYZ contact boundaries, extreme finite coordinates, duplicate
and conflicting IDs, atomic rejection of invalid frames and snapshots, serial
wrap/rollback, counter limits, all truncated wire lengths, excess bytes,
version/reserved-field/configuration mismatch, and malformed or nonfinite state.
The engine adapter still has to translate actual death/beam/possession events
into the supplied eligibility and identity inputs.

## Lifecycle and network review

Two extra local executable probes confirmed limits intentionally outside the
current API. These are **not prevented by the passing suite**:

| Scenario and observed result | Required integration contract |
| --- | --- |
| Start a match, steal a flag to produce snapshot serial 2, then start a fresh match with the same configuration. The delayed old packet decodes and `ApplySnapshot` accepts it because fresh serial is 1. Probe output: `delayed_previous_match_decoded=1 applied=1 carrier=19`. | The network envelope must carry and validate a unique match/session epoch before decoding or applying state. `Config::Fingerprint` and increasing serials cannot distinguish restarts. Clear queued packets and prediction on restart as additional hygiene, not as the sole defense. |
| Replace a carrier with a different vehicle represented by the same ID and owner, at its home base. The module treats it as the existing carrier and scores: `same_owner_same_id_replacement_score=1`. | Never reuse IDs within a match epoch, or supply/validate entity generation in the adapter and any future protocol. A missed destruction followed by same-ID reuse between sampled frames is otherwise indistinguishable. |
| Change the observed carrier owner to the opposing owner. The module drops the flag: `observed_changed_owner_drops=1`. | This only covers an ownership change visible in the supplied frame. Reusing a player/owner slot after departure, or changing away and back between samples, needs explicit roster/session generations and lifecycle events. |

Further contracts needed before networking or gameplay integration:

- Only the authenticated objective authority calls `Step`. Replicas apply
  authoritative snapshots; running both paths on a replica would advance local
  serials and interfere with authority ordering. The codec carries no sender,
  authority lease, authority generation, signature, or disconnect policy.
- The 32-bit FNV-1a fingerprint covers configured owners, bases, radius, return
  time, score limit and wire version. It is a compatibility checksum with
  possible collisions. It covers neither map geometry nor build, session or
  entity identity. Negotiate those separately; do not treat the checksum as
  authentication or a complete map/rules agreement.
- `ApplySnapshot` validates structural state and monotonic scores/serials.
  It cannot validate a carrier's live entity, owner, position or generation
  against the engine, and it deliberately allows missed score increments.
  The adapter must supply authoritative entity validation. Unsigned serial
  ordering rejects gaps of at least half the 32-bit range; an epoch/refresh
  procedure is needed when ordering cannot be established.
- Every authoritative frame must enumerate all relevant live vehicles from a
  stable point in engine update. An incomplete view drops an apparently absent
  carrier. Invalid input rejects the entire frame, including timer advancement;
  the current boolean result does not distinguish rejection from no change.
  Add adapter diagnostics rather than silently retrying malformed input forever.
- Contacts compare sampled XYZ positions with an inclusive radius. There is no
  swept collision, terrain/line-of-sight test, map bound, height normalization,
  teleport detection or movement plausibility test. A large position jump can
  skip a pickup or deliver a carried flag immediately. The adapter must define
  beam/teleport eligibility and clamp or return invalid world positions.
- Pauses, gameplay freeze and elapsed time are adapter responsibilities. The
  module caps one elapsed input at `INT32_MAX`; this prevents arithmetic
  overflow but does not infer the intended simulation clock.
- `Active()` remains true after Won/Aborted for presentation. Terminal states
  reject further steps and snapshots until `Start`; an authenticated authority
  handover therefore requires an explicit policy. There is no host migration,
  late-join negotiation, save/load or replay adapter.
- Host Station immunity, faction targeting/friendly fire, four-team behavior,
  bots, objective rendering and the engine's existing elimination/victory paths
  are not implemented or tested by this module.

The candidate API documents the epoch and ID-generation obligations in
`src/world/ctf_rules.h`. No protocol expansion or historical rule decisions were
made during this review.

## Branch and documentation claims

The inspected tracked source change adds `world/ctf_rules.cpp` to the full
engine's source list. It adds no gameplay call sites. `.gitignore` permits CTF
documentation and standalone tests while excluding test build directories.
`ctf/README.md` correctly labels the mode as unconnected, experimental, and
without gameplay, multiplayer, save/replay or historical-fidelity proof.

Including a file in CMake does not by itself prove a successful full-engine
build. Any claim that this revision compiled with the engine must cite the
separate full-game build receipt; this test receipt does not supply that proof.
The README's PSX evidence statements must remain grounded in the separate
prototype audit. They were not independently reverified by these C++ tests.

## Tested file hashes

SHA-256 of the candidate module and normal test target at this receipt:

```text
E22CD2F4A3547481772B875DF642F9D9502503602BB68E8B526D2BA25295FD33  src/world/ctf_rules.h
E4812CEE59233BC7C9ADE6947CD45EDE4CC09D555A440DCDBBFBE397244E0135  src/world/ctf_rules.cpp
39D3934009B51D2E8DDACC914D9D18EB8D35EF2AC50B1C6FDD5F9E39F9372E64  tests/test_ctf_rules.cpp
17E322DB68C1CABF854841A6992A263458E0E824F4BE6D886E6F006355CB42C8  tests/CMakeLists.txt
```
