#!/usr/bin/env python3
"""embed_file.py NAME INPUT OUTPUT: write a file as a C byte array."""
import sys

name, src, out = sys.argv[1:4]
data = open(src, "rb").read()
with open(out, "w", newline="\n") as f:
    f.write(f"extern const unsigned char {name}[];\nextern const unsigned int {name}_size;\n")
    f.write(f"const unsigned int {name}_size = {len(data)};\nconst unsigned char {name}[] = {{\n")
    for i in range(0, len(data), 24):
        f.write(",".join(str(b) for b in data[i:i + 24]) + ",\n")
    f.write("0};\n")
