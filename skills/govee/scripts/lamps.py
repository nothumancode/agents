"""Discover Govee lights and keep household preferences outside the skill."""

import argparse
import fcntl
import json
import os
import subprocess
import tempfile
from contextlib import contextmanager
from pathlib import Path


def nonempty(value):
    if not value.strip():
        raise argparse.ArgumentTypeError("Expected a nonempty value")
    return value


def arguments():
    parser = argparse.ArgumentParser(prog="govee")
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("lamps", help="List current lights with their saved preferences")
    lamp = commands.add_parser(
        "lamp", help="Resolve one live light with capabilities",
        description="Use a selector, the optional GOVEE_LAMP_ID (SKU/DEVICE), or the sole live light.",
    )
    selector = lamp.add_mutually_exclusive_group()
    for field in ("id", "name", "room"):
        selector.add_argument("--" + field, type=nonempty)
    save = commands.add_parser("remember", help="Save a confirmed room or named preset locally")
    save.add_argument("id", metavar="SKU/DEVICE")
    save.add_argument("--room", type=nonempty)
    save.add_argument("--preset", nargs=2, metavar=("NAME", "SETTINGS_JSON"), type=nonempty)
    args = parser.parse_args()
    if args.command == "remember" and not (args.room or args.preset):
        save.error("Specify --room or --preset")
    return args


@contextmanager
def index():
    root = Path(os.environ.get("XDG_STATE_HOME") or Path.home() / ".local" / "state")
    path = root / "govee" / "lamps.json"
    path.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    # Serialize read-modify-write across agents, even when replacing the file.
    directory = os.open(path.parent, os.O_RDONLY)
    try:
        fcntl.flock(directory, fcntl.LOCK_EX)
        try:
            original = path.read_text(encoding="utf-8")
            data = json.loads(original)
        except FileNotFoundError:
            original = None
            data = {"version": 1, "lamps": {}}
        if not (isinstance(data, dict) and data.get("version") == 1
                and isinstance(data.get("lamps"), dict)):
            raise ValueError(f"Unrecognized lamp index at {path}")
        for item in data["lamps"].values():
            if not (isinstance(item, dict) and isinstance(item.get("settings"), dict)
                    and isinstance(item.get("room"), (str, type(None)))):
                raise ValueError(f"Invalid lamp entry at {path}")
        yield data["lamps"]
        updated = json.dumps(data, indent=2, ensure_ascii=False, allow_nan=False) + "\n"
        if updated != original:
            tmp = tempfile.NamedTemporaryFile(dir=path.parent, delete=False)
            try:
                with tmp:
                    tmp.write(updated.encode("utf-8"))
                os.replace(tmp.name, path)
            finally:
                Path(tmp.name).unlink(missing_ok=True)
    finally:
        os.close(directory)


def discover():
    result = subprocess.run([str(Path(__file__).with_name("govee")), "devices"],
                            stdout=subprocess.PIPE, check=True)
    response = json.loads(result.stdout)
    devices = response.get("data") if isinstance(response, dict) else None
    if not isinstance(devices, list):
        raise ValueError("Missing device list in Govee response")
    live = {}
    for device in devices:
        if not isinstance(device, dict):
            raise ValueError("Invalid device in Govee response")
        if device.get("type") != "devices.types.light":
            continue
        if not all(isinstance(device.get(k), str) and device[k].strip() for k in ("sku", "device")):
            raise ValueError("Light is missing a SKU or device ID")
        key = f"{device['sku']}/{device['device']}"
        if key in live:
            raise ValueError("Duplicate light identifier in discovery")
        live[key] = device
    return live


def refresh(live):
    # Keep preferences across renames and temporary absences. Only return live IDs.
    rows = []
    with index() as saved:
        for key, device in live.items():
            entry = saved.setdefault(key, {"room": None, "settings": {}})
            entry["deviceName"] = device.get("deviceName") or ""
            rows.append({
                "id": key, "sku": device["sku"], "device": device["device"],
                "deviceName": entry["deviceName"], "room": entry["room"], "settings": entry["settings"],
            })
    return rows


def remember(args):
    with index() as saved:
        if args.id not in saved:
            raise ValueError("Unknown lamp ID. Run 'govee lamps' and copy its id.")
        entry = saved[args.id]
        if args.room:
            entry["room"] = args.room.strip()
        if args.preset:
            name, raw = args.preset
            settings = json.loads(raw)
            if not isinstance(settings, dict) or not settings:
                raise ValueError("Preset settings must be a nonempty JSON object")
            entry["settings"][name.strip()] = settings
        return {"id": args.id, **entry}


def resolve(args, rows):
    if args.name:
        rows = [r for r in rows if r["deviceName"] == args.name]
    elif args.room:
        rows = [r for r in rows if (r["room"] or "").casefold() == args.room.strip().casefold()]
    else:
        key = args.id or os.environ.get("GOVEE_LAMP_ID", "").strip()
        if key:
            rows = [r for r in rows if r["id"] == key]
    if len(rows) != 1:
        raise ValueError(f"Matched {len(rows)} lights. Run 'govee lamps' and select a unique live ID.")
    return rows[0]


def main():
    args = arguments()
    if args.command == "remember":
        return remember(args)
    live = discover()
    rows = refresh(live)
    if args.command == "lamps":
        return rows
    row = resolve(args, rows)
    return {**live[row["id"]], **row}


if __name__ == "__main__":
    try:
        print(json.dumps(main(), indent=2, ensure_ascii=False))
    except subprocess.CalledProcessError as error:
        raise SystemExit(error.returncode)
    except (OSError, ValueError) as error:
        raise SystemExit(f"govee: {error}")
