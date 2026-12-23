# SPDX-License-Identifier: GPL-3.0-or-later
"""Uplink administration journeys through the shared Desktop fixture."""
import subprocess
import sys
from pathlib import Path

for name in ("administration", "administration-denied", "administration-custom",
             "administration-cypher-failure", "administration-menu-failure",
             "administration-logs-failure", "administration-files-failure",
             "administration-security", "administration-security-wide",
             "administration-security-empty", "administration-stale"):
    subprocess.run([sys.executable, str(Path(__file__).with_name("internal_services.py")),
                    *sys.argv[1:4], "--scenario", name, *sys.argv[4:]], check=True, timeout=150)
