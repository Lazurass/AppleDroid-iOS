#!/usr/bin/env python3
# Restore binary files that travel as .b64 text (the GitHub connector snapshot
# push cannot carry binary contents): every <path>.b64 decodes to <path>.
# Oversized .b64 files travel split as <path>.b64.part00, .part01, ... and are
# concatenated in order before decoding.
# Run by tools/build_ipa.sh before the build; safe to run repeatedly.
import base64
import os
import re
import sys

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
count = 0
jobs = {}  # dst -> [b64 chunk paths in order]
for dirpath, dirnames, filenames in os.walk(root):
    dirnames[:] = [d for d in dirnames if d not in (".git", "build", "third_party", "guests")]
    for name in filenames:
        m = re.match(r"^(.*\.b64)\.part(\d+)$", name)
        if m:
            src = os.path.join(dirpath, m.group(1))
            jobs.setdefault(src, []).append((int(m.group(2)), os.path.join(dirpath, name)))
        elif name.endswith(".b64"):
            src = os.path.join(dirpath, name)
            jobs.setdefault(src, []).append((-1, src))
for src in sorted(jobs):
    dst = src[: -len(".b64")]
    blob = b"".join(open(p, "rb").read() for _, p in sorted(jobs[src]))
    data = base64.b64decode(blob)
    if os.path.exists(dst) and open(dst, "rb").read() == data:
        continue
    with open(dst, "wb") as f:
        f.write(data)
    count += 1
    print("decoded", os.path.relpath(dst, root), len(data))
print("decode_binaries: restored", count, "file(s)")
