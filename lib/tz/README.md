# Vendored tzcode (time zone conversion)

`localtime.c`, `private.h`, `tzfile.h` and `LICENSE` come from
<https://github.com/eggert/tz> at commit
`575a0b1a3863d92a2d60dcdc44f4c586bb11b0d4` (public domain, see `LICENSE`).
`tzdir.h` is the file tzcode's Makefile generates for a Linux install
(`TZDEFAULT="/etc/localtime"`, `TZDIR="/usr/share/zoneinfo"`).

Bash stage 6 (DESIGN.md 6, time zone row) needs a per-instance time zone.
glibc has no `tzalloc`/`localtime_rz`/`mktime_z`, so tzcode provides them
through `timezone_t`.

The copy is reduced to that API, because every other entry point of tzcode
keeps process-global state and calls functions the stage-4 proof forbids:

- removed: `tzset`, `localtime`, `localtime_r`, `gmtime`, `gmtime_r`,
  `offtime*`, `mktime`, `timelocal`, `timeoff`, `timegm`, `time2posix*`,
  `posix2time*` and the state they keep (`lclmem`/`gmtmem`, `lcl_TZname`,
  `lcl_is_set`, `tm`, `tzname`, `timezone`, `daylight`, `altzone`,
  `tzset_unlocked`, `fresh_tzdata`, `tzfile_changed`, `gmtcheck`,
  `update_tzname_etc`, `settzname`, thread locks and TLS);
- kept: `tzalloc`, `tzfree`, `localtime_rz`, `mktime_z` (and the loader,
  POSIX TZ parser, `tzloadbody`, `timesub`, `localsub` without its
  `setname` side effect);
- `issetugid()` returns 0: privileged mode is refused in this shell
  (DESIGN.md 6 identity row), and the check would read process identity
  (`get*id`, `getauxval`);
- `open`/`stat` become `openat(AT_FDCWD, ...)`/`fstatat(AT_FDCWD, ...)`:
  all paths opened here are absolute (`TZDIR/...` or an absolute TZ), so
  the result is the same and the imports are the instance-safe `*at` forms;
- `_FILE_OFFSET_BITS`/`_TIME_BITS` are not defined: on LP64 Linux time_t
  and off_t are 64-bit already, and defining them makes glibc redirect
  `openat`/`fstatat` to the time64 aliases;
- C++ (the whole shell compiles as C++17): `register` removed, `restrict`
  defined away, explicit casts for `void *`, the non-NUL-terminated
  `tzdirslash` array given its trailing byte, `static_assert`/`__STDC_VERSION__`
  guarded for C++;
- `utc` is used as a string literal in `zoneinit` instead of a pointer
  variable (no writable or relocatable static data).

The result has no writable static storage and imports only symbols the
proof classifies as pure or instance-safe (checked by `ctest bash-proof`).
