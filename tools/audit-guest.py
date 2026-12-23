#!/usr/bin/env python3
"""Report staged ELF files with a direct dependency on the GNU C runtime."""
import argparse
import collections
from pathlib import Path
import re
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("root", type=Path, help="staged guest root")
args = parser.parse_args()
if not args.root.is_dir():
    parser.error(f"guest root does not exist: {args.root}")

needed = re.compile(r"Shared library: \[([^]]+)\]")
interpreter = re.compile(r"Requesting program interpreter:\s*([^\]]+)")
glibc_libraries = {
    "libc.so.6", "libm.so.6", "libpthread.so.0", "libdl.so.2",
    "librt.so.1", "libresolv.so.2", "libanl.so.1", "libutil.so.1",
    "ld-linux-x86-64.so.2",
}

checked = 0
findings = collections.Counter()
for path in sorted(args.root.rglob("*")):
    if path.is_symlink() or not path.is_file():
        continue
    with path.open("rb") as handle:
        if handle.read(4) != b"\x7fELF":
            continue
    checked += 1
    result = subprocess.run(
        ["readelf", "--wide", "--program-headers", "--dynamic", "--version-info", path],
        check=True, stdout=subprocess.PIPE, text=True,
    ).stdout
    reasons = glibc_libraries.intersection(needed.findall(result))
    for loader in interpreter.findall(result):
        if Path(loader).name in glibc_libraries:
            reasons.add(Path(loader).name)
    if path.name in glibc_libraries:
        reasons.add(path.name)
    if re.search(r"\bName: GLIBC_(?:[0-9]|PRIVATE|ABI_)", result):
        reasons.add("GLIBC symbol versions")
    if reasons:
        print(f"{path.relative_to(args.root)}: {', '.join(sorted(reasons))}")
        findings.update(reasons)

if checked == 0:
    parser.exit(2, "No ELF files found in the guest root\n")
print(f"Checked {checked} ELF files")
for reason, count in sorted(findings.items()):
    print(f"{reason}: {count} files")
raise SystemExit(1 if findings else 0)
