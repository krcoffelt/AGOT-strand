#!/usr/bin/env python3
"""Finds names in Source/Strand/Core that hide another one, such as a local variable called like a member of its class.

    python unreal/Strand/Tests/check_names.py

The other tests build without a word about these, but Unreal's current build settings make them errors (C4458 and its kin on Windows). Every
source file and every header is read by itself, so this also finds a header that does not include what it needs. Needs clang++.
"""
import concurrent.futures
import os
import shutil
import subprocess
import sys
from pathlib import Path

CORE = Path(__file__).resolve().parent.parent / "Source" / "Strand" / "Core"


def look(compiler, path):
    command = [compiler, "-std=c++20", "-fsyntax-only", "-Wno-everything", "-Wshadow-all", "-Werror", "-I" + str(CORE)]
    # a header is read through a file that holds nothing but the line that includes it
    if path.suffix == ".h":
        return subprocess.run([*command, "-x", "c++", "-"], input='#include "%s"\n' % path.name, capture_output=True, text=True)
    return subprocess.run([*command, str(path)], capture_output=True, text=True)


def main():
    compiler = os.environ.get("CXX") or shutil.which("clang++")
    if not compiler:
        sys.exit("This needs clang++.")
    files = sorted([*CORE.glob("*.cpp"), *CORE.glob("*.h")])
    bad = 0
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 2) as pool:
        for path, done in zip(files, pool.map(lambda path: look(compiler, path), files)):
            if done.returncode:
                bad += 1
                print("FAIL  %s\n%s" % (path.name, done.stderr))
    print("%d files, %d with trouble" % (len(files), bad))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
