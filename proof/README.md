# Proof checks (stage 4 of the embedding)

DESIGN.md §5 names six obligations for turning bash into per-instance state
(`class Bash`, one instance per caller).  This directory implements the
static ones, (a)–(c), as ratchets that run in ctest (`bash-proof`), and
states what stands for the runtime ones, (d)–(f), until the API exists.

## What runs now

`proof.py` reads the shell's own object files, built again at `-O0` as
`bash-proof-*` OBJECT targets by `bash_proof_clone()` in the CMake files
(`-O0`: no inlining, so a relocation belongs to exactly one function and
the function's symbol name does not depend on the inliner).  It never links
them and never runs them.

- **(a) storage** — no symbol in any `SHF_WRITE` section (`.data`, `.bss`,
  `.tdata`, `.tbss`, `COMMON`) of a shell object.  `.data.rel.ro*` and
  `.data.rel.ro*` is read-only after relocation (RELRO) and allowed only
  when listed in `storage.txt` with a reason: const pointer tables whose
  relocations do not name instance state.  `.data.rel.local*` is NOT RELRO
  (it is writable at run time) and counts as writable storage, as do other
  `.data`/`.bss` symbols.  Today: 8 writable symbols (five globals or
  tables plus three `.data.rel.local` pointer tables) and 87 RELRO tables,
  all listed; `sh_syntaxtab` is listed as mutable state (locale_setblanks()
  rewrites it per locale).
- **(b) imports** — every symbol imported from outside the shell's objects
  (undefined in one object, defined in none) must be classified in
  `symbols.txt` as `pure`, `instance-safe`, `child-only` or `forbidden`;
  an unclassified import fails the build (so a new libc call — or a
  macro-generated one — cannot slip in silently).  A `forbidden` (or
  `child-only`) import is allowed only at an allowlisted site,
  `(object, enclosing function, symbol)`, in `sites.txt`.  Non-`*at` path
  functions are forbidden by classification, which is how check (c) of
  DESIGN §5 ("paths") is folded in.  Today: 205 imports classified (207 with the
  newer-glibc spellings): 432 sites in the builder image, 434 on glibc ≥ 2.38
  (where more fallbacks compile: `wctomb` in smatch.c, `arc4random`);
  `ratchet.json` holds the larger figure so both builds pass, and the
  builder prints that it can be lowered.  `symbols.txt` also classifies the
  newer-glibc spellings (`__isoc23_strtol`, `arc4random`, `fnmatch`).  A
  name that is both classified and defined by a shell object fails the check
  (shadowing); attribution prefers a strong function over a weak alias.
- **(c) constructors** — no `.init_array`/`.fini_array`/`.preinit_array`,
  `.ctors`/`.dtors`/`.gcc_except_table` sections, no `_GLOBAL__sub_I_`
  initialisers, no `_ZGV*` guard variables, no `__cxa_*` or
  `__gxx_personality*` references, no `STB_GNU_UNIQUE` binding.  Today: 0.

## The ratchet

`ratchet.json` records the counts (writable storage, RELRO storage, sites,
`site_relocs` and per `category:symbol`; `site_relocs` counts relocation
entries, so a second call in an already-allowlisted function still grows
the ratchet).  `proof.py` fails when a count grows, an import is
unclassified, a storage symbol or a forbidden site is not allowlisted, a
classified name is defined by a shell object, or check (c) fires.
Everything else prints counts only.

To lower the ratchet after a fix, run

    python3 proof/proof.py --build-dir <build> --objects-from <build>/proof-objects.txt --record

which rewrites `storage.txt`, `sites.txt` (dropping stale entries; existing
reasons are kept) and `ratchet.json` from the current objects.  `--record`
refuses to raise a recorded count: the ratchet only goes down.  A
deliberate reclassification (a symbol moved to a stricter category, a table
that is not in fact RELRO) is recorded with `--record --force-raise` and
reviewed as the diff of `ratchet.json`.  Give new entries a reason by hand
if the default does not fit.  A new shell library target needs its
`bash_proof_clone()` call: the proof covers the objects the clones compile,
so a target without one would be silently outside the check.  Entries whose reason
is in `symbols.txt` name the stage that removes the site.

The canonical environment is the builder image (Ubuntu 22.04, gcc 12, glibc
2.35), where `bun run build` runs ctest.  Other libc versions compile a
slightly different source set (e.g. `lib/sh/strlcpy.c` on 2.35 only), so a
local run can show one entry as stale; that is a note, not a failure.  The
proof imports are those of the `-O0` objects: `_FORTIFY_SOURCE` is inactive
there, so `_chk` variants do not appear.

## Check (d): the spawn child (stage 5)

- **(d) syscall audit** — first part active: `bash-spawn-audit`
  (`spawn_audit.py` + the `spawn_audit.c` helper) installs a seccomp-BPF
  filter that answers fork/vfork and clone without CLONE_VM with EPERM, then
  execs the thin CLI on a script of external commands (redirections,
  environment prefix, exit statuses, a not-found command, a `#!` script),
  plus a subshell and a command substitution (stage 7 clones: clone with
  CLONE_VM, then unshare of the fd table).  The output must equal the same
  script run without the filter and the exit status must be 0; a pipeline of
  simple commands is the negative control (still forked before word
  expansion; the rest of stage 7) and must fail under the filter, which
  proves the filter live.  `bash-spawn-test` exercises the
  child directly: an fd table whose sources collide with its targets (a
  cycle), the closing of the unmapped numbers, the failure report
  {step, errno} with the status the shell maps it to, and cwd, umask,
  rlimits, the signal mask and dispositions; the caller's own cwd, umask,
  rlimits and dispositions must be untouched.  The whole bash test suite
  under the filter, with the child exempt by pidfd, and the per-instance
  fd/cwd table are stage 6's.

## Checks not active until the API (stages 6–8)

- **(d) rest** (seccomp-BPF around the bash test suite through the thin CLI;
  the vfork child exempt).  Needs the per-instance fd/cwd table (stage 6).
  Today its work list is the `forbidden` sites of (b): 74 symbols, 432 sites
  in the builder (434 on glibc ≥ 2.38, 896 relocations); the one
  `child-only` site is `execve`.
- **(e) host invariance** (harness checks its cwd, umask, rlimits, environ,
  signal dispositions/mask, open fds before and after every API call).  Needs
  `bash_run` that returns to the host (stage 8); today the shell ends the
  process (`exit`: 15 sites, `abort`: 2) and changes process state in place
  (the `forbidden` sites).
- **(f) two-instance differential tests** on two threads, TSan, ASan; need
  two instances (stage 7 clones, stage 8 API).  Today instance-unsafe libc
  reads are the `non-reentrant libc` sites of (b): `strerror`, `wctomb`,
  `mblen`, `mbstowcs`, `strsignal`, `ttyname`, `getpwnam`/`getpwuid`.
