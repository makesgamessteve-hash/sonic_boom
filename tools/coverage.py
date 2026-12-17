#!/usr/bin/env python3
"""Coverage gate: C via gcovr, Lua via engine lcov files + sb_lua_lines. Fails below --min percent.

usage: coverage.py <build-dir> [--min 95]
"""
import argparse, glob, os, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def c_coverage(build, minimum):
    cmd = ["gcovr", "--root", ROOT, "--filter", os.path.join(ROOT, "src") + "/",
           "--exclude-unreachable-branches", "--print-summary", "--txt", os.path.join(build, "c-coverage.txt"),
           "--fail-under-line", str(minimum), build]
    rc = subprocess.call(cmd)
    with open(os.path.join(build, "c-coverage.txt")) as f:
        print(f.read())
    return rc == 0

def lua_coverage(build, minimum):
    data = os.path.join(ROOT, "data")
    scripts = sorted(os.path.relpath(p, data).replace(os.sep, "/")
                     for p in glob.glob(os.path.join(data, "scripts", "**", "*.lua"), recursive=True))
    out = subprocess.run([os.path.join(build, "sb_lua_lines")] + scripts, cwd=data,
                         capture_output=True, text=True, check=True).stdout
    lines = {}
    for entry in out.split():
        f, n = entry.rsplit(":", 1)
        lines.setdefault(f, set()).add(int(n))
    hits = {}
    for info in glob.glob(os.path.join(build, "lua-coverage", "*.info")):
        current = None
        for row in open(info):
            if row.startswith("SF:"):
                current = hits.setdefault(row[3:].strip(), set())
            elif row.startswith("DA:") and current is not None:
                current.add(int(row[3:].split(",")[0]))
    total = covered = 0
    print("Lua coverage")
    for f in scripts:
        need = lines.get(f, set())
        got = need & hits.get(f, set())
        total += len(need)
        covered += len(got)
        pct = 100.0 * len(got) / len(need) if need else 100.0
        missing = sorted(need - got)
        print(f"  {pct:6.1f}%  {f}" + (f"  missing: {missing}" if missing else ""))
    pct = 100.0 * covered / total if total else 100.0
    print(f"Lua lines: {pct:.1f}% ({covered} of {total})")
    return pct >= minimum

if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("build")
    ap.add_argument("--min", type=float, default=95.0)
    a = ap.parse_args()
    ok_c = c_coverage(os.path.abspath(a.build), a.min)
    ok_lua = lua_coverage(os.path.abspath(a.build), a.min)
    if not (ok_c and ok_lua):
        print(f"coverage below {a.min}%", file=sys.stderr)
        sys.exit(1)
