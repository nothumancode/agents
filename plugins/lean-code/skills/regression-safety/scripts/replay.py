#!/usr/bin/env python3
"""Record and compare the outputs of a command over a corpus of input files.

Use it to show that a refactor or optimisation preserves behaviour:

    replay.py record --cmd "./prog {input}" --inputs corpus --golden golden
    # ... change the code ...
    replay.py check  --cmd "./prog {input}" --inputs corpus --golden golden

"{input}" in the command is replaced by each input file path. If the command has no
"{input}", the file is fed on standard input. For each input the tool stores standard
output and the exit status. "check" exits with status 1 if any output differs.

Never re-record to hide a difference. A difference is a bug or a stated behaviour change.

Standard library only.
"""
from __future__ import annotations

import argparse
import difflib
import os
import shlex
import subprocess
import sys


def run(command: str, input_path: str, timeout: float) -> tuple[int, bytes]:
    if "{input}" in command:
        argv = [part.replace("{input}", input_path) for part in shlex.split(command)]
        completed = subprocess.run(argv, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=timeout)
    else:
        with open(input_path, "rb") as handle:
            completed = subprocess.run(shlex.split(command), stdin=handle, stdout=subprocess.PIPE,
                                       stderr=subprocess.DEVNULL, timeout=timeout)
    return completed.returncode, completed.stdout


def list_inputs(directory: str) -> list[str]:
    found = []
    for dirpath, _dirnames, filenames in os.walk(directory):
        for name in filenames:
            found.append(os.path.relpath(os.path.join(dirpath, name), directory))
    return sorted(found)


def golden_paths(golden_dir: str, relative: str) -> tuple[str, str]:
    base = os.path.join(golden_dir, relative)
    return base + ".out", base + ".status"


def record(args: argparse.Namespace) -> int:
    inputs = list_inputs(args.inputs)
    if not inputs:
        print(f"no input files under {args.inputs}", file=sys.stderr)
        return 2
    for relative in inputs:
        status, output = run(args.cmd, os.path.join(args.inputs, relative), args.timeout)
        out_path, status_path = golden_paths(args.golden, relative)
        os.makedirs(os.path.dirname(out_path) or ".", exist_ok=True)
        with open(out_path, "wb") as handle:
            handle.write(output)
        with open(status_path, "w", encoding="utf-8") as handle:
            handle.write(f"{status}\n")
    print(f"recorded {len(inputs)} outputs in {args.golden}")
    return 0


def check(args: argparse.Namespace) -> int:
    inputs = list_inputs(args.inputs)
    if not inputs:
        print(f"no input files under {args.inputs}", file=sys.stderr)
        return 2
    failures = 0
    for relative in inputs:
        out_path, status_path = golden_paths(args.golden, relative)
        if not os.path.exists(out_path):
            print(f"MISSING  {relative}: no recorded output")
            failures += 1
            continue
        status, output = run(args.cmd, os.path.join(args.inputs, relative), args.timeout)
        with open(out_path, "rb") as handle:
            expected = handle.read()
        with open(status_path, encoding="utf-8") as handle:
            expected_status = int(handle.read().strip())
        if status == expected_status and output == expected:
            continue
        failures += 1
        print(f"DIFF     {relative}: exit {expected_status} -> {status}, "
              f"{len(expected)} -> {len(output)} bytes")
        if args.show:
            old = expected.decode(errors="replace").splitlines()
            new = output.decode(errors="replace").splitlines()
            for line in list(difflib.unified_diff(old, new, "recorded", "current", lineterm=""))[:args.show]:
                print("    " + line)
    print(f"{len(inputs) - failures} of {len(inputs)} identical")
    return 1 if failures else 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Record and compare command outputs over a corpus.")
    sub = parser.add_subparsers(dest="mode", required=True)
    for name, handler in (("record", record), ("check", check)):
        p = sub.add_parser(name)
        p.add_argument("--cmd", required=True, help='command; "{input}" is replaced by each input path')
        p.add_argument("--inputs", required=True, help="directory of input files")
        p.add_argument("--golden", required=True, help="directory of recorded outputs")
        p.add_argument("--timeout", type=float, default=60.0, help="seconds per run (default 60)")
        if name == "check":
            p.add_argument("--show", type=int, default=20, metavar="N",
                           help="print up to N diff lines per difference (0 to disable)")
        p.set_defaults(handler=handler)
    args = parser.parse_args(argv)
    return args.handler(args)


if __name__ == "__main__":
    sys.exit(main())
