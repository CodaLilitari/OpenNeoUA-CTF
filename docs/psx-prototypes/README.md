# PlayStation prototype research for OpenNeoUA CTF

This directory maintains the OpenNeoUA CTF fork's original research into the
unreleased *Urban Assault* PlayStation adaptation. The research was prepared on
**8 September 2026** from the retained prototype collection and earlier local
audits. It is documentation for the full game fork. No Metropolis Dawn wiki
publication is claimed.

Start with [Urban Assault (PlayStation prototypes)](article.md) for the article.
The [public evidence edition](PUBLIC_EVIDENCE.md) supplies methods, build and
tool identities, exact controller inputs, three captioned CTF captures, and the
boundary between observed behaviour and compiled-code interpretation. The
[build inventory](PSX_BUILD_FAMILY.csv) has 44 physical disc-image records,
16 catalogue dates and 13 distinct logical program/data groups.

> **December 2026:** most of what this edition leaves open is answered. All thirteen
> builds were decompiled and two of them run natively. The rules of Capture the Flag, the
> build in which the mode became playable and the origin of its arenas are in
> [OpenUrbanAssaultPSX](https://github.com/CodaLilitari/OpenUrbanAssaultPSX), and in short
> in [docs/psx-ctf.md](../psx-ctf.md). The September text below is unchanged.

## Historical findings and the current engine work

The May 14, 1999 prototype reaches CTF gameplay, initializes objective state
and executes a CTF-only routine containing scoring code. A complete natural
pickup, carry, drop, return, capture and victory sequence remains unobserved.
The inspected routine's comparison against 10 is a candidate capture limit;
the experiment did not demonstrate a winning score. Details are in
[evidence E3](PUBLIC_EVIDENCE.md#e3-may-ctf-runtime-observation) and
[evidence E4](PUBLIC_EVIDENCE.md#e4-ctf-rule-evidence-and-limits).

The modern engine's [CTF development notes](../../ctf/README.md) describe an
original experimental rules module. At this edition's date it compiles with
the full engine and passes its independent tests, but is not connected to
playable gameplay or authoritative multiplayer. Its fixed bases, own-flag-home
requirement, configurable return timer and default score limit of 3 are modern
candidate choices. They must not be attributed to the historical prototype.
The PSX findings inform future design and experiments; they do not establish
recovered PSX source or complete rule fidelity.

## Existing community documentation

These sources precede or complement the new investigation. Links were checked
in the community survey on 8 September 2026.

| Source | Contribution and scope |
|---|---|
| [Metropolis Dawn: Urban Assault Interesting Facts](https://metropolisdawn.de/lexicon/entry/50-urban-assault-interesting-facts/) | Records the cancelled PlayStation port, its altered interface/gameplay and its development background. |
| [Hidden Palace: Climax lot](https://hiddenpalace.org/Climax_lot#Urban_Assault_(PlayStation)) | Preserves the dated disc catalogue and archival provenance. The physical catalogue records are not automatically distinct gameplay revisions. |
| [Hidden Palace: 16 June 1999 prototype](https://hiddenpalace.org/Urban_Assault_%28Jun_16%2C_1999_prototype%29) | Identifies the late European PlayStation prototype as 1.05. |
| [OGDB: MortyreR45's prototype report](https://ogdb.eu/index.php?articleid=1190&section=article) | The report dated 5 September 2026 describes selected boot, localisation and audio observations; it does not demonstrate CTF scoring. |
| [Hidden Palace: source-bearing August 1998 PC disc](https://hiddenpalace.org/Urban_Assault_%28Aug_17%2C_1998_prototype_with_source_code%29) | Catalogues the PC source-bearing archive. Its inclusion in the Climax lot does not make it PSX source. |

The Metropolis Dawn survey found two site-search results for PlayStation and
none for the exact phrase Capture the Flag. Its inspected 199-entry overview
contained no dedicated PlayStation/prototype/CTF title. This is a bounded
survey of visible entries and search results, not proof that no related
community documentation exists. This edition claims neither first discovery
of the prototypes nor first gameplay.

## Reading and extending the evidence

- [E1: build inventory](PUBLIC_EVIDENCE.md#e1-build-inventory)
- [E2: interface, assets and modes](PUBLIC_EVIDENCE.md#e2-interface-assets-and-modes)
- [E3: May CTF runtime observation](PUBLIC_EVIDENCE.md#e3-may-ctf-runtime-observation)
- [E4: CTF rule evidence and limits](PUBLIC_EVIDENCE.md#e4-ctf-rule-evidence-and-limits)
- [E5: June startup investigation](PUBLIC_EVIDENCE.md#e5-june-startup-investigation)
- [E6: PC and PSX source provenance](PUBLIC_EVIDENCE.md#e6-pc-and-psx-source-provenance)
- [E7: other mode leads](PUBLIC_EVIDENCE.md#e7-other-mode-leads)

For further observations, identify the exact build and tools, record the input
sequence and interventions, and distinguish direct gameplay results from code
findings and interpretation. A negative result should retain the scope of the
files, builds or execution paths examined. New modern engine behaviour belongs
in the development notes until historical evidence independently supports it.

## Provenance, integrity and citation

[SOURCE_PROVENANCE.json](SOURCE_PROVENANCE.json) identifies the verified
prepared publication package and records which payloads were copied without
changes. The article, CSV and exactly three PNGs remain byte-identical to
that package. The evidence edition's introductory and citation/status prose
was adapted for repository hosting; its research findings are unchanged.

Game binaries, raw disc images, original source bodies, RAM dumps, disassembly
listings, private acquisition paths and account/session data are excluded. The
three historical game images illustrate the documented observations. Their
presence does not claim an open licence for the underlying artwork or code.

From the repository root, verify the exact documentation file set, SHA-256
values, local links/anchors, PNG identities/dimensions and inventory counts:

```sh
python docs/psx-prototypes/verify.py
```

The verifier uses only the Python standard library. After an intentional
documentation change, use `--refresh-manifest` and review the resulting
checksum diff; it will still reject changes to the preserved source payloads.
[SHA256SUMS.txt](SHA256SUMS.txt) covers every documentation file except itself.
It detects accidental changes; it is not a signature or independent
authentication of the historical material.

When citing the article or evidence, use the GitHub **Copy permalink** action
to cite the commit examined. The descriptive citation is **“Urban Assault
PlayStation prototypes: public evidence edition.” OpenNeoUA-CTF repository,
original research, 8 September 2026.** Add the published permalink and commit
ID. Publication is established by an accessible repository revision, not by
the presence of this local documentation directory.
