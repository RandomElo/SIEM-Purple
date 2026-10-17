"""Run the lab's shell scripts against fake commands (shims) and read back
exactly what they called. Lets us test the bash payloads, deploy.sh,
ensure_shared.sh and run_scenario.py without a real Docker or network.
"""

import os
import stat
import subprocess
import tempfile
from pathlib import Path

LAB_DIR = Path(__file__).resolve().parents[1]

# A shim that just records "<name> <args>" to $SHIM_LOG and exits 0.
_LOGGER = '#!/usr/bin/env bash\necho "$(basename "$0") $*" >> "$SHIM_LOG"\nexit 0\n'

# docker needs a little behaviour: `inspect` fails (so ensure_shared creates),
# `hostname` prints an IP (so run_scenario reads an attacker IP).
_DOCKER = """#!/usr/bin/env python3
import os, sys
open(os.environ["SHIM_LOG"], "a").write("docker " + " ".join(sys.argv[1:]) + "\\n")
args = sys.argv[1:]
if "inspect" in args:
    sys.exit(int(os.environ.get("DOCKER_INSPECT_RC", "1")))
if "hostname" in args:
    print("10.10.0.99")
sys.exit(0)
"""

SHIMMED = ("docker", "curl", "ssh", "sshpass", "nmap", "nc", "crontab", "gobuster")


class ShimEnv:
    """Context manager: temp bin of shims on PATH + a shared call log."""

    def __init__(self, inspect_rc: int = 1):
        self._tmp = tempfile.TemporaryDirectory()
        self.dir = Path(self._tmp.name)
        self.bin = self.dir / "bin"
        self.bin.mkdir()
        self.log = self.dir / "calls.log"
        for name in SHIMMED:
            script = _DOCKER if name == "docker" else _LOGGER
            path = self.bin / name
            path.write_text(script, encoding="utf-8")
            path.chmod(path.stat().st_mode | stat.S_IEXEC | stat.S_IXGRP | stat.S_IXOTH)
        self.env = dict(os.environ)
        self.env["PATH"] = f"{self.bin}:{self.env['PATH']}"
        self.env["SHIM_LOG"] = str(self.log)
        self.env["DOCKER_INSPECT_RC"] = str(inspect_rc)

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self._tmp.cleanup()

    def run(self, *args, cwd=LAB_DIR):
        return subprocess.run(
            list(args), cwd=cwd, env=self.env, capture_output=True, text=True
        )

    def calls(self) -> str:
        return self.log.read_text(encoding="utf-8") if self.log.exists() else ""
