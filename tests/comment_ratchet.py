# SPDX-License-Identifier: GPL-3.0-or-later
"""Check C/C++ comment recognition and baseline ratcheting."""

from contextlib import redirect_stderr, redirect_stdout
from hashlib import sha256
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tools.comment_ratchet import BASELINE, SPDX, check, comment_spans


class CommentRatchet(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.baseline = self.root / BASELINE
        self.baseline.parent.mkdir()

    def run_check(self, prune=False):
        with redirect_stderr(io.StringIO()) as errors, redirect_stdout(io.StringIO()):
            return check(self.root, prune), errors.getvalue()

    def test_comment_tokens_and_physical_lines(self):
        source = (
            '#include <a//b.h>\n'
            'const auto url = "https://example.test/*path*/";\n'
            "const auto ch = '\\''; // trailing\n"
            "int n = 1'000 /* middle */ + 2'000;\n"
            'auto raw = u8R"tag(\n/* raw */ )ta\\\ng" // raw also\n)tag";\n'
            '/\\\n/ spliced \\\nline\n'
            '/* block */\\\nint next;\n'
        )
        self.assertEqual(
            [source[start:end] for start, end in comment_spans(source)],
            ["// trailing", "/* middle */", "/\\\n/ spliced \\\nline", "/* block */"],
        )

    def test_allowance_is_tied_to_file_and_count(self):
        legacy = "// old reason"
        digest = sha256(legacy.encode()).hexdigest()
        allowed = {"first.cpp": {digest: 1}, "second.h": {}}
        self.baseline.write_text(json.dumps(allowed))
        first = self.root / "first.cpp"
        second = self.root / "second.h"
        first.write_text(f"{SPDX}\n{legacy}\n")
        second.write_text(f"{SPDX}\n")
        self.assertEqual(self.run_check(), (0, ""))

        first.write_text(f"{SPDX}\n{legacy}\n{legacy}\n")
        result, errors = self.run_check(prune=True)
        self.assertEqual(result, 1)
        self.assertIn("first.cpp:3: new or edited comment", errors)
        self.assertEqual(json.loads(self.baseline.read_text()), allowed)

        first.write_text(f"{SPDX}\n// changed reason\n")
        self.assertIn("first.cpp:2: new or edited comment", self.run_check()[1])

        first.write_text(f"{SPDX}\n")
        second.write_text(f"{SPDX}\n{legacy}\n")
        self.assertIn("second.h:2: new or edited comment", self.run_check()[1])

        second.write_text(f"{SPDX}\n{SPDX}\n")
        self.assertIn("second.h:2: new or edited comment", self.run_check()[1])

        second.write_text(f"{SPDX}\n")
        self.assertIn("--prune", self.run_check()[1])
        self.assertEqual(self.run_check(prune=True), (0, ""))
        self.assertEqual(json.loads(self.baseline.read_text()), {"first.cpp": {}, "second.h": {}})
        first.write_text(f"{SPDX}\n{legacy}\n")
        self.assertIn("first.cpp:2: new or edited comment", self.run_check()[1])


if __name__ == "__main__":
    unittest.main()
