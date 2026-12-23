# Urban Assault (PlayStation prototypes)

*Urban Assault* received an unreleased PlayStation adaptation developed at Climax. The surviving discs document a substantial console version, with its own front end, controller prompts, cockpit interface and selectable arena modes. Hidden Palace preserves the discs as part of the Climax lot and identifies the late European prototype as version 1.05. The available evidence does not establish a precise cancellation date or reason. [Hidden Palace: Climax lot](https://hiddenpalace.org/Climax_lot#Urban_Assault_(PlayStation)), [16 June 1999 prototype](https://hiddenpalace.org/Urban_Assault_%28Jun_16%2C_1999_prototype%29).

## Existing community documentation

Metropolis Dawn already records the cancelled port and its development background in [Urban Assault Interesting Facts](https://metropolisdawn.de/lexicon/entry/50-urban-assault-interesting-facts/). Hidden Palace's catalogue supplies disc provenance and dated prototype records. A [5 September 2026 OGDB report by MortyreR45](https://ogdb.eu/index.php?articleid=1190&section=article) also describes selected boot, localisation and audio observations. These are prior community contributions. The build comparison and CTF investigation below add newly documented primary research; they do not claim first discovery of the prototypes or first gameplay.

## Surviving build family

The documented collection contains **44 physical disc images across 16 catalogue dates**, from 18 December 1998 to 16 June 1999. Comparing every extracted file by path, size and SHA-256 reduces those images to **13 distinct logical program/data builds**. Different disc images can therefore preserve the same executable and game assets while differing in mastering information, unused areas or audio sectors. The count of 44 should not be presented as 44 different gameplay revisions. [Evidence E1](PUBLIC_EVIDENCE.md#e1-build-inventory).

| Catalogue date or dates | Label or stage | Distinct logical builds |
|---|---|---:|
| 18 December 1998 | Dated prototype | 1 |
| 17 February 1999 | Milestone 6.5 | 1 |
| 11 March 1999 | Test Build | 1 |
| 12 March 1999 | Milestone 7 | 1 |
| 31 March 1999 | Milestone 8 | 1 |
| 7 May 1999 | Pre-Alpha | 1 |
| 14 May 1999 | Dated prototype | 1 |
| 18 May 1999 | 1.01 Alpha Update 1 | 1 |
| 20, 21 and 24 May 1999 | 1.02 | 1 shared build |
| 27 and 28 May 1999 | 1.03 | 1 shared build |
| 7 June 1999 | 1.04 and 1.04A | 2 |
| 15 and 16 June 1999 | 1.05 | 1 shared build |

The separate 1.04A disc on 7 June is a real program/data variant. Conversely, all four 16 June discs and both 15 June discs contain the same 172 logical files. Their physical images remain distinct preservation objects; identical game files do not establish identical audio mastering. [Evidence E1](PUBLIC_EVIDENCE.md#e1-build-inventory).

## Console presentation

The prototypes replace the PC window interface with full-screen menus, illustrated backgrounds and PlayStation button prompts. The principal menu leads to a selector for **Campaign, Deathmatch and Capture the Flag**. Five language choices are shown: English, Italian, Spanish, German and French. Their presence does not mean that all five translations were complete: the May build contains loose language databases with visibly provisional and placeholder text. [Evidence E2](PUBLIC_EVIDENCE.md#e2-interface-assets-and-modes).

The early prototypes already display a console cockpit with aiming marks, a vertical status meter and a lower bank of displays. Briefing and loading screens, indexed graphics and PlayStation video streams supply further evidence of the console adaptation. Between representative builds, the game moves from loose unit models to packed model containers and adds a Climax logo movie. Many model and roster names are familiar from the PC material; a name in a list or a vehicle pictured in briefing artwork does not establish a PlayStation-exclusive playable unit. [Evidence E2](PUBLIC_EVIDENCE.md#e2-interface-assets-and-modes).

## Game modes

Campaign, Deathmatch and Capture the Flag are visible in the December 1998 mode selector. March 1999 executable strings also name Deathmatch and Capture the Flag. These observations establish that the modes were represented in the program and interface; they do not by themselves establish complete match rules. [Evidence E2](PUBLIC_EVIDENCE.md#e2-interface-assets-and-modes).

A documented emulator investigation on **8 September 2026** advanced the **14 May 1999** build through its Capture the Flag selector and arena setup into cockpit gameplay. The selected arena was **FRIED RICH II**, with **GHORKOV**, **SMALL** and **EASY** displayed in setup. A separate Deathmatch control reached gameplay in the same arena. The two runs held different internal mode values: 2 for CTF and 1 for Deathmatch. [Evidence E3](PUBLIC_EVIDENCE.md#e3-may-ctf-runtime-observation).

An interpreter run then confirmed execution of a routine called specifically when the mode value is 2. It recorded **622 calls** to that routine during the bounded run. Static analysis of the retained executable and gameplay overlay identifies objective records, an attached-entity field, ownership and map-cell comparisons, a score increment and a comparison against **10**. This supports functioning CTF-specific program logic beyond a menu label. It does not establish a completed flag capture: no natural pickup, delivery, score increment or victory transition was observed. [Evidence E3](PUBLIC_EVIDENCE.md#e3-may-ctf-runtime-observation), [Evidence E4](PUBLIC_EVIDENCE.md#e4-ctf-rule-evidence-and-limits).

The inspected delivery comparison uses the carrier's current cell and a same-owner entity from another table. That table may represent faction Host Stations, but its exact meaning remains under investigation. The inspected scoring routine contains no explicit requirement that the capturing faction's own flag be at home; such a prerequisite could still exist elsewhere. The observed stored-position and attached-position rendering paths do not establish a dropped-flag timer. The constant 10 is a candidate capture limit from compiled code, not a demonstrated match-winning score. [Evidence E4](PUBLIC_EVIDENCE.md#e4-ctf-rule-evidence-and-limits).

Map and briefing labels such as **Beam Gate**, **Key Sector**, **CHECKER** and **DMADNESS** should be documented as mission objectives or map names unless separate rules are demonstrated. Likewise, the PSX Deathmatch label alone does not prove a kill-count mode: contemporary PC help already used “Death Match” for multiplayer warfare ending with the last surviving faction. [Evidence E7](PUBLIC_EVIDENCE.md#e7-other-mode-leads).

## Late-build startup behaviour

The June 1.05 build has a game-owned check of memory-card sector-zero data. Recorded blank-card tests reach a deliberate failure path inside the game. Later diagnostic runs used a derived card record and a separately documented memory-state intervention to pass the subsequent startup sequence and reach menus, briefings and gameplay. Those results explain the earlier single-colour startup observations more precisely than an assumed BIOS boot failure. They do **not** establish an authentic, unmodified way to enter the late prototype. The historical card contents and expected hardware/event sequence remain unresolved. [Evidence E5](PUBLIC_EVIDENCE.md#e5-june-startup-investigation).

The May CTF trials did not use the derived June card or its memory-state intervention. They ran from the retained disc image with fresh emulator card files and no guest-memory patches. [Evidence E3](PUBLIC_EVIDENCE.md#e3-may-ctf-runtime-observation).

## What source code survives?

The archive titled **“Urban Assault (Aug 17, 1998 prototype with source code)”** is explicitly catalogued as **PC**. Its presence in the Climax lot must not be mistaken for recovered PlayStation source. [Hidden Palace: source-bearing PC disc](https://hiddenpalace.org/Urban_Assault_%28Aug_17%2C_1998_prototype_with_source_code%29).

The disc's own documentation describes a final PC dataset and a Visual SourceSafe mirror of the final build. A retained audit recovered a 651-file latest Urban Assault source tree, alongside PC/Amiga development material. Its mastering metadata and component dates also show why the catalogue's August date should not be assigned to every file. No original PSX gameplay source tree was identified in the examined material. [Evidence E6](PUBLIC_EVIDENCE.md#e6-pc-and-psx-source-provenance).

The PlayStation executables retain diagnostic strings naming C files. Those strings identify development components; they are not the source files themselves. Similarly, `OVER1.TXT` and `OVER2.TXT` are compiled MIPS overlays despite their text-like filenames. The CTF findings above come from observing and analysing compiled prototype code, not from a recovered original CTF source project. [Evidence E6](PUBLIC_EVIDENCE.md#e6-pc-and-psx-source-provenance).

## Open research questions

- Can natural flag pickup, carrying, delivery, return and victory be reproduced with a complete input and execution trace?
- Which entities can carry objectives, and what happens when a carrier dies or the player changes units?
- Does CTF require the player's own objective to be at home, and is there any dropped-objective return timer?
- Is delivery tied to a movable Host Station, and how does the score threshold lead to the result screen?
- Do the other logical builds change CTF or Deathmatch rules?
- What authentic card and event sequence did June 1.05 expect?
- Does an original PlayStation source backup or a complete port-team credit record survive elsewhere?
- Which contemporary document establishes the cancellation decision and its reason?

The accompanying public evidence edition records build identities, reproducible methods and the distinction between directly observed behaviour, compiled-code evidence and unresolved interpretation. This article describes the prototype evidence; it does not claim that a modern engine reimplementation reproduces the complete original PSX rules.
