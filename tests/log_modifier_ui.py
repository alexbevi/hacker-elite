# SPDX-License-Identifier: GPL-3.0-or-later
"""Drive the installed Log Modifier through Desktop targeting and publication."""
from pathlib import Path
import subprocess
import sys

if __name__ == "__main__":
    driver = Path(__file__).with_name("internal_services.py")
    for suffix in ("", "-custom", "-proxy", "-bad-caption", "-bad-progress", "-stale", "-close", "-keep-editor", "-layout", "-retained", "-target-denied"):
        subprocess.run([sys.executable, str(driver), *sys.argv[1:4], "--test-machine",
                        "--scenario", "logs-modifier" + suffix], check=True, timeout=150)
