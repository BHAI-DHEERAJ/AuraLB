#!/usr/bin/env python3
"""
Regenerates Sig/Offset.md from the two files that actually hold the values:

    src/SDK/OffsetProvider.hpp   DEFINE_FIELD(...) / DEFINE_INDEX_FIELD(...)
    src/SDK/SigManager.hpp       DEFINE_SIG(...)

Every commented out definition is listed separately as "disabled", so a value
that exists in the source but is not live is visible in the doc too. Run from
the repo root:

    python3 Sig/generate_offsets.py
"""

import datetime
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OFFSETS = ROOT / "src/SDK/OffsetProvider.hpp"
SIGS = ROOT / "src/SDK/SigManager.hpp"
OUT = ROOT / "Sig/Offset.md"

MACRO_RE = re.compile(r'^\s*(//)?\s*DEFINE_(INDEX_FIELD_TYPED|INDEX_FIELD|FIELD|SIG)\(')


def read_macro_args(line: str):
    """
    Returns (args, completed). The argument list can span lines and can contain
    nested parentheses such as the (uint8_t)0x38 cast, so the parentheses are
    balanced here instead of being cut at the first ')'.
    """
    start = line.index("(")
    depth, in_string, buffer = 0, False, ""
    for ch in line[start:]:
        if ch == '"':
            in_string = not in_string
            buffer += ch
        elif not in_string and ch == "(":
            depth += 1
            if depth > 1:
                buffer += ch
        elif not in_string and ch == ")":
            depth -= 1
            if depth == 0:
                return buffer, True
            buffer += ch
        else:
            buffer += ch
    return buffer, False


def split_args(text: str):
    """Splits a macro argument list on commas that are not inside a string."""
    args, current, in_string = [], "", False
    for ch in text:
        if ch == '"':
            in_string = not in_string
            current += ch
        elif ch == "," and not in_string:
            args.append(current.strip())
            current = ""
        else:
            current += ch
    if current.strip():
        args.append(current.strip())
    return args


def unquote(value: str) -> str:
    value = value.strip()
    if value.startswith('"') and value.endswith('"'):
        return value[1:-1]
    return value


def parse_header(path: Path):
    fields, sigs, field_index, index_fields = [], [], [], []
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    for index, line in enumerate(lines):
        match = MACRO_RE.match(line)
        if not match:
            continue

        commented, macro = match.group(1) is not None, match.group(2)
        raw, complete = read_macro_args(line)
        if not complete:
            # the definition continues on the next line, keep appending until the
            # parentheses balance
            for follow in lines[index + 1:]:
                raw += follow
                _, complete = read_macro_args("(" + raw)
                if complete:
                    break
        args = split_args(raw)

        # a definition can also end on the next line, the regex above only sees
        # single line entries which is what both headers use
        if macro == "FIELD" and len(args) >= 2 and args[1].strip():
            field_index.append(
                {"name": args[0], "value": args[1], "disabled": commented, "raw": raw}
            )
        elif macro in ("INDEX_FIELD", "INDEX_FIELD_TYPED"):
            if macro == "INDEX_FIELD_TYPED":
                if len(args) < 5:
                    continue
                entry = {
                    "type": args[0],
                    "name": args[1],
                    "sig": unquote(args[2]),
                    "offset": args[3],
                    "kind": "index" if "Index" in args[4] else "field offset",
                    "disabled": commented,
                }
            else:
                if len(args) < 4:
                    continue
                entry = {
                    "type": "int",
                    "name": args[0],
                    "sig": unquote(args[1]),
                    "offset": args[2],
                    "kind": "index" if "Index" in args[3] else "field offset",
                    "disabled": commented,
                }
            index_fields.append(entry)
        elif macro == "SIG" and len(args) >= 4:
            sigs.append(
                {
                    "name": args[0],
                    "sig": unquote(args[1]),
                    "kind": "signature" if "Sig," in args[2] + "," else "reference signature",
                    "offset": args[3],
                    "disabled": commented,
                }
            )
    return field_index, index_fields, sigs


# Small decimal values are vtable indexes (they are divided by 8 to reach the
# slot), larger ones are small byte offsets. Anything hex is a struct offset.
INDEX_LIMIT = 400


def describe_kind(value: str) -> str:
    value = value.strip()
    if re.fullmatch(r"\d+", value):
        return "vtable index" if int(value) <= INDEX_LIMIT else "byte offset"
    if re.fullmatch(r"0[xX][0-9a-fA-F]+", value):
        return "field offset"
    return "cast constant"


