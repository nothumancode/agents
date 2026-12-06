# Dependency checks by ecosystem

General engineering practice `[GE]`. Tool names, flags and "available since" versions change. Run the command; do not trust this table over the tool's own output. Version notes are from knowledge current to 2026 and are marked "check".

Contents: Verify before you import · Python · JavaScript and TypeScript · Rust · Go · Swift · C and C++

## Verify before you import

For any package you did not find already installed in the project:

1. Query the registry for the exact name (commands below). No result means the package does not exist: do not guess a similar name.
2. Check the latest release date and the repository link.
3. Install it, then read the real API from the installed source or type definitions. Do not write calls from memory.
4. Pin the version in the lock file.

Similar-looking names are a known supply-chain attack route. If the name you had in mind is absent and a near-match exists, treat the near-match as untrusted until verified.

## Python

| Task | Command |
|---|---|
| Does it exist, which versions | `python3 -m pip index versions NAME` (check: marked experimental) or fetch `https://pypi.org/pypi/NAME/json` |
| What is installed | `python3 -m pip show NAME` |
| Transitive tree | `uv tree` or `pipdeptree` if available; `python3 -m pip install --dry-run --report - NAME` |
| Why is it here | `uv tree --invert --package NAME` or `pipdeptree -r -p NAME` |

Standard library covers: `argparse`, `json`, `csv`, `sqlite3`, `urllib.request`/`http.client`, `dataclasses`, `pathlib`, `subprocess`, `logging`, `unittest`, `tomllib` (3.11+), `zoneinfo` (3.9+), `statistics`, `itertools`, `functools`, `concurrent.futures`, `asyncio`, `re`, `hashlib`, `secrets`, `uuid`, `datetime`, `enum`, `typing`, `tempfile`, `shutil`, `zipfile`, `gzip`.

Often unnecessary: a CLI framework for three flags; an HTTP client for one GET in a script; a "utils" package for one function; a config library where `tomllib` or `json` is enough.

## JavaScript and TypeScript

| Task | Command |
|---|---|
| Does it exist, latest version | `npm view NAME version` |
| Release dates | `npm view NAME time --json` |
| Transitive tree | `npm ls --all` |
| Why is it here | `npm explain NAME` |
| Install size and count | `npm install --dry-run NAME` |

Built into current Node and browsers (check your minimum version): `fetch`, `URL`, `AbortController`, `structuredClone`, `crypto.randomUUID`, `Intl`, `node:test`, `node:assert`, `node:fs/promises` (`mkdir` and `rm` with `recursive`), `node:util` (`parseArgs`), `node --watch`, `node --env-file`, array methods (`flat`, `flatMap`, `at`, `findLast`, `toSorted`), `Object.fromEntries`, `Object.groupBy`.

Often unnecessary: single-function utility packages; a fetch polyfill; a UUID package; a recursive-delete package; a general utility library for two functions; a state-management library for one component's state.

## Rust

| Task | Command |
|---|---|
| Does it exist | `cargo search NAME --limit 5` or `cargo info NAME` (check: newer Cargo) |
| Transitive tree | `cargo tree` |
| Duplicated versions | `cargo tree -d` |
| Why is it here | `cargo tree -i NAME` |

Reduce surface with `default-features = false` and explicit features.

Standard library covers: collections, `std::fs`, `std::io` (`BufReader`, `BufWriter`), `std::process`, `std::thread`, channels, `std::sync` (`OnceLock`, `LazyLock` in recent versions; check), `std::time`, `std::env::args`, `std::hint::black_box`.

Often unnecessary: a lazy-static crate for one global; an iterator-extension crate for one adaptor; an error-derive crate for one error enum; an async runtime in a program with no concurrent I/O; a CLI crate for two flags.

## Go

| Task | Command |
|---|---|
| Does it exist, which versions | `go list -m -versions MODULE` |
| Transitive graph | `go mod graph` |
| Why is it here | `go mod why -m MODULE` |
| Remove unused | `go mod tidy` |

Standard library covers: `net/http` (client, server, routing with methods and wildcards in recent versions; check), `encoding/json`, `database/sql`, `log/slog`, `slices`, `maps`, `testing` (benchmarks and fuzzing), `flag`, `embed`, `html/template`, `context`, `sync`, `errors`, `time`, `crypto/*`.

A Go proverb (Rob Pike) states the same principle: a little copying is better than a little dependency.

Often unnecessary: a router for a handful of routes; an assertion library for tests; a logging library; a CLI framework for a few flags.

## Swift

| Task | Command |
|---|---|
| Resolved dependencies | `swift package show-dependencies` |
| Update and pin | `swift package resolve`; commit `Package.resolved` |

Foundation and the standard library cover: JSON (`Codable`), networking (`URLSession`), dates, files, regular expressions, concurrency (`async`/`await`, actors), collections. Check that a package still exists at its repository URL and has recent tags before adding it.

Often unnecessary: a networking wrapper around `URLSession`; a JSON library; a reactive framework for one data flow.

## C and C++

There is no central registry, so "exists" means: the source is at a known upstream URL, at a tagged release, with a licence file.

- Prefer the platform and the standard library, then small single-file libraries vendored into the tree with their licence, then system packages.
- Record upstream URL and version for anything vendored.
- A dependency that brings its own build system multiplies build complexity; weigh that.
- Muratori's refterm goes further and builds without the C runtime library. That is a demonstration of how little is required, not a default to copy.
