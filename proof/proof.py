#!/usr/bin/env python3
"""Proof checks for the embedding of bash (DESIGN.md section 5, stage 4).

The shell is on its way from one process-global interpreter to a class
`Bash` whose instances share nothing.  The invariants that make that
possible are checked here, over the shell's own object files, and the
checks are ratchets: today's violations are listed in allowlist files with
a reason each, anything else is a failure, and the recorded counts may
only go down.

Checks:
  (a) storage: no writable storage in any shell object (symbols in
      SHF_WRITE sections, COMMON, TLS).  .data.rel.ro*, .data.rel.local and
      .data.rel.local. are read-only after relocation and may hold only
      pointer tables that refer to no instance state; each such symbol is
      listed with a reason.
  (b) imports: every symbol an object imports from outside the shell's own
      objects is classified in symbols.txt as pure, instance-safe,
      child-only or forbidden; an unclassified import fails.  A forbidden
      (or child-only) import is allowed at a site only if that site -
      (object, enclosing function, symbol) - is listed in sites.txt.
  (c) constructors: no .init_array/.fini_array/.ctors/.dtors,
      .gcc_except_table, _GLOBAL__sub_I_ / _ZGV* guards, __cxa_* /
      __gxx_personality references, no STB_GNU_UNIQUE binding.

Attribution uses the -O0 proof objects (no inlining), so "function F calls
symbol S" is exact and the function name does not depend on the inliner.

Usage:
  proof.py --build-dir DIR --objects-from FILE [--record]
Exit status: 0 when green, 1 on any violation, unclassified import or
ratchet growth; prints the counts either way.  --record rewrites the
allowlists and ratchet.json from the current build (the way a lowered
ratchet is recorded; add reasons to new entries by hand if needed).
"""
import argparse
import collections
import json
import os
import re
import struct
import sys

# --- ELF64 (little endian) ---------------------------------------------------

SHT_SYMTAB = 2
SHT_RELA = 4
SHT_REL = 9
SHT_INIT_ARRAY = 14
SHT_FINI_ARRAY = 15
SHT_PREINIT_ARRAY = 16
SHF_WRITE = 0x1
SHF_ALLOC = 0x2
SHN_UNDEF = 0
SHN_ABS = 0xfff1
SHN_COMMON = 0xfff2
STB_GNU_UNIQUE = 10
STT_OBJECT = 1
STT_FUNC = 2
STT_SECTION = 3
STT_FILE = 4

CATEGORIES = ("pure", "instance-safe", "child-only", "forbidden")

# Sections that are writable for the static linker but read-only after
# relocation (RELRO): a pointer table there is accepted only when listed.
RELRO_PREFIXES = (".data.rel.ro",)


