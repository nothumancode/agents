#!/usr/bin/env python3
"""Repetition tester for whole commands.

Runs each command repeatedly, keeps the minimum wall time, and stops when no command
has produced a new minimum for --seconds. With several --cmd arguments the commands
are interleaved (A, B, A, B, ...) so that drift in the machine affects all of them.

Examples:
    reptest.py --cmd "./parse data.json"
    reptest.py --cmd "./parse_old data.json" --cmd "./parse_new data.json" --bytes 1073741824
    reptest.py --seconds 3 --warmup 2 --cmd "python3 job.py"

Process start-up costs around a millisecond or more. For work shorter than about 10 ms
per run, use an in-process harness instead.

Standard library only.
"""
from __future__ import annotations

import argparse
import shlex
import statistics
import subprocess
import sys
import time


class Result:
    def __init__(self, command: str) -> None:
        self.command = command
        self.argv = shlex.split(command)
        self.times_ns: list[int] = []
        self.min_ns = 2 ** 63

    def run_once(self, shell: bool) -> bool:
        """Run the command once. Returns True when it set a new minimum."""
        start = time.perf_counter_ns()
        completed = subprocess.run(
            self.command if shell else self.argv,
            shell=shell, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
        )
        elapsed = time.perf_counter_ns() - start
        if completed.returncode != 0:
            sys.stderr.write(f"command failed ({completed.returncode}): {self.command}\n")
            sys.stderr.write(completed.stderr.decode(errors="replace"))
            raise SystemExit(2)
        self.times_ns.append(elapsed)
        if elapsed < self.min_ns:
            self.min_ns = elapsed
            return True
        return False


def format_ms(ns: float) -> str:
    return f"{ns / 1e6:10.3f} ms"


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Repeat commands and keep the minimum time.")
    parser.add_argument("--cmd", action="append", required=True, metavar="COMMAND",
                        help="command line to time (repeat the option to compare several)")
    parser.add_argument("--seconds", type=float, default=5.0,
                        help="stop when no new minimum has appeared for this long (default 5)")
    parser.add_argument("--max-runs", type=int, default=10_000, help="upper limit on runs per command")
    parser.add_argument("--min-runs", type=int, default=5, help="lower limit on runs per command")
    parser.add_argument("--warmup", type=int, default=1, help="untimed runs per command first (default 1)")
    parser.add_argument("--bytes", type=int, default=0,
                        help="bytes processed per run; adds a throughput column")
    parser.add_argument("--shell", action="store_true", help="run commands through the shell")
    args = parser.parse_args(argv)

    results = [Result(command) for command in args.cmd]

    for result in results:
        for _ in range(args.warmup):
            subprocess.run(result.command if args.shell else result.argv, shell=args.shell,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

    last_improvement = time.monotonic()
    runs = 0
    while runs < args.max_runs:
        for result in results:
            if result.run_once(args.shell):
                last_improvement = time.monotonic()
        runs += 1
        if runs >= args.min_runs and time.monotonic() - last_improvement >= args.seconds:
            break

    base = results[0].min_ns
    for result in results:
        times = result.times_ns
        line = (f"min {format_ms(result.min_ns)}  median {format_ms(statistics.median(times))}  "
                f"mean {format_ms(statistics.fmean(times))}  max {format_ms(max(times))}  runs {len(times):>5}")
        if args.bytes:
            line += f"  {args.bytes / result.min_ns:8.3f} GB/s"
        if len(results) > 1:
            line += f"  {base / result.min_ns:6.2f}x vs first"
        print(f"{line}  | {result.command}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
