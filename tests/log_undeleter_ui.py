# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise log recovery targeting and publication through the Desktop controls."""
from pathlib import Path
import subprocess
import sys

if __name__ == "__main__":
    for scenario in ("logs-undeleter", "logs-undeleter-layout", "logs-undeleter-burst", "logs-undeleter-proxy",
                     "logs-undeleter-bad-caption", "logs-undeleter-fallback", "logs-undeleter-custom"):
        result = subprocess.run([sys.executable, str(Path(__file__).with_name("internal_services.py")),
                                 *sys.argv[1:4], "--scenario", scenario, "--trace-logging", "--test-machine"],
                                capture_output=True, text=True, timeout=180)
        assert result.returncode == 0, scenario + ": " + result.stdout + result.stderr
        print(scenario + " passed")
