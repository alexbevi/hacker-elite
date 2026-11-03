# SPDX-License-Identifier: GPL-3.0-or-later

import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


class ScriptProbe(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix="hacker élite Lua ")
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.script = self.root / "source é.lua"
        self.script.write_text(
            "return {run=function(value) return value end}", encoding="utf-8"
        )
        self.arguments = self.root / "arguments.json"
        self.arguments.write_text("[]", encoding="utf-8")

    def invoke(self, entry="run"):
        return subprocess.run(
            [PROBE, str(self.script), entry, str(self.arguments)],
            cwd=self.root,
            capture_output=True,
            encoding="utf-8",
            timeout=15,
        )

    def test_relocated_source_and_primitives(self):
        for kind, value in [
            ("nil", None),
            ("boolean", True),
            ("integer", 9223372036854775807),
            ("integer", -9223372036854775808),
            ("number", 1.25),
            ("string", "Zoë\0{literal}%s"),
        ]:
            self.arguments.write_text(
                json.dumps([{"kind": kind, "value": value}], ensure_ascii=False),
                encoding="utf-8",
            )
            result = self.invoke()
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(json.loads(result.stdout), {"kind": kind, "value": value})
        self.script.write_text(
            "local n=0; return {run=function() n=n+1; return n end}", encoding="utf-8"
        )
        self.arguments.write_text("[]", encoding="utf-8")
        for _ in range(2):
            self.assertEqual(json.loads(self.invoke().stdout)["value"], 1)

    def test_errors_and_input_bounds(self):
        for arguments in [
            "{}",
            "[{}]",
            '[{"kind":"integer","value":18446744073709551615}]',
            '[{"kind":"integer","value":-9223372036854775809}]',
            "[NaN]",
            "[" + ",".join("0" for _ in range(17)) + "]",
        ]:
            self.arguments.write_text(arguments, encoding="utf-8")
            self.assertEqual(self.invoke().returncode, 1)
        self.arguments.write_text("[]", encoding="utf-8")
        for source, message in [
            (b"\x1bLua", "binary"),
            (b"while true do end", "instruction limit"),
            (b"return {run=function() while true do end end}", "instruction limit"),
            (
                b"return {run=function() return string.rep('x',67108864) end}",
                "heap limit",
            ),
        ]:
            self.script.write_bytes(source)
            result = self.invoke()
            self.assertEqual(result.returncode, 1)
            self.assertIn(message, result.stderr)
            self.assertIn("source é.lua", result.stderr)
        self.script.write_text(
            "return {run=function() return true end}", encoding="utf-8"
        )
        result = self.invoke("missing")
        self.assertEqual(result.returncode, 1)
        self.assertIn("export 'missing'", result.stderr)
        self.script.write_bytes(b" " * (1024 * 1024 + 1))
        self.assertEqual(self.invoke().returncode, 1)


if __name__ == "__main__":
    PROBE = str(Path(sys.argv.pop(1)).resolve())
    unittest.main()
