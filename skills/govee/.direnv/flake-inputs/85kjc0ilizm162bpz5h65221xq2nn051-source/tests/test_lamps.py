"""Exercise the CLI with a temporary household and an offline discovery endpoint."""

import json
import os
import subprocess
import tempfile
import unittest
from pathlib import Path


CLI = Path(__file__).absolute().parents[1] / "scripts" / "govee"
DESK = {"type": "devices.types.light", "sku": "H0001", "device": "AA:01",
        "deviceName": "Desk", "capabilities": [{"instance": "brightness"}]}
TWIN = dict(DESK, device="AA:02")
FAN = dict(DESK, type="devices.types.fan", device="BB:01")


class LampCommands(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        root = Path(directory.name)
        self.index = root / "govee" / "lamps.json"
        curl = root / "curl"
        curl.write_text("""#!/bin/sh
case "$*" in
  *offline-key*) exit 11 ;;
  */user/devices) printf '%s\\n' "$DISCOVERY" ;;
  *) exit 12 ;;
esac
""")
        curl.chmod(0o700)
        self.env = {"PATH": f"{root}:{os.environ['PATH']}", "HOME": str(root),
                    "XDG_STATE_HOME": str(root), "GOVEE_API_KEY": "offline-key"}
        self.devices(DESK, FAN)

    def devices(self, *items):
        self.env["DISCOVERY"] = json.dumps({"code": 200, "data": items})

    def cli(self, *args, error=None):
        result = subprocess.run([str(CLI), *args], env=self.env, text=True, capture_output=True)
        if error:
            self.assertNotEqual(result.returncode, 0)
            self.assertIn(error, result.stderr)
            return
        self.assertEqual(result.returncode, 0, result.stderr)
        return json.loads(result.stdout)

    def test_discover_without_default(self):
        self.assertEqual(len(self.cli("devices")["data"]), 2)
        lamp, = self.cli("lamps")
        self.assertEqual(lamp["id"], "H0001/AA:01")
        self.assertIsNone(lamp["room"])
        self.assertEqual(lamp["settings"], {})
        self.assertEqual(self.cli("lamp")["capabilities"], DESK["capabilities"])
        self.assertEqual(self.index.stat().st_mode & 0o777, 0o600)
        self.assertNotIn("offline-key", self.index.read_text())
        self.assertNotIn("capabilities", self.index.read_text())
        del self.env["GOVEE_API_KEY"]
        self.cli("lamps", error="GOVEE_API_KEY")
        self.cli("remember", lamp["id"], "--room", "Study")

    def test_ambiguous_targets_and_explicit_overrides(self):
        self.devices(DESK, TWIN)
        self.cli("lamp", error="Matched 2")
        self.env["GOVEE_LAMP_ID"] = "H0001/AA:02"
        self.assertEqual(self.cli("lamp")["device"], "AA:02")
        self.cli("lamp", "--name", "Desk", error="Matched 2")
        self.cli("lamp", "--room", "Study", error="Matched 0")
        self.cli("remember", "H0001/AA:01", "--room", "Study")
        self.assertEqual(self.cli("lamp", "--room", "study")["device"], "AA:01")
        self.cli("remember", "H0001/AA:02", "--room", "Study")
        self.cli("lamp", "--room", "Study", error="Matched 2")
        self.assertEqual(self.cli("lamp", "--id", "H0001/AA:01")["device"], "AA:01")
        self.devices(DESK)
        self.cli("lamp", error="Matched 0")
        self.assertEqual(self.cli("lamp", "--name", "Desk")["device"], "AA:01")

    def test_rename_absence_and_replacement(self):
        key = self.cli("lamp")["id"]
        self.cli("remember", key, "--room", "Study", "--preset", "read", '{"brightness":70}')
        self.cli("remember", key, "--preset", "work", '{"brightness":90}')
        self.devices()
        self.assertEqual(self.cli("lamps"), [])
        self.cli("lamp", "--id", key, error="Matched 0")
        self.devices(dict(DESK, deviceName="New name"), TWIN)
        saved = self.cli("lamp", "--room", "Study")
        self.assertEqual(saved["deviceName"], "New name")
        self.assertEqual(saved["settings"], {"read": {"brightness": 70}, "work": {"brightness": 90}})
        self.assertEqual(self.cli("lamp", "--name", "Desk")["settings"], {})

    def test_failures_preserve_data(self):
        key = self.cli("lamp")["id"]
        before = self.index.read_bytes()
        self.cli("remember", key, "--room", "Study", "--preset", "bad", "[]", error="JSON object")
        self.cli("remember", "H0001", "--room", "Study", error="Unknown lamp ID")
        self.env["DISCOVERY"] = '{"code":401,"data":[]}'
        self.cli("lamps", error="Govee error 401")
        self.assertEqual(self.index.read_bytes(), before)
        self.devices(DESK)
        self.index.write_text("broken")
        self.cli("lamps", error="govee:")
        self.assertEqual(self.index.read_text(), "broken")


if __name__ == "__main__":
    unittest.main()
