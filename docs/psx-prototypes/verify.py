#!/usr/bin/env python3
"""Verify the exact PSX documentation edition using the Python standard library."""

import argparse
import csv
import hashlib
import json
from pathlib import Path
import re
import struct
import sys
from urllib.parse import unquote, urlsplit


ROOT = Path(__file__).resolve().parent
REPOSITORY = ROOT.parent.parent
MANIFEST = ROOT / "SHA256SUMS.txt"
EXPECTED_FILES = {
    "README.md", "article.md", "PUBLIC_EVIDENCE.md", "PSX_BUILD_FAMILY.csv",
    "frame_4950.png", "frame_5250.png", "frame_8000.png",
    "SOURCE_PROVENANCE.json", "verify.py", "SHA256SUMS.txt",
}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def heading_anchors(path):
    result = set()
    counts = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        match = re.match(r"^#{1,6}\s+(.+?)\s*#*\s*$", line)
        if not match:
            continue
        heading = re.sub(r"<[^>]*>", "", match.group(1)).lower()
        base = re.sub(r"[^\w\- ]", "", heading).replace(" ", "-")
        count = counts.get(base, 0)
        result.add(base if count == 0 else f"{base}-{count}")
        counts[base] = count + 1
    return result


def check_links():
    checked = 0
    for path in sorted(ROOT.glob("*.md")):
        body = path.read_text(encoding="utf-8")
        for match in re.finditer(r"!?\[[^\]]*\]\(([^)]+)\)", body):
            target = match.group(1).strip().strip("<>")
            parsed = urlsplit(target)
            if parsed.scheme or parsed.netloc:
                continue
            destination = (path.parent / unquote(parsed.path)).resolve()
            require(destination.is_relative_to(REPOSITORY),
                    f"Link leaves repository: {path.name}: {target}")
            require(destination.is_file(),
                    f"Missing link target: {path.name}: {target}")
            if parsed.fragment:
                require(destination.suffix == ".md",
                        f"Unsupported local anchor: {target}")
                require(unquote(parsed.fragment) in heading_anchors(destination),
                        f"Missing heading anchor: {path.name}: {target}")
            checked += 1
    return checked


def check_preserved_payloads():
    provenance = json.loads((ROOT / "SOURCE_PROVENANCE.json").read_text(encoding="utf-8"))
    expected_preserved = {
        "article.md", "PSX_BUILD_FAMILY.csv", "frame_4950.png",
        "frame_5250.png", "frame_8000.png",
    }
    preserved = provenance["preserved_payloads"]
    require(set(preserved) == expected_preserved, "Preserved payload list changed")
    for name, digest in preserved.items():
        require(sha256(ROOT / name) == digest,
                f"Preserved source payload changed: {name}")

    images = sorted(ROOT.glob("*.png"))
    require({path.name for path in images} == {
        "frame_4950.png", "frame_5250.png", "frame_8000.png"
    }, "Image set must contain exactly the three selected captures")
    for path in images:
        data = path.read_bytes()
        require(data[:8] == b"\x89PNG\r\n\x1a\n" and data[12:16] == b"IHDR",
                f"Invalid PNG header: {path.name}")
        require(struct.unpack(">II", data[16:24]) == (512, 240),
                f"Unexpected framebuffer dimensions: {path.name}")

    with (ROOT / "PSX_BUILD_FAMILY.csv").open(encoding="utf-8-sig", newline="") as handle:
        rows = list(csv.DictReader(handle))
    require(len(rows) == 44, "Expected 44 physical disc-image records")
    require(len({row["build_date"] for row in rows}) == 16,
            "Expected 16 catalogue dates")
    require(len({row["logical_group_id"] for row in rows}) == 13,
            "Expected 13 logical program/data groups")
    for row in rows:
        require(row["hidden_palace_page"].startswith("https://hiddenpalace.org/Urban_Assault_"),
                "Unexpected inventory catalogue URL")
        for field in ("logical_executable_sha256", "logical_manifest_sha256"):
            require(re.fullmatch(r"[0-9a-f]{64}", row[field]),
                    f"Invalid inventory digest: {field}")
    return len(preserved), len(images), len(rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--refresh-manifest", action="store_true",
                        help="Regenerate checksums after intentional documentation edits")
    args = parser.parse_args()
    actual = {path.relative_to(ROOT).as_posix()
              for path in ROOT.rglob("*") if path.is_file()}
    allowed = EXPECTED_FILES - {"SHA256SUMS.txt"}
    require(actual - {"SHA256SUMS.txt"} == allowed,
            f"Unexpected or missing documentation files: {sorted(actual ^ EXPECTED_FILES)}")
    preserved, images, records = check_preserved_payloads()
    # The index refers to the checksum file even during its first creation.
    if args.refresh_manifest and not MANIFEST.exists():
        MANIFEST.write_text("", encoding="utf-8", newline="\n")
    links = check_links()
    if args.refresh_manifest:
        MANIFEST.write_text("".join(f"{sha256(ROOT / name)}  {name}\n"
                                    for name in sorted(allowed)),
                            encoding="utf-8", newline="\n")
    require(MANIFEST.is_file(), "Missing SHA256SUMS.txt")
    entries = {}
    for line in MANIFEST.read_text(encoding="utf-8").splitlines():
        match = re.fullmatch(r"([0-9a-f]{64})  (.+)", line)
        require(match is not None, "Malformed checksum line")
        digest, name = match.groups()
        require(name not in entries, f"Duplicate checksum entry: {name}")
        entries[name] = digest
    require(set(entries) == allowed, "Checksum manifest does not match exact file set")
    for name, digest in entries.items():
        require(sha256(ROOT / name) == digest, f"Checksum mismatch: {name}")
    print(json.dumps({
        "status": "PASS", "documentation_files": len(EXPECTED_FILES),
        "checksummed_files": len(entries), "preserved_source_payloads": preserved,
        "local_links_and_anchors": links, "exact_pngs": images,
        "png_dimensions": [512, 240], "physical_records": records,
        "catalogue_dates": 16, "logical_groups": 13,
        "sha256_manifest": sha256(MANIFEST),
    }, indent=2))


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, KeyError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
