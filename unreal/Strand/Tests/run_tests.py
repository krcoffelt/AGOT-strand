#!/usr/bin/env python3
"""Builds and runs every test that needs no Unreal: each *_test.cpp in this folder, linked with Source/Strand/Core.

    python unreal/Strand/Tests/run_tests.py                  everything except the whole battles, a few minutes
    python unreal/Strand/Tests/run_tests.py duel siege       only these
    python unreal/Strand/Tests/run_tests.py --battles        only the whole battles of sim_test, several minutes each

Needs Python 3.8 and g++ or clang++ (set CXX to choose another). A new *_test.cpp is found by itself. One that mentions StrandData or
.sbone is given the path to Content/StrandData/. A test that wants other arguments, or several runs, gets a line in RUNS. A test fails
when its exit code is not 0. GitHub runs this on every push: .github/workflows/tests.yml.
"""
import argparse
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

TESTS = Path(__file__).resolve().parent
PROJECT = TESTS.parent
CORE = PROJECT / "Source" / "Strand" / "Core"
DATA = (PROJECT / "Content" / "StrandData").as_posix() + "/"
FLAGS = ["-std=c++17", "-O2", "-I" + str(CORE)]

# The runs of siege and siege_columns are those of CheckSiegeCore.ps1.
RUNS = {
    "siege": ["948", "321", "42 a", "948 g", "948 d", "948 b", "948 c", "948 k", "948 f", "42 n 30", "948 n 60"],
    "siege_columns": ["0 2", "1 3", "2 1", "5 2", "6 1", "7 1"],
}
BATTLES = {"sim": ["1", "2", "3", "4"]}      # the seeds that TEAM.md asks for
TIMEOUT = 600
BATTLE_TIMEOUT = 2400


def run(command, timeout=None):
    """Exit code, output and seconds."""
    start = time.monotonic()
    try:
        done = subprocess.run(command, cwd=PROJECT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=timeout)
        code, output = done.returncode, done.stdout
    except subprocess.TimeoutExpired as late:
        code, output = "stopped after %d s" % timeout, late.stdout or b""
    return code, output.decode("utf-8", "replace"), time.monotonic() - start


def arguments(name):
    if name in RUNS:
        return [line.split() for line in RUNS[name]]
    text = (TESTS / (name + "_test.cpp")).read_text(encoding="utf-8", errors="replace")
    return [[DATA]] if re.search(r"StrandData|\.sbone", text) else [[]]


def main():
    options = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    options.add_argument("names", nargs="*", help="tests to run, without _test.cpp")
    options.add_argument("--battles", action="store_true", help="run the whole battles instead of the other tests")
    options.add_argument("--jobs", type=int, default=os.cpu_count() or 2, help="how many to build and run at once")
    options = options.parse_args()

    compiler = os.environ.get("CXX") or shutil.which("g++") or shutil.which("clang++")
    if not compiler:
        sys.exit("No C++ compiler found. Install g++ or clang++, or set CXX.")
    known = sorted(path.name[: -len("_test.cpp")] for path in TESTS.glob("*_test.cpp"))
    names = [re.sub(r"_test(\.cpp)?$", "", name) for name in options.names]
    unknown = [name for name in names if name not in known]
    if unknown:
        sys.exit("No such test: " + ", ".join(unknown))
    if options.battles:
        names = [name for name in names or BATTLES if name in BATTLES]
    names = names or [name for name in known if name not in BATTLES]
    if not names:
        sys.exit("Nothing to run.")

    failures = []

    def report(title, code, output, seconds):
        print("%s  %-28s %6.1f s" % ("ok  " if code == 0 else "FAIL", title, seconds), flush=True)
        if code != 0:
            failures.append(title)
            print("      exit code %s" % code)
            print("".join("      %s\n" % line for line in output.splitlines()[-40:]), flush=True)

    with tempfile.TemporaryDirectory() as folder, concurrent.futures.ThreadPoolExecutor(options.jobs) as pool:
        out = Path(folder)

        def compile_core(source):
            return run([compiler, *FLAGS, "-c", str(source), "-o", str(out / (source.stem + ".o"))])

        sources = sorted(CORE.glob("*.cpp"))
        for source, (code, output, seconds) in zip(sources, pool.map(compile_core, sources)):
            if code != 0:
                report("compile " + source.name, code, output, seconds)
        if failures:
            sys.exit("The rules in Source/Strand/Core do not compile, so no test was run.")
        objects = [str(out / (source.stem + ".o")) for source in sources]

        def link(name):
            return run([compiler, *FLAGS, str(TESTS / (name + "_test.cpp")), *objects, "-o", str(out / name)])

        ready = []
        for name, (code, output, seconds) in zip(names, pool.map(link, names)):
            if code == 0:
                ready.append(name)
            else:
                report("compile " + name + "_test.cpp", code, output, seconds)

        runs = [(name, words) for name in ready
                for words in ([seeds.split() for seeds in BATTLES[name]] if name in BATTLES else arguments(name))]
        limit = {name: BATTLE_TIMEOUT if name in BATTLES else TIMEOUT for name in ready}
        waiting = {pool.submit(run, [str(out / name), *words], limit[name]): (name, words) for name, words in runs}
        for done in concurrent.futures.as_completed(waiting):
            name, words = waiting[done]
            report(" ".join([name, *(word for word in words if word != DATA)]), *done.result())
            if options.battles and done.result()[0] == 0:
                print(done.result()[1], flush=True)

    print("\n%d runs of %d tests, %d failed%s" % (len(runs), len(names), len(failures), ": " + ", ".join(failures) if failures else ""))
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