def main():
    fields, index_fields, sigs = parse_header(OFFSETS)
    _, _, sig_defs = parse_header(SIGS)
    sigs.extend(sig_defs)

    live_fields = [f for f in fields if not f["disabled"]]
    dead_fields = [f for f in fields if f["disabled"]]
    live_sigs = [s for s in sigs if not s["disabled"]]
    dead_sigs = [s for s in sigs if s["disabled"]]

    out = []
    w = out.append

    w("# Signatures & offsets")
    w("")
    w("Everything AuraLB needs to find a function or a field inside Minecraft Bedrock.")
    w("")
    w(f"Generated from the source on {datetime.date.today().isoformat()} — do not edit by hand,")
    w("run `python3 Sig/generate_offsets.py` instead. Two files are the source of truth:")
    w("")
    w("| file | holds |")
    w("|---|---|")
    w("| `src/SDK/OffsetProvider.hpp` | direct offsets, vtable indexes and the sig-scanned ones |")
    w("| `src/SDK/SigManager.hpp` | the function signatures that are resolved by pattern scan |")
    w("")
    w(f"**{len(live_fields)}** live offsets, **{len(live_sigs)}** live signatures, "
      f"plus {len(dead_fields)} offsets and {len(dead_sigs)} signatures kept commented out "
      "(old versions, or values that were replaced by a vtable index).")
    w("")
    w("## How they are used")
    w("")
    w("| macro | what it does |")
    w("|---|---|")
    w("| `DEFINE_FIELD(name, value)` | a constant. A small number is a **vtable index**, a `0x...` value is a **byte offset** into the class. |")
    w("| `DEFINE_INDEX_FIELD(name, sig, n, kind)` | resolves `sig`, reads the `int` (or the type given to the `_TYPED` variant) at `+n`, and with `OffsetType::Index` divides it by 8 to get the vtable slot. |")
    w("| `DEFINE_SIG(name, sig, kind, n)` | `Sig` stores the address of the match, `RefSig` stores the target of the `call`/`lea` at that match, relative to `+n`. |")
    w("")
    w("A signature is a byte pattern where `?` is a wildcard nibble or byte, e.g.")
    w("`48 8B ? ? ? ? ? FF 15 ? ? ? ?`.")
    w("")
    w("## Offsets")
    w("")
    w("Sorted by name. \"Kind\" is my reading of the value: a bare decimal is a vtable")
    w("index or a tiny offset, a hex value is a byte offset.")
    w("")
    w("| name | value | kind |")
    w("|---|---|---|")
    for field in sorted(live_fields, key=lambda f: f["name"].lower()):
        w(f"| `{field['name']}` | `{field['value']}` | {describe_kind(field['value'])} |")
    w("")
    w("## Signatures")
    w("")
    w("Sorted by name.")
    w("")
    w("| name | kind | rel. offset | signature |")
    w("|---|---|---|---|")
    for sig in sorted(live_sigs, key=lambda s: s["name"].lower()):
        pattern = sig["sig"]
        short = pattern if len(pattern) <= 90 else pattern[:87] + "..."
        w(f"| `{sig['name']}` | {sig['kind']} | {sig['offset']} | `{short}` |")
    w("")

    if index_fields:
        w("## Signature scanned fields")
        w("")
        w("These resolve a signature and then read the offset out of the code, so they")
        w("work across game versions where the struct layout moved.")
        w("")
        w("| name | type | reads | result | state |")
        w("|---|---|---|---|---|")
        for entry in sorted(index_fields, key=lambda e: e["name"].lower()):
            state = "disabled" if entry["disabled"] else "live"
            w(f"| `{entry['name']}` | `{entry['type']}` | {entry['kind']} at +{entry['offset']} | "
              f"{'vtable index (/8)' if entry['kind'] == 'index' else 'byte offset'} | {state} |")
        w("")

    if dead_sigs:
        w("## Disabled signatures")
        w("")
        w("Kept in `SigManager.hpp` but commented out — either an older pattern or one that")
        w("was replaced by a vtable index. Listed so a broken build can be traced back.")
        w("")
        w("| name | kind | note |")
        w("|---|---|---|")
        for sig in sorted(dead_sigs, key=lambda s: s["name"].lower()):
            w(f"| `{sig['name']}` | {sig['kind']} | disabled |")
        w("")

    if dead_fields:
        w("## Disabled offsets")
        w("")
        w("| name | value |")
        w("|---|---|")
        for field in sorted(dead_fields, key=lambda f: f["name"].lower()):
            w(f"| `{field['name']}` | `{field['value']}` |")
        w("")

    w("## Notes")
    w("")
    w("- Offsets are per game build. A value that worked on `1.21.51` can be wrong on")
    w("  `1.26.x`; several entries carry the version they were checked against as a")
    w("  comment in the source.")
    w("- The `ClientInstance_*` and `Level_*` numbers are vtable indexes, not byte")
    w("  offsets — they are divided by 8 from the value in the code, so a change of 1")
    w("  here moves the slot by 8 bytes.")
    w("- `DEFINE_FIELD(BlockLegacy_mName, 0xE8)` and friends are plain struct reads, so")
    w("  a wrong value here reads garbage rather than crashing outright — that is why")
    w("  block name scans can silently return nothing.")
    w("")

    OUT.write_text("\n".join(out), encoding="utf-8")
    print(f"wrote {OUT} ({len(live_fields)} offsets, {len(live_sigs)} signatures)")


if __name__ == "__main__":
    main()
