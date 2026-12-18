#!/usr/bin/env python3
"""Stage 5 proof check (d): the thin CLI runs external commands without
fork().

spawn_audit.c installs a seccomp filter that answers fork/vfork/clone with
EPERM and execs the program named.  The script below runs external commands
with redirections, an environment prefix, exit statuses, a not-found command
and a shebang script (`/bin/sh -c ...`): every one of them must go through
the spawn child.  The output must equal the same script run without the
filter, and the exit status must be 0.

The negative control proves the filter is live: a pipeline of simple commands
is still forked before word expansion (execute_simple_command; the rest of
stage 7) and must fail under it.

Stage 7: a subshell and a command substitution are clones of the instance on a
thread (clone with CLONE_VM, which the filter allows, then unshare of the fd
table); the POSITIVE script runs both under the fork-denying filter.
"""

import argparse
import os
import subprocess
import sys
import tempfile

POSITIVE = r'''
/bin/echo alpha
/bin/echo beta > "$AUDIT_OUT/out"
/bin/cat "$AUDIT_OUT/out"
/bin/echo gamma >> "$AUDIT_OUT/out"
/bin/cat "$AUDIT_OUT/out"
A=one /usr/bin/printenv A
/bin/false
echo "false=$?"
/bin/sh -c 'exit 7'
echo "sh=$?"
nosuchcmd_audit_xyz 2>"$AUDIT_OUT/nf"
echo "nf=$?"
grep -c "command not found" "$AUDIT_OUT/nf"
/bin/echo same_line 2>&1
/bin/echo to_err >&2
/bin/echo both >&2 2>/dev/null
( /bin/echo sub )
x=$(/bin/echo cs); echo "cs=$x"
echo done
'''

NEGATIVE = [
    ("pipeline", '/bin/echo p | /bin/cat'),
]


def run(cmd, env):
    p = subprocess.run(cmd, env=env, stdout=subprocess.PIPE,
                       stderr=subprocess.PIPE, timeout=120)
    return p.returncode, p.stdout, p.stderr


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--helper", required=True)
    ap.add_argument("--bash", required=True)
    a = ap.parse_args()

    outdir = tempfile.mkdtemp(prefix="spawn-audit-")
    env = dict(os.environ)
    env["AUDIT_OUT"] = outdir
    env.pop("BASH_ENV", None)
    env.pop("ENV", None)
    fail = 0

    base = [a.bash, "--norc", "--noprofile", "-c", POSITIVE]
    ref = run(base, env)
    aud = run([a.helper] + base, env)
    if ref[0] != 0:
        print("FAIL: the script fails without the filter: %r" % (ref,))
        fail = 1
    if aud[0] != 0 or aud[1] != ref[1] or aud[2] != ref[2]:
        print("FAIL: under the fork-denying filter the script differs:")
        print("  exit %r vs %r" % (aud[0], ref[0]))
        if aud[1] != ref[1]:
            print("  stdout audit: %r\n  stdout ref:   %r" % (aud[1], ref[1]))
        if aud[2] != ref[2]:
            print("  stderr audit: %r\n  stderr ref:   %r" % (aud[2], ref[2]))
        fail = 1

    for name, script in NEGATIVE:
        rc = run([a.helper, a.bash, "--norc", "--noprofile", "-c", script], env)[0]
        if rc == 0:
            print("FAIL: the negative control (%s) succeeded under the "
                  "fork-denying filter: the filter is not live" % name)
            fail = 1

    if fail:
        return 1
    print("spawn audit ok: external commands, a subshell and a command substitution ran with fork denied")
    return 0


if __name__ == "__main__":
    sys.exit(main())
