# Urban Assault PlayStation prototypes: public evidence edition

**Research date: 8 September 2026.** This is original primary research maintained with the OpenNeoUA CTF fork. It is the evidence behind this repository's [prototype article](article.md), rather than independent corroboration of that article or a statement endorsed by a community wiki. It documents retained prototype observations and a limited compiled-code investigation; the historical game authors' exact design intent remains a separate question.

This edition contains identifying metadata, original analysis, a 44-row build inventory and three selected emulator framebuffer images. It does not include game executables, disc images, source-code bodies, memory dumps or disassembly listings.

## E1 Build inventory

[Hidden Palace's Climax catalogue](https://hiddenpalace.org/Climax_lot#Urban_Assault_(PlayStation)) identifies the unreleased PlayStation port as Climax work and lists its surviving dated discs. The retained inventory has **44 physical disc-image records across 16 catalogue dates**, from 18 December 1998 through 16 June 1999. Every record's extracted file paths, lengths and SHA-256 values were compared in the earlier preservation audit. Those file lists form **13 distinct logical program/data groups**. The grouping and record counts were checked again for this edition. The catalogue pages were consulted on 8 September 2026.

The accompanying [PSX_BUILD_FAMILY.csv](PSX_BUILD_FAMILY.csv) records the date, variant, disc label, public catalogue page, logical group, logical file count, executable SHA-256 and logical file-manifest SHA-256 for each physical record. It contains no download payload or private acquisition path. Its SHA-256 is `a867236c31a05e2cb5b3393fb72012cf230fafccfed1fd591d574f8c8c72b84e`.

“Logical group” means equal extracted path/size/file-hash lists. It does not mean equal raw sectors or identical CD-audio mastering. Significant examples are:

- The 20, 21 and 24 May records share one logical 1.02 build.
- The 27 and 28 May records share one logical 1.03 build.
- The 7 June family contains separate 1.04 and 1.04A builds.
- Both 15 June discs and all four 16 June discs share one 172-file logical 1.05 build.

The 44 physical images should therefore remain separate preservation records, while code and asset comparisons can use the 13 logical groups.

## E2 Interface, assets and modes

The earlier retained visual audit, last corrected on 31 August 2026, combines dated emulator framebuffer captures with decoded files from representative December, March, May and June prototypes. This documentation edition re-examined that audit and the selected May images; it did not rerun the full broad visual investigation. The visual-audit report SHA-256 is `ca3dae885e2bfd1914f39f76171d60c75be87cef08bf6623d4d0547c7a31e134`.

The directly recorded December 18 selector presents Campaign, Deathmatch and Capture the Flag. The representative captures show full-screen menus, PlayStation button glyphs and a console cockpit with aiming marks, a vertical status meter and lower displays. The March and May language selectors offer English, Italian, Spanish, German and French. Decoded May language files include visibly provisional text, so the five choices do not demonstrate five finished translations.

File inventories document loose December `UNITMODL/*.PSW` models, later `UNIT.BIN` packs, PlayStation STR videos and the addition of `CLIMLOGO.STR` by May. `LISTS/VEHICLE.TXT` contains a stable set of 53 non-empty names in the representative builds. Names in that list and units pictured in briefing artwork remain distinct from vehicles confirmed controllable in gameplay; no PSX-exclusive playable unit was established by those lists alone.

As additional mode-name corroboration, the March 12 executable contains `DeathMatch` at file offset `0x3e164` and `Capture_The_Flag` at `0x3e170`. Its SHA-256 is `53c40bb8ad160df689d89df69af102e986719e7138df90779e9197ae14856e70`. These are compiled string observations, not a demonstration of the March modes' complete rules. The article does not attribute unidentified public-video footage to one of these dated discs.

## E3 May CTF runtime observation

### Build and tool identities

The CTF experiment used the unlettered **14 May 1999** prototype, logical group **PSX-L07**. Its public catalogue record is [Urban Assault, 14 May 1999](https://hiddenpalace.org/Urban_Assault_%28May_14%2C_1999_prototype%29). These identities distinguish the tested bytes from an unspecified build with the same title:

| Item | SHA-256 |
|---|---|
| Raw May disc BIN, 397,549,152 bytes | `d82714d6e1b91a546a2cbac861d1d1e8646f4727df4c76ad068f4235ef1cd323` |
| May CUE, 307 bytes | `79656f6b88e5a32ddce379fb4d3516a83c542b47bfb4cea43cab32cb7e9221c6` |
| May `PSX.EXE`, 579,584 bytes | `28d4be27af2037d8ba9e72fda4577b56e18435ba86ee3d8e5184b733820b2fa2` |
| May gameplay overlay `OVER1.TXT` | `fb9aad820004f5203e9f3b8113f94d902e84deb57cfe6be45ba143dea2f0ce95` |
| May frontend overlay `OVER2.TXT` | `3a1cb09dc0ae6499a6427b90d467cce0890122dabaf69402460e3e4a63d6d3ea` |
| PCSX-Redux executable, 12,244,992 bytes | `9b56ae5797b2e0c2dadcfedc55c8e06217ad4120262afb00ee067ceaa35eebe2` |
| OpenBIOS, 524,288 bytes | `bba25cc95ee26bc7136f1ed7c71621672e9edbd78fe736749d339b0f6ce772b8` |

The `.TXT` overlay suffixes do not indicate text source files: both are compiled MIPS program overlays. The frontend and gameplay overlays occupy the same virtual base, `0x800bdca8`, at different times; an address must be interpreted with the correct overlay's bytes.

### Method and exact inputs

Four bounded trials ran on 8 September 2026 with the retained emulator and disc image. Each started with a fresh portable emulator configuration and fresh card files. The emulator used OpenBIOS and an automated controller schedule, counted from cold boot by VSync events. No save-state load, disc modification, derived June access card or guest-memory patch was used. Framebuffers and selected runtime values were recorded during execution. The interpreter trial also counted two execution-breakpoint addresses.

The emulator ran without its graphical interface. Network-facing web and GDB services and PC drive access were disabled. These details describe the experiment's setup; the evidence does not depend on a claim about another machine's emulator behaviour.

| Trial | Core | Final VSync bound | Observed endpoint |
|---|---|---:|---|
| CTF navigation and gameplay | Dynarec | 10,000 | CTF setup and loaded cockpit gameplay |
| Deathmatch control | Dynarec | 9,500 | Different mode setup; same default arena reaches cockpit gameplay |
| Campaign control | Dynarec | 9,500 | Campaign map/briefing/loading; ended on a black movie-format frame, without reproduced gameplay |
| CTF execution confirmation | Interpreter | 9,200 | CTF gameplay; changed viewpoint after Right inputs; targeted execution counters recorded |

All four trials exited with code 0 without a timeout. Campaign is explicitly an incomplete gameplay control. Earlier campaign observations are not substituted for the result of this trial.

CTF and Deathmatch use this common schedule. Each button is held for **6 VSyncs**, then released:

| Button | VSyncs at which press begins |
|---|---|
| Start | 3500, 6500 |
| Cross | 4500, 4750, 5000, 5500, 6000 |
| Down, CTF only | 4820, 4900 |
| Down, Deathmatch only | 4820 |
| Right, interpreter CTF and Deathmatch control only | 8200, 8300, 8400 |

The Campaign control uses the Cross schedule, Start at 3500, no Down inputs and the Right schedule. It omits Start at 6500. All unlisted buttons remain released. VSync counts are scheduling coordinates, not interchangeable with wall-clock seconds or guaranteed identical game states across different emulator configurations.

An initial interpreter invocation failed before emulator launch because its breakpoint values were parsed as signed integers. The successful invocation used unsigned 32-bit values. This pre-launch correction did not modify the prototype or any emulated state.

### Three selected visual observations

All three images below come from the first, dynarec CTF trial using the exact May BIN identified above. They are **512 × 240** native framebuffer pixels. The recorded little-endian 16-bit BGR555 colour channels were expanded to 8-bit RGB and encoded as PNG. There was no crop, enlargement, aspect correction, compositing or added annotation. These are game framebuffer images, not desktop screenshots. The images were inspected again while preparing this edition.

#### Figure 1: CTF selected, VSync 4950

![Capture the Flag selected in the May 14 prototype mode menu](frame_4950.png)

**Caption:** The 14 May 1999 prototype's three-mode selector, with Capture the Flag highlighted after two Down inputs. Campaign and Deathmatch are also visible. Captured on 8 September 2026.

PNG: `frame_4950.png`, 93,608 bytes. SHA-256: `8ff8f8ec08fa08d39041fc4a371090c0c96420322face225c42f0b95a7e35a10`.

Recorded source framebuffer SHA-256: `2870a8a3220fb8b12988f0d1f71115f4b49694c28870ae48c58029e11d58fd6b`.

#### Figure 2: CTF arena setup, VSync 5250

![Capture the Flag arena setup for Fried Rich II](frame_5250.png)

**Caption:** Capture the Flag arena setup in the same continuous run, displaying FRIED RICH II, GHORKOV, SMALL and EASY. Captured on 8 September 2026.

PNG: `frame_5250.png`, 86,124 bytes. SHA-256: `0c6c08987f13c7422d71a3ad773b6b89e45604572480833a4c1ac6b5469c7833`.

Recorded source framebuffer SHA-256: `e1f9801d9385ef45308dbfe3b9045afeaeb80c7a745c1d0c238e4be1b7ef426a`.

#### Figure 3: loaded CTF gameplay, VSync 8000

![Loaded cockpit gameplay in the May 14 CTF run with both displayed scores at zero](frame_8000.png)

**Caption:** Cockpit gameplay reached from the CTF setup in the same continuous run. The Resistance and Ghorkovs both display a score of zero. This image demonstrates loaded gameplay, not a flag pickup or capture. Captured on 8 September 2026.

PNG: `frame_8000.png`, 87,587 bytes. SHA-256: `6e1355c9a86c124c3b673bef35e338f7f7addde796493e9e6fa4f0a3fa981508`.

Recorded source framebuffer SHA-256: `c1c720f377ff63573e9f4d204441e0843eea2c6e177ad7a96dea6919ff87a54a`.

### Direct runtime findings and the 622-hit scope

The observed final mode byte at `0x800a6424` was **2 for both CTF trials**, **1 for Deathmatch**, and **0 for Campaign**. The CTF and Deathmatch controls selected the same arena index, 10, while holding different mode values. That comparison links the visible selection to distinct runtime mode state.

In the main executable, the instruction at `0x80061860` calls gameplay-overlay routine `0x800e5b44` when the mode byte equals 2. During the interpreter CTF trial, both breakpoint counters reached **622**. The first hits occurred at VSync **7770**; the target's recorded return address was `0x80061868`, consistent with that call site.

The probe retained only **32 full breakpoint records in total**. Another **1,212 records** were omitted by the configured recording cap while the per-address counters continued. Thus the result is 622 counted executions at each of two addresses, with a bounded sample of full records. It is not an exhaustive retained trace, not evidence that the scoring branch fired, and not 622 flag captures.

The CTF runtime initialized two of four 8-byte objective records. The corresponding owner/colour-code candidates were 1 and 6, and both attached-entity indices were −1 in the final observation. The two remaining slots were unused. All four objective slots were unused in the Deathmatch control. Four available records do not establish four human players or a four-team rule.

## E4 CTF rule evidence and limits

The following are findings from examining the compiled May code, rather than direct observations of a player completing the indicated actions:

| Finding | Evidence and interpretation boundary |
|---|---|
| Stored and attached objective positions | Renderer paths use an indexed entity's position when attached and a stored map cell otherwise. This establishes two position sources, not a timed dropped-flag state. |
| Delivery condition candidate | The inspected routine compares a carrier's owner and packed cell coordinates with those of an entity obtained through a second table. The table is a candidate faction/Host Station structure; its exact meaning remains unconfirmed. |
| Score change and limit candidate | A branch in the inspected routine clears attachment, conditionally increments an owner-indexed score, then compares it against 10 and writes an end-state candidate byte. No score change or victory transition was observed. |
| Own-objective rule | No explicit own-flag-at-home check occurs in this inspected scoring routine. A prerequisite in another path remains possible. |
| Return position | The inspected instructions have no direct write to the stored cell, but helper `0x8010dbc4` remains untraced and could have side effects. Preservation of the original cell across the complete operation is not established. |

Owner mismatch advances the inner candidate-entity loop. A packed-cell mismatch advances the outer objective loop through `0x800e5d38`. This distinction matters when reconstructing the delivery test; it does not resolve what all surrounding structures were called in the original source.

The supported historical conclusion is: **the May 14 prototype reaches CTF gameplay, initializes objective state and executes a CTF-only routine containing objective and scoring code.** A complete natural pickup, carry, drop, return, capture and victory cycle remains unobserved. Vehicle eligibility, player possession changes, carrier death, friendly returns and an automatic return timer remain open questions. The routine's constant 10 is a historically grounded candidate capture limit, not a demonstrated match-winning score.

## E5 June startup investigation

The late 1.05 investigation is separate from the May CTF trials. Its retained static and runtime controls establish that the June executable boots and reads memory-card sector-zero records, then enters a deliberate game-owned failure path with ordinary blank cards. The tested executable SHA-256 is `ea9def3942ba20077d4c06591dc3acdb85d7641e47d728eeb653267947bae767`, the shared June 15/16 program in logical group PSX-L13.

Subsequent diagnostic runs used a derived card record accepted by the game's validation and a separate guarded change to a post-validation state. They reached the intro, frontend, campaign briefings and in-engine presentation. Continuous controls reached both the initially available training route and a route enabled by a compiled L1+R1 unlock. This establishes program behaviour under those disclosed interventions. It does not establish that a genuine developer access card was recovered or that June 1.05 is playable without intervention.

The game-owned card check explains the observed initial single-colour failure more precisely than an assumed BIOS boot failure. The authentic card contents and expected hardware/event sequence remain unresolved. Those June conclusions derive from the retained August investigation, reviewed for this edition; the June trial was not rerun on 8 September. The May CTF trials used neither the derived card nor the state intervention.

## E6 PC and PSX source provenance

The [archive catalogued as the August 17 prototype with source code](https://hiddenpalace.org/Urban_Assault_%28Aug_17%2C_1998_prototype_with_source_code%29) is identified as **PC** by its preservation record. Its own README describes final RTM data, a final-build Visual SourceSafe mirror and Amiga development material. The README SHA-256 is `70d80f0c7c224f3eb9e68e6e2c5f6f8d5e52cacafdf8a96821a8d8a586312a8e`.

A retained audit exported a 651-file latest Urban Assault tree, totalling 8,877,949 bytes. That is PC/Amiga provenance, not recovered PlayStation CTF source. The PSX executables contain diagnostic strings naming C files, but those strings are not the source files themselves. The CTF investigation in this edition analyses executable behaviour and compiled overlays.

No original PSX gameplay source tree was identified in the examined corpus. Earlier searches covered the logical filesystems and residual disc regions, including 168 nominal PSX audio tracks across all 44 physical images. The audio-stage scope was 5,118,490,608 bytes and produced no validated source/archive signature. This is a bounded negative result; it does not prove that no private backup, encrypted data or unrecognised format exists elsewhere.

## E7 Other mode leads

The retained PSX briefing-image decode supplies map labels including CHECKER and DMADNESS. The campaign-entry investigation reaches briefings labelled Beam Gate and Key Sector. These are map names or mission-objective labels unless a distinct ruleset is demonstrated; they do not by themselves establish additional selectable game modes.

A bounded 8 September scan examined representative PSX program/localisation/briefing material, 594 text files from the latest recovered PC source tree, and selected April/July/August PC executable, help and level files. The April PC help calls ordinary multiplayer “Death Match,” describes distinct player factions and ends the contest with the surviving faction. The recovered PC network code independently tests for the last living Host Station. Consequently the PSX Deathmatch name alone does not establish a frag-count mode or prove that it differs from the PC's survival rule.

The same PC source declares a Stoudson Wave type, but its effect-dispatch case has an unfinished-handler comment and no effect call, while the Bomb case calls an implemented handler. All examined special-item entries in the representative April, July and August level sets use bomb type 1, with respectively 11, 19 and 19 entries; none uses wave type 2. This makes Wave an unfinished PC mechanic lead, not an implemented hidden mode or evidence of a PSX wave mode. No additional CTF, cooperative, survival, domination or king-of-the-hill implementation was identified in that bounded PC scan; unexamined historical revisions remain outside that negative result.

## Citation and scope

Suggested descriptive citation: **“Urban Assault PlayStation prototypes: public evidence edition.” OpenNeoUA-CTF repository, original research, 8 September 2026.** Cite the published GitHub permalink for this file at the commit examined, and include that commit ID when recording a result. A branch URL can change; the repository's **Copy permalink** action provides an immutable revision reference after publication. A local checkout alone does not establish public availability. The public catalogue links establish archival context; the new CTF claims are findings of the experiment documented here.

The three selected images are historical game illustrations from the specified prototype. Their inclusion makes no claim that the underlying game artwork or code has an open licence. All prototype payloads and raw runtime artifacts remain outside this edition. This repository edition does not claim a Metropolis Dawn wiki publication. [Source provenance](SOURCE_PROVENANCE.json) records the original prepared package and the repository adaptation; [checksums](SHA256SUMS.txt) cover this directory's documentation files.
