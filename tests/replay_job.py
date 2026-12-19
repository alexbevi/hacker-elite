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

    def find(self, checkpoint=None):
        return json.loads(subprocess.check_output([sys.executable, TOOL, 'find', '--jobs', self.root,
                                                   '--checkpoint', checkpoint or self.checkpoint], timeout=10))

    def test_find_distinguishes_paths_and_changed_checkpoints(self):
        first = self.start('pass')
        self.result('wait', first)
        other = self.root / 'other'
        other.write_bytes(self.checkpoint.read_bytes())
        self.assertEqual(self.find(other), [])
        self.checkpoint.write_bytes(b'next')
        second = self.start('raise SystemExit(7)')
        self.result('wait', second, 1)
        self.assertEqual(self.find(), [
            {'job': str(second), 'state': 'failed', 'checkpoint_matches': True},
            {'job': str(first), 'state': 'finished', 'checkpoint_matches': False},
        ])

    def test_background_completion(self):
        import os
        gate = self.root / 'gate'
        os.mkfifo(gate)
        job = self.start('import sys; print(open(sys.argv[1]).read())', gate)
        self.assertEqual(self.result('status', job)['state'], 'running')
        try:
            self.assertEqual(self.find()[0]['state'], 'running')
        finally:
            gate.write_text('finished replay')
        self.assertEqual(self.result('wait', job)['state'], 'finished')
        self.assertEqual((job / 'trace.log').read_text().strip(), 'finished replay')

    def test_failed_command_and_changed_input(self):
        job = self.start('raise SystemExit(7)')
        self.assertEqual(self.result('wait', job, 1)['exit_code'], 7)
        job = self.start('from pathlib import Path; import sys; Path(sys.argv[1]).write_text("new")', self.checkpoint)
        self.assertIn('checkpoint changed', self.result('wait', job, 1)['error'])

    def test_paired_trace_and_first_difference(self):
        fixtures = Path(__file__).parent / 'fixtures/replay'
        native = fixtures / 'launch-native.txt'
        reference = self.root / 'standalone'
        reference.write_bytes((fixtures / 'launch-standalone.txt').read_bytes())

        def compare_job():
            args = [sys.executable, TOOL, 'start', '--jobs', self.root, '--checkpoint', self.checkpoint,
                    '--against', reference, '--through', 'launch', '--', sys.executable, '-c',
                    'import sys; print(open(sys.argv[1]).read())', native]
            return Path(subprocess.check_output(args, text=True).strip())

        matched = compare_job()
        reference.write_text(reference.read_text().replace(' 0 1 2211615597', ' 0 1 31'))
        result = self.result('wait', matched)
        self.assertEqual((result['state'], result['callbacks'], result['pending']), ('matched', 2, 1))
        difference = self.result('wait', compare_job(), 1)
        self.assertEqual((difference['record'], difference['index'], difference['field']), ('callback', 2, 'rng'))
        self.assertEqual(difference['last_matching_callback']['index'], 1)
        self.assertEqual((difference['native_rng'], difference['standalone_rng']), (2211615597, 31))
        reference.write_text(reference.read_text().split('COUNTEROFFER STAGE outbreak')[0])
        self.assertEqual(self.result('wait', compare_job(), 1)['state'], 'failed')

    def test_failed_paired_replay_retains_only_proven_divergence(self):
        fixtures = Path(__file__).parent / 'fixtures/replay'
        native = fixtures / 'launch-native.txt'
        reference = self.root / 'standalone'
        original = (fixtures / 'launch-standalone.txt').read_text()
        reference.write_text(original.replace(' 0 1 2211615597', ' 0 1 31'))

        def launch(script):
            args = [sys.executable, TOOL, 'start', '--jobs', self.root, '--checkpoint', self.checkpoint,
                    '--against', reference, '--', sys.executable, '-c', script, native, self.checkpoint]
            return self.result('wait', Path(subprocess.check_output(args, text=True).strip()), 1)

        output = 'import sys; print(open(sys.argv[1]).read()); '
        result = launch(output + 'raise SystemExit(7)')
        self.assertEqual((result['state'], result['exit_code']), ('failed', 7))
        self.assertEqual((result['divergence']['state'], result['divergence']['field']), ('diverged', 'rng'))
        self.assertEqual(result['divergence']['last_matching_callback']['index'], 1)
        result = launch(output + 'open(sys.argv[2], "w").write("changed"); raise SystemExit(7)')
        self.assertEqual(result['exit_code'], 7)
        self.assertIn('checkpoint changed', result['error'])
        self.assertNotIn('divergence', result)
        reference.write_text(original)
        for script in ('print("Fixture.java> PASS 3 draws=0 cursor=0"); raise SystemExit(7)',
                       output + 'raise SystemExit(7)'):
            result = launch(script)
            self.assertEqual(result['exit_code'], 7)
            self.assertNotIn('divergence', result)
        result = launch('import os, sys; os.remove(sys.argv[2]); raise SystemExit(7)')
        self.assertEqual(result['exit_code'], 7)
        self.assertIn('checkpoint unavailable', result['error'])
        self.assertNotIn('divergence', result)

    def test_partial_trace_compares_only_completed_stages(self):
        fixtures = Path(__file__).parent / 'fixtures/replay'
        native = fixtures / 'launch-native.txt'
        reference = self.root / 'standalone'
        original = (fixtures / 'launch-standalone.txt').read_text()

        def compare(trace):
            reference.write_text(trace)
            result = subprocess.run([sys.executable, TOOL, 'compare', native, reference],
                                    capture_output=True, text=True, timeout=10)
            self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
            return result

        changed = original.replace(' 0 1 2211615597', ' 0 1 31')
        difference = json.loads(compare(changed).stdout)
        self.assertEqual((difference['state'], difference['stage'], difference['field']),
                         ('diverged', 'launch', 'rng'))
        self.assertIn('incomplete', compare(original).stderr)
        undelimited = changed.split('COUNTEROFFER STAGE outbreak')[0]
        self.assertIn('incomplete', compare(undelimited).stderr)
        self.assertIn('ending marker', compare(undelimited + 'ARUNMOR ENDING SAVED balance=25 rng=2211615597\n').stderr)

    def test_calibration_before_launch(self):
        probe = self.root / 'calibration.log'
        marker = 'INFO  LinuxSeed7CriminalDifficultyIsolated.java> RECORD DIFFICULTY PROVED '
        probe.write_text(marker + 'emulator=6 native=5 (GhidraScript)\n')
        subprocess.run([sys.executable, TOOL, 'calibrate', probe], capture_output=True, check=True)
        probe.write_text(marker + 'emulator=6 native=6 (GhidraScript)\n')
        run = subprocess.run([sys.executable, TOOL, 'start', '--jobs', self.root, '--checkpoint', self.checkpoint,
                              '--calibration', probe, '--', 'unused'], capture_output=True)
        self.assertNotEqual(run.returncode, 0)
        self.assertEqual(list(self.root.glob('replay-*')), [])

    def test_interrupted_worker(self):
        job = self.start('import os, signal; os.kill(os.getppid(), signal.SIGKILL)')
        self.assertIn('without a result', self.result('wait', job, 1)['error'])


if __name__ == '__main__':
    unittest.main()
