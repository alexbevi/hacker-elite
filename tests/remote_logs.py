# SPDX-License-Identifier: GPL-3.0-or-later
"""Run focused Logs journeys through Desktop's real connection and UserID gates."""
from pathlib import Path
import subprocess
import sys

if __name__ == "__main__":
    binary, data, base = (str(Path(p).resolve()) for p in sys.argv[1:4])
    driver = Path(__file__).with_name("internal_services.py")
    for scenario in ["logs", "logs-fallback", "logs-entry-failure", "logs-denied"]:
        subprocess.run([sys.executable,str(driver),binary,data,base,"--scenario",scenario,"--trace-logging","--test-machine"],
                       check=True,timeout=90)
    print("Remote Logs native rows/actions, fallback, selected denial and failed-view rollback passed")
