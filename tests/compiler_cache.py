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
        self.root = Path(self.temporary.name)
        self.env = {k: v for k, v in os.environ.items() if not k.startswith("CCACHE_")}
        config = self.root / "ccache.conf"
        config.write_text("max_size = 32M\n")
        self.env.update(CCACHE_DIR=str(self.root / "cache"), CCACHE_CONFIGPATH=str(config))
        (self.root / "CMakeLists.txt").write_text(f'''cmake_minimum_required(VERSION 3.28)
project(CacheFixture LANGUAGES C CXX)
include("{MODULE.as_posix()}")
file(WRITE "${{CMAKE_BINARY_DIR}}/launchers.txt"
    "${{CMAKE_C_COMPILER_LAUNCHER}}\\n${{CMAKE_CXX_COMPILER_LAUNCHER}}\\n")
add_executable(sample main.cpp answer.c)
''')
        (self.root / "answer.c").write_text("int answer(void) { return 42; }\n")
        (self.root / "main.cpp").write_text('extern "C" int answer(void);\nint main() { return answer() == 42 ? 0 : 1; }\n')

    def run_command(self, *args):
        result = subprocess.run(args, env=self.env, capture_output=True, text=True, timeout=60)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        return result.stdout

    def configure(self, *options):
        build = self.root / "build"
        self.run_command("cmake", "-S", str(self.root), "-B", str(build), "-G", "Ninja", *options)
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

    @unittest.skipUnless(shutil.which("ccache"), "ccache is optional")
    def test_warm_c_and_cpp_rebuild(self):
        launchers = self.configure()
        self.assertTrue(all(Path(p).name.startswith("ccache") for p in launchers))
        build = self.root / "build"
        self.run_command("cmake", "--build", str(build), "--target", "sample")
        def hits():
            rows = self.run_command("ccache", "--print-stats").splitlines()
            return sum(int(row.split()[1]) for row in rows if row.split()[0] in
                       {"direct_cache_hit", "preprocessed_cache_hit"})
        before = hits()
        self.run_command("cmake", "--build", str(build), "--clean-first", "--target", "sample")
        self.assertGreaterEqual(hits() - before, 2)
        self.run_command(str(build / ("sample.exe" if os.name == "nt" else "sample")))
        self.assertEqual(self.configure("-DHACKER_ELITE_COMPILER_CACHE=OFF"), ["", ""])


if __name__ == "__main__":
    unittest.main()
