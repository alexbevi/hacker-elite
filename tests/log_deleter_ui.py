# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise log targeting and publication through the Desktop controls."""
from pathlib import Path
import subprocess
import sys

if __name__ == "__main__":
    for scenario in ("logs-deleter", "logs-deleter-layout", "logs-deleter-burst", "logs-deleter-v4",
                     "logs-deleter-fallback", "logs-deleter-proxy", "logs-deleter-bad-caption",
                     "logs-deleter-replacement-bad-caption", "logs-deleter-notice-failure-bad-caption"):
        result = subprocess.run([sys.executable, str(Path(__file__).with_name("internal_services.py")),
                                 *sys.argv[1:4], "--scenario", scenario, "--trace-logging", "--test-machine"],
                                capture_output=True, text=True, timeout=180)
        assert result.returncode == 0, scenario + ": " + result.stdout + result.stderr
        print(scenario + " passed")
