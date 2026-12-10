# SPDX-License-Identifier: GPL-3.0-or-later
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

TOOL = Path(__file__).resolve().parents[1] / 'tools/replay_job.py'


class ReplayJob(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.checkpoint = self.root / 'input checkpoint'
        self.checkpoint.write_bytes(b'original')

    def start(self, script, *arguments):
        output = subprocess.check_output([sys.executable, TOOL, 'start', '--jobs', self.root,
                                          '--checkpoint', self.checkpoint, '--', sys.executable,
                                          '-c', script, *arguments], text=True)
        return Path(output.strip())

    def result(self, action, job, code=0):
        run = subprocess.run([sys.executable, TOOL, action, job], capture_output=True, text=True, timeout=10)
        self.assertEqual(run.returncode, code, run.stdout + run.stderr)
        return json.loads(run.stdout)

    def test_background_completion(self):
        import os
        gate = self.root / 'gate'
        os.mkfifo(gate)
        job = self.start('import sys; print(open(sys.argv[1]).read())', gate)
        self.assertEqual(self.result('status', job)['state'], 'running')
        gate.write_text('finished replay')
        self.assertEqual(self.result('wait', job)['state'], 'finished')
        self.assertEqual((job / 'trace.log').read_text().strip(), 'finished replay')

    def test_failed_command_and_changed_input(self):
        job = self.start('raise SystemExit(7)')
        self.assertEqual(self.result('wait', job, 1)['exit_code'], 7)
        job = self.start('from pathlib import Path; import sys; Path(sys.argv[1]).write_text("new")', self.checkpoint)
        self.assertIn('checkpoint changed', self.result('wait', job, 1)['error'])

    def test_interrupted_worker(self):
        job = self.start('import os, signal; os.kill(os.getppid(), signal.SIGKILL)')
        self.assertIn('without a result', self.result('wait', job, 1)['error'])


if __name__ == '__main__':
    unittest.main()
