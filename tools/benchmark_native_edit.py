# SPDX-License-Identifier: GPL-3.0-or-later
"""Time one incremental source edit in a disposable engine-only checkout."""

import os
import statistics
import subprocess
import sys
import time
from pathlib import Path


def measure(directory):
    cache = (directory / "CMakeCache.txt").read_text().splitlines()
    source = Path(next(line.split("=", 1)[1] for line in cache if line.startswith("CMAKE_HOME_DIRECTORY:")))
    path = (source / "src/engine/application.cpp").resolve()
    scratch = Path(__file__).resolve().parents[1] / "build"
    if "PACK_ENGINE_ONLY:BOOL=ON" not in cache or scratch not in path.parents:
        raise ValueError("Configure PACK_ENGINE_ONLY with a disposable source copy under build/")
    original = path.read_bytes()
    edited = original.replace(b'"Invalid command"', b'"Invalid command."')
    if edited == original:
        raise ValueError("Expected command diagnostic missing")

    build = ["cmake", "--build", directory, "--target", "pack-engine", "--parallel", "2"]
    test = ["ctest", "--test-dir", directory, "-R", "^pack-engine-contract$", "--no-tests=error", "--output-on-failure"]
    environment = dict(os.environ, CCACHE_DISABLE="1")
    subprocess.run(build, env=environment, check=True)
    trials = []
    try:
        for index in range(6):
            start = time.perf_counter()
            path.write_bytes(edited if index % 2 == 0 else original)
            subprocess.run(build, env=environment, check=True)
            built = time.perf_counter()
            subprocess.run(test, env=environment, check=True)
            passed = time.perf_counter()
            if index:
                trials.append((built - start, passed - built, passed - start))
    finally:
        if path.read_bytes() == edited:
            path.write_bytes(original)

    print("Build, test and total seconds")
    for row in [*trials, map(statistics.median, zip(*trials))]:
        print(" ".join(f"{value:.3f}" for value in row))


if __name__ == "__main__":
    measure(Path(sys.argv[1]).resolve())
