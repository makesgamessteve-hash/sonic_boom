#!/usr/bin/env python3
"""Writes <data>/manifest.json listing every file under the data folder (used by the web build)."""
import json, os, sys

def main(root):
    files = []
    for d, _, names in os.walk(root):
        for n in names:
            rel = os.path.relpath(os.path.join(d, n), root).replace(os.sep, "/")
            if rel != "manifest.json":
                files.append(rel)
    with open(os.path.join(root, "manifest.json"), "w") as f:
        json.dump(sorted(files), f, indent=0)

if __name__ == "__main__":
    main(sys.argv[1])
