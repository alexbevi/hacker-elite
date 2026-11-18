"""Check optional cache selection and real recompilation without game dependencies."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


MODULE = Path(__file__).resolve().parents[1] / "cmake/CompilerCache.cmake"


@unittest.skipUnless(shutil.which("cmake") and shutil.which("ninja"), "needs CMake and Ninja")
class CompilerCache(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="he compiler cache ")
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name).resolve()
        self.env = {k: v for k, v in os.environ.items() if not k.startswith("CCACHE_")}
        config = self.root / "ccache.conf"
        config.write_text("max_size = 32M\n")
        self.env.update(CCACHE_DIR=str(self.root / "cache"), CCACHE_CONFIGPATH=str(config))
        self.source = self.root / "checkout A"
        self.source.mkdir()
        (self.source / "CMakeLists.txt").write_text(f'''cmake_minimum_required(VERSION 3.28)
project(CacheFixture LANGUAGES C CXX)
include("{MODULE.as_posix()}")
file(WRITE "${{CMAKE_BINARY_DIR}}/launchers.txt"
    "${{CMAKE_C_COMPILER_LAUNCHER}}\\n${{CMAKE_CXX_COMPILER_LAUNCHER}}\\n")
add_executable(sample main.cpp answer.c)
target_include_directories(sample PRIVATE "${{CMAKE_CURRENT_SOURCE_DIR}}/include")
''')
        (self.source / "include").mkdir()
        (self.source / "include/value.h").write_text("#define ANSWER 42\n")
        (self.source / "answer.c").write_text('#include "value.h"\nint answer(void) { return ANSWER; }\n')
        (self.source / "main.cpp").write_text('''#include <cstdio>
extern "C" int answer(void);
int main() { std::printf("%d\\n", answer()); }
''')

    def run_command(self, *args):
        result = subprocess.run(args, env=self.env, capture_output=True, text=True, timeout=60)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        return result.stdout

    def configure(self, *options, source=None):
        source = source or self.source
        build = source / "build/dev"
        self.run_command("cmake", "-S", str(source), "-B", str(build), "-G", "Ninja",
                         "-DCMAKE_BUILD_TYPE=Debug", *options)
        return (build / "launchers.txt").read_text().splitlines()

    def test_disabled_and_unavailable(self):
        self.assertEqual(self.configure("-DHACKER_ELITE_COMPILER_CACHE=OFF"), ["", ""])
        # Empty is an explicit find_program result, so the host's installation is ignored.
        self.assertEqual(self.configure("-DHACKER_ELITE_COMPILER_CACHE=ON",
                                        "-DHACKER_ELITE_CCACHE_PROGRAM="), ["", ""])

    @unittest.skipUnless(shutil.which("ccache"), "ccache is optional")
    def test_preserves_explicit_launchers(self):
        self.assertEqual(self.configure("-DCMAKE_C_COMPILER_LAUNCHER=custom-launcher",
                                        "-DCMAKE_CXX_COMPILER_LAUNCHER="), ["custom-launcher", ""])

    def cache_counts(self):
        rows = dict(line.split() for line in self.run_command("ccache", "--print-stats").splitlines())
        hits = int(rows["direct_cache_hit"]) + int(rows["preprocessed_cache_hit"])
        return hits, int(rows["cache_miss"])

    @unittest.skipUnless(os.name != "nt" and shutil.which("ccache"), "needs Unix-style ccache")
    def test_debug_objects_are_reused_across_checkouts(self):
        other = self.root / "checkout B"
        shutil.copytree(self.source, other)
        first_build = self.source / "build/dev"
        second_build = other / "build/dev"
        self.configure()
        self.configure(source=other)
        self.run_command("cmake", "--build", str(first_build), "--target", "sample")
        hits, misses = self.cache_counts()
        self.run_command("cmake", "--build", str(second_build), "--target", "sample")
        self.assertEqual(self.cache_counts(), (hits + 2, misses))
        self.assertEqual(self.run_command(str(second_build / "sample")).strip(), "42")

        (other / "include/value.h").write_text("#define ANSWER 7\n")
        self.run_command("cmake", "--build", str(second_build), "--target", "sample")
        self.assertEqual(self.cache_counts(), (hits + 2, misses + 1))
        self.assertEqual(self.run_command(str(second_build / "sample")).strip(), "7")
        self.assertEqual(self.run_command(str(first_build / "sample")).strip(), "42")
        self.assertEqual(self.configure("-DHACKER_ELITE_COMPILER_CACHE=OFF"), ["", ""])


if __name__ == "__main__":
    unittest.main()