class Object:
    """The parts of one ELF64 little-endian relocatable object the checks use."""

    def __init__(self, path):
        with open(path, "rb") as f:
            data = f.read()
        if data[:4] != b"\x7fELF" or data[4] != 2 or data[5] != 1:
            raise ValueError("%s: not an ELF64 little-endian object" % path)
        (e_shoff,) = struct.unpack_from("<Q", data, 0x28)
        e_shentsize, e_shnum, e_shstrndx = struct.unpack_from("<HHH", data, 0x3a)
        if e_shnum == 0:
            # Extended numbering: the real count is in section 0's sh_size.
            (e_shnum,) = struct.unpack_from("<Q", data, e_shoff + 0x20)
        secs = []
        for i in range(e_shnum):
            off = e_shoff + i * e_shentsize
            (name, typ, flags, addr, offset, size, link, info, align, entsize) = \
                struct.unpack_from("<IIQQQQIIQQ", data, off)
            secs.append(dict(name_off=name, type=typ, flags=flags, addr=addr,
                             offset=offset, size=size, link=link, info=info,
                             entsize=entsize))
        strtab = secs[e_shstrndx]
        for s in secs:
            s["name"] = _cstr(data, strtab["offset"] + s["name_off"])

        self.sections = secs
        self.symbols = []     # defined and undefined, dicts
        self.relocs = []      # (target section index, offset, symbol name)
        # The symbol table first: relocation sections normally precede it.
        if sum(1 for s in secs if s["type"] == SHT_SYMTAB) != 1:
            raise ValueError("%s: expected exactly one .symtab" % path)
        for s in secs:
            if s["type"] == SHT_SYMTAB:
                strsec = secs[s["link"]]
                for k in range(s["size"] // 24):
                    o = s["offset"] + k * 24
                    st_name, st_info, st_other, st_shndx, st_value, st_size = \
                        struct.unpack_from("<IBBHQQ", data, o)
                    if st_shndx == 0xFFFF:
                        raise ValueError("%s: SHN_XINDEX symbols are not supported" % path)
                    self.symbols.append(dict(
                        name=_cstr(data, strsec["offset"] + st_name),
                        bind=st_info >> 4, type=st_info & 0xF,
                        shndx=st_shndx, value=st_value, size=st_size))
        for s in secs:
            if s["type"] in (SHT_RELA, SHT_REL):
                tgt = s["info"]
                # Relocations against debug and other non-allocated sections
                # say nothing about the program.
                if tgt >= len(secs) or not (secs[tgt]["flags"] & SHF_ALLOC):
                    continue
                entsize = s["entsize"] or (24 if s["type"] == SHT_RELA else 16)
                for k in range(s["size"] // entsize):
                    o = s["offset"] + k * entsize
                    r_offset, r_info = struct.unpack_from("<QQ", data, o)
                    symidx = r_info >> 32
                    if symidx < len(self.symbols):
                        self.relocs.append((tgt, r_offset, self.symbols[symidx]["name"]))

    def is_writable_section(self, shndx):
        if shndx == SHN_COMMON:
            return True
        if shndx >= len(self.sections):
            return False
        flags = self.sections[shndx]["flags"]
        # A writable section that is not allocated is not part of the image.
        return bool(flags & SHF_WRITE) and bool(flags & SHF_ALLOC)


def _cstr(data, o):
    e = data.index(b"\0", o)
    return data[o:e].decode("utf-8", "replace")


def object_id(build_dir, path):
    """"subst.c", "builtins/echo.c", "lib/sh/shquote.c": stable across
    build trees and targets (CMakeFiles/<target>.dir/ is dropped)."""
    p = os.path.normpath(os.path.join(build_dir, path))
    p = os.path.relpath(p, os.path.abspath(build_dir))
    p = re.sub(r"(^|/)CMakeFiles/[^/]+\.dir/", r"\1", p)
    return p[:-2] if p.endswith(".o") else p


# --- allowlists ----------------------------------------------------------------

def read_lines(path, nfields):
    """Tuples of nfields strings: the last field is the reason (rest of line)."""
    out = []
    if not os.path.exists(path):
        return out
    with open(path) as f:
        for lineno, line in enumerate(f, 1):
            line = line.rstrip("\n")
            if not line.strip() or line.lstrip().startswith("#"):
                continue
            parts = line.split(None, nfields - 1)
            if len(parts) != nfields:
                raise SystemExit("%s:%d: expected %d fields" % (path, lineno, nfields))
            out.append(tuple(parts))
    return out


def read_symbols(path):
    table = {}
    for name, cat, reason in read_lines(path, 3):
        if cat not in CATEGORIES:
            raise SystemExit("%s: %s: unknown category %r" % (path, name, cat))
        table[name] = (cat, reason)
    return table


# --- the checks ----------------------------------------------------------------

LINKER_ARTIFACTS = {"_GLOBAL_OFFSET_TABLE_"}
CXX_RUNTIME_PREFIXES = ("__cxa_", "__gxx_personality")
CTOR_SECTION_TYPES = (SHT_INIT_ARRAY, SHT_FINI_ARRAY, SHT_PREINIT_ARRAY)
CTOR_SECTION_NAMES = (".ctors", ".dtors", ".gcc_except_table")


def scan(build_dir, object_paths, symbols):
    objs = {}
    for path in object_paths:
        objs[object_id(build_dir, path)] = Object(path)

    # Symbols defined by the shell's own objects; an undefined reference to
    # one of them is an internal reference, not an import.
    defined = set()
    for o in objs.values():
        for s in o.symbols:
            if s["shndx"] != SHN_UNDEF and s["name"]:
                defined.add(s["name"])

    # A libc symbol classified in symbols.txt must not be defined by a shell
    # object: such a definition would silently shadow the import in every
    # object that references it and switch check (b) off for that name.
    shadowing = sorted(name for name in defined if name in symbols)
    for name in shadowing:
        ctor_violations.append(("-", "bash defines %s, a symbol classified in symbols.txt" % name))

    storage = []          # (object, section, symbol)
    imports = set()
    forbidden_sites = collections.defaultdict(int)   # (object, function, symbol) -> reloc count
    ctor_violations = []  # (object, what)
    for oid, o in objs.items():
        secs = o.sections
        # (a) writable storage
        for s in o.symbols:
            if s["shndx"] == SHN_UNDEF or not s["name"]:
                continue
            if s["type"] in (STT_FILE, STT_SECTION):
                continue
            if o.is_writable_section(s["shndx"]):
                sec = "COMMON" if s["shndx"] == SHN_COMMON else secs[s["shndx"]]["name"]
                storage.append((oid, sec, s["name"]))
            if s["bind"] == STB_GNU_UNIQUE:
                ctor_violations.append((oid, "STB_GNU_UNIQUE %s" % s["name"]))
            if s["name"].startswith("_ZGV"):
                ctor_violations.append((oid, "guard variable %s" % s["name"]))
            if s["name"].startswith(("_GLOBAL__sub_I_", "_GLOBAL__sub_D_")):
                ctor_violations.append((oid, "static initialiser %s" % s["name"]))
        # (c) constructors, destructors and exception tables
        for sec in secs:
            if sec["type"] in CTOR_SECTION_TYPES and sec["size"] > 0:
                ctor_violations.append((oid, "section %s (type %d)" % (sec["name"], sec["type"])))
            for pref in CTOR_SECTION_NAMES:
                if sec["name"] == pref or sec["name"].startswith(pref + "."):
                    ctor_violations.append((oid, "section %s" % sec["name"]))

        # Covering symbols, for attributing a relocation to its function.
        covering = collections.defaultdict(list)
        for s in o.symbols:
            if s["shndx"] not in (SHN_UNDEF, SHN_ABS, SHN_COMMON) and s["name"] and s["size"] > 0:
                if s["type"] in (STT_FUNC, STT_OBJECT):
                    # rank: a strong function first, a weak one, then data;
                    # among equals the name decides (aliases are rare and the
                    # allowlist is re-recorded if one appears).
                    bind_rank = {0: 2, 1: 0, 2: 1}.get(s["bind"], 3)   # LOCAL 0, GLOBAL 1, WEAK 2
                    covering[s["shndx"]].append(
                        (s["value"], s["value"] + s["size"], s["name"],
                         (0 if s["type"] == STT_FUNC else 1, bind_rank, s["name"])))

        # (b) imports and their sites
        for tgt, off, name in o.relocs:
            if not name or name in defined or name in LINKER_ARTIFACTS:
                continue
            imports.add(name)
            if name.startswith(CXX_RUNTIME_PREFIXES):
                ctor_violations.append((oid, "C++ runtime reference %s" % name))
            fn = "?"
            best = None
            for a, b, symname, rank in covering.get(tgt, ()):
                if a <= off < b:
                    if best is None or (rank, symname) < best:
                        best = (rank, symname)
                        fn = symname
            if symbols.get(name, (None,))[0] in ("forbidden", "child-only"):
                forbidden_sites[(oid, fn, name)] += 1
    return storage, imports, forbidden_sites, ctor_violations


def ratchet_counts(storage, forbidden_sites, symbols):
    """Counts the ratchet records: forbidden sites by category:symbol, and
    storage split into truly writable and RELRO pointer tables."""
    by_symbol = collections.Counter()
    for (_, _, sym), n in forbidden_sites.items():
        cat = symbols.get(sym, ("?", ""))[0]
        by_symbol["%s:%s" % (cat, sym)] += n
    relro = sum(1 for _, sec, _ in storage if sec.startswith(RELRO_PREFIXES))
    return {
        "storage_writable": len(storage) - relro,
        "storage_relro": relro,
        "sites": len(forbidden_sites),
        "site_relocs": sum(forbidden_sites.values()),
        "by_symbol": dict(sorted(by_symbol.items())),
    }


def record(proof_dir, storage, forbidden_sites, symbols, force_raise=False):
    """Write allowlists and ratchet from the current build (the recorded state).

    Refuses to raise a recorded count: the ratchet may only go down.  A
    deliberate reclassification (a symbol moved to a stricter category, a
    table that turned out not to be RELRO) is recorded with --force-raise
    and reviewed as a diff of ratchet.json.
    """
    ratchet_path = os.path.join(proof_dir, "ratchet.json")
    new_counts = ratchet_counts(storage, forbidden_sites, symbols)
    if os.path.exists(ratchet_path) and not force_raise:
        with open(ratchet_path) as f:
            old = json.load(f)
        grew = [k for k in ("storage_writable", "storage_relro", "sites", "site_relocs")
                if new_counts[k] > old.get(k, 0)]
        for k, v in new_counts["by_symbol"].items():
            if v > old.get("by_symbol", {}).get(k, 0):
                grew.append("%s %d -> %d" % (k, old.get("by_symbol", {}).get(k, 0), v))
        if grew:
            print("refusing to record: the ratchet may only go down; grew: %s" % ", ".join(grew))
            return 1
    old_storage = {(o, sec, s): r for o, sec, s, r in read_lines(os.path.join(proof_dir, "storage.txt"), 4)}
    old_sites = {(o, f, s): r for o, f, s, r in read_lines(os.path.join(proof_dir, "sites.txt"), 4)}

    def storage_reason(sec, sym):
        if sec.startswith(RELRO_PREFIXES):
            return "RELRO const pointer table; read-only after relocation, no instance state"
        return "instance state still in writable storage; to move into class Bash"

    with open(os.path.join(proof_dir, "storage.txt"), "w") as f:
        f.write("# Storage allowlist for proof check (a): symbols in SHF_WRITE sections\n"
                "# of bash objects that are allowed today.  object  section  symbol  reason\n"
                "# RELRO pointer tables are accepted only when listed here.  Entries may\n"
                "# only be removed; proof.py --record rewrites this file from the build.\n")
        for oid, sec, sym in sorted(storage):
            r = old_storage.get((oid, sec, sym)) or storage_reason(sec, sym)
            f.write("%s %s %s %s\n" % (oid, sec, sym, r))
    with open(os.path.join(proof_dir, "sites.txt"), "w") as f:
        f.write("# Forbidden-site allowlist for proof check (b): sites (object, enclosing\n"
                "# function, imported symbol) allowed today.  The reason is the symbol's\n"
                "# entry in symbols.txt: why it is forbidden and the stage that removes\n"
                "# the site.  A new site fails the check; entries may only be removed.\n")
        for (oid, fn, sym) in sorted(forbidden_sites):
            r = old_sites.get((oid, fn, sym)) or symbols.get(sym, ("", "unclassified"))[1]
            f.write("%s %s %s %s\n" % (oid, fn, sym, r))

    with open(os.path.join(proof_dir, "ratchet.json"), "w") as f:
        json.dump(ratchet_counts(storage, forbidden_sites, symbols), f, indent=1, sort_keys=True)
        f.write("\n")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--build-dir", required=True)
    ap.add_argument("--objects-from", required=True)
    ap.add_argument("--proof-dir", default=os.path.dirname(os.path.abspath(__file__)))
    ap.add_argument("--record", action="store_true",
                    help="rewrite storage.txt, sites.txt and ratchet.json from this build")
    ap.add_argument("--force-raise", action="store_true",
                    help="with --record: allow a recorded count to grow (deliberate reclassification)")
    a = ap.parse_args()

    proof_dir = a.proof_dir
    with open(a.objects_from) as f:
        object_paths = []
        for line in f:
            # file(GENERATE) keeps a target's objects ';'-separated
            for p in line.replace(";", " ").split():
                if p:
                    object_paths.append(p if os.path.isabs(p) else os.path.join(a.build_dir, p))
    if not object_paths:
        raise SystemExit("no objects in %s" % a.objects_from)

    symbols = read_symbols(os.path.join(proof_dir, "symbols.txt"))
    storage, imports, forbidden_sites, ctor_violations = scan(a.build_dir, object_paths, symbols)

    if a.record:
        rc = record(proof_dir, storage, forbidden_sites, symbols, a.force_raise)
        if rc:
            return rc
        counts = ratchet_counts(storage, forbidden_sites, symbols)
        print("recorded: %d storage symbols, %d sites by %d symbols (%d relocations)" % (
            len(storage), counts["sites"], len(counts["by_symbol"]), counts["site_relocs"]))
        return 0

    allowed_storage = {(o, sec, s): r for o, sec, s, r in read_lines(os.path.join(proof_dir, "storage.txt"), 4)}
    allowed_sites = {(o, f, s): r for o, f, s, r in read_lines(os.path.join(proof_dir, "sites.txt"), 4)}
    with open(os.path.join(proof_dir, "ratchet.json")) as f:
        recorded = json.load(f)

    errors = []

    # (a)
    storage_present = set(storage)
    storage_hard = [(o, sec, s) for o, sec, s in storage if (o, sec, s) not in allowed_storage]
    for o, sec, s in sorted(storage_hard):
        errors.append("storage: %s: %s in %s is writable and not allowed" % (o, s, sec))
    stale_storage = [k for k in allowed_storage if k not in storage_present]

    # (b)
    unclassified = sorted(s for s in imports if s not in symbols)
    for s in unclassified:
        errors.append("import: %s is not classified in symbols.txt" % s)
    site_hard = []
    for (o, fn, s), n in sorted(forbidden_sites.items()):
        cat = symbols[s][0]
        if (o, fn, s) not in allowed_sites:
            site_hard.append((o, fn, s, cat))
    for o, fn, s, cat in site_hard:
        errors.append("site: %s: %s -> %s (%s) is not in sites.txt" % (o, fn, s, cat))
    stale_sites = [k for k in allowed_sites if k not in forbidden_sites]

    # (c)
    for o, what in sorted(ctor_violations):
        errors.append("ctor: %s: %s" % (o, what))

    # ratchet: recorded counts may not grow
    counts = ratchet_counts(storage, forbidden_sites, symbols)
    for k in ("storage_writable", "storage_relro", "sites", "site_relocs"):
        if counts[k] > recorded.get(k, 0):
            errors.append("ratchet: %s grew %d -> %d" % (k, recorded.get(k, 0), counts[k]))
    rec_by = recorded.get("by_symbol", {})
    for k, v in counts["by_symbol"].items():
        if v > rec_by.get(k, 0):
            errors.append("ratchet: %s sites grew %d -> %d" % (k, rec_by.get(k, 0), v))

    print("objects: %d, imported symbols: %d (%d classified)" %
          (len(object_paths), len(imports), len(imports) - len(unclassified)))
    print("storage: %d writable symbols (%d allowed, %d hard; %d RELRO allowed)" % (
        len(storage), len(storage) - len(storage_hard), len(storage_hard),
        counts["storage_relro"]))
    print("sites: %d forbidden sites (%d allowed, %d hard)" % (
        len(forbidden_sites), len(forbidden_sites) - len(site_hard), len(site_hard)))
    print("ctors: %d violations" % len(ctor_violations))
    if stale_storage:
        print("stale storage allowlist entries: %d (proof.py --record removes them)" % len(stale_storage))
    if stale_sites:
        print("stale site allowlist entries: %d (proof.py --record removes them)" % len(stale_sites))
    lowered = [k for k in ("storage_writable", "storage_relro", "sites", "site_relocs")
               if counts[k] < recorded.get(k, 0)]
    if lowered and not errors:
        print("ratchet can be lowered: %s (proof.py --record records it)" %
              ", ".join("%s %d -> %d" % (k, recorded[k], counts[k]) for k in lowered))
    if errors:
        for e in errors:
            print("VIOLATION " + e)
        print("violations: %d" % len(errors))
        return 1
    print("violations: 0")
    return 0


if __name__ == "__main__":
    sys.exit(main())
