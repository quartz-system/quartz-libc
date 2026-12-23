#!/usr/bin/env python3
"""Count the source inputs to a fresh x86-64 musl build."""
import argparse
from pathlib import Path
import re

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("source", type=Path)
parser.add_argument("commands", type=Path, help="make -n output from before the build")
parser.add_argument("headers", type=Path, help="make install-headers output")
args = parser.parse_args()
root = args.source.resolve()
files = set()

for line in args.commands.read_text().splitlines():
    match = re.search(r" -c -o (obj/\S+\.(?:o|lo)) (\S+\.[csS])$", line)
    if match:
        obj, source = match.groups()
        files.add(root / source)
        dependencies = root / (obj + ".d")
        if not dependencies.is_file():
            # A raw assembler input has no preprocessor dependencies.
            if source.endswith(".s"):
                continue
            raise SystemExit(f"Missing compiler dependency file {dependencies}")
        text = dependencies.read_text().replace("\\\n", " ")
        files.update(root / name for name in text.split(":", 1)[1].split())

for line in args.headers.read_text().splitlines():
    if line.startswith("./tools/install.sh "):
        files.add(root / line.split()[-2])

files = sorted({path.resolve().relative_to(root) for path in files})
if not files:
    raise SystemExit("No build inputs found")

tokens = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.S)
total = 0
for path in files:
    source = (root / path).read_text(errors="surrogateescape")
    source = tokens.sub(
        lambda match: "\n" * match[0].count("\n") + " "
        if match[0].startswith(("//", "/*")) else match[0],
        source,
    )
    if path.suffix == ".s":
        source = re.sub(r"(?m)^\s*#[^\n]*", "", source)
    count = sum(bool(line.strip()) for line in source.splitlines())
    print(f"{count:6} {path}")
    total += count

print(f"{total} lines in {len(files)} files")
print(f"Mica ceiling: 30,000 lines ({1 - 30_000 / total:.1%} below this baseline)")
