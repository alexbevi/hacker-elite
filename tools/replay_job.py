# SPDX-License-Identifier: GPL-3.0-or-later
"""Supervise a local POSIX replay and retain its output across coordinator turns."""
import argparse
import fcntl
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from campaign_trace import STAGES, compare, check_calibration

ROOT = Path(__file__).resolve().parents[1]


def digest(path):
    value = hashlib.sha256()
    with path.open('rb') as source:
        for block in iter(lambda: source.read(1024 * 1024), b''):
            value.update(block)
    return value.hexdigest()


def publish(job, result):
    temporary = job / 'result.tmp'
    temporary.write_text(json.dumps(result, indent=2) + '\n')
    temporary.replace(job / 'result.json')


def run(job):
    request = json.loads((job / 'request.json').read_text())
    checkpoint = Path(request['checkpoint'])
    with (job / 'trace.log').open('wb') as output:
        process = subprocess.run(request['command'], cwd=request['cwd'], stdin=subprocess.DEVNULL,
                                 stdout=output, stderr=subprocess.STDOUT)
    if process.returncode:
        result = {'state': 'failed', 'exit_code': process.returncode}
        if request.get('against'):
            try:
                unchanged = digest(checkpoint) == request['sha256']
            except OSError:
                return {**result, 'error': 'Input checkpoint unavailable after replay'}
            if not unchanged:
                return {**result, 'error': 'Input checkpoint changed during replay'}
            try:
                comparison = compare(job / 'trace.log', job / 'standalone.log', request.get('through'))
            except (OSError, ValueError):
                return result
            if comparison['state'] == 'diverged':
                result['divergence'] = comparison
        return result
    if digest(checkpoint) != request['sha256']:
        return {'state': 'failed', 'error': 'Input checkpoint changed during replay'}
    if request.get('against'):
        return compare(job / 'trace.log', job / 'standalone.log', request.get('through'))
    return {'state': 'finished'}


def start(args):
    command = args.command
    if command[:1] == ['--']:
        command = command[1:]
    if not command:
        raise ValueError('Supply the foreground replay command after --')
    checkpoint = args.checkpoint.resolve(strict=True)
    request = {'checkpoint': str(checkpoint), 'sha256': digest(checkpoint),
               'cwd': str(Path.cwd()), 'command': command}
    if args.through and not args.against:
        raise ValueError('--through requires --against')
    if args.calibration:
        check_calibration(args.calibration)
    args.jobs.mkdir(parents=True, exist_ok=True)
    job = Path(tempfile.mkdtemp(prefix='replay-', dir=args.jobs)).resolve()
    if args.against:
        reference = args.against.resolve(strict=True)
        shutil.copyfile(reference, job / 'standalone.log')
        request.update(against=str(reference), reference_sha256=digest(job / 'standalone.log'), through=args.through)
    (job / 'request.json').write_text(json.dumps(request, indent=2) + '\n')
    with (job / 'active.lock').open('xb') as lock, (job / 'worker.log').open('wb') as log:
        # Transfer the held lock before returning the ID, including during process startup.
        fcntl.flock(lock, fcntl.LOCK_EX)
        subprocess.Popen([sys.executable, str(Path(__file__).resolve()), '_worker', str(job), str(lock.fileno())],
                         pass_fds=(lock.fileno(),), start_new_session=True,
                         stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT)
    print(job)
    return 0


def inspect(job, wait):
    with (job / 'active.lock').open('rb') as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_SH | (0 if wait else fcntl.LOCK_NB))
        except BlockingIOError:
            return {'state': 'running'}
        result = job / 'result.json'
        if not result.is_file():
            return {'state': 'failed', 'error': 'Worker exited without a result'}
        return json.loads(result.read_text())


def find_jobs(jobs, checkpoint):
    checkpoint = checkpoint.resolve(strict=True)
    current = digest(checkpoint)
    matches = []
    for path in jobs.glob('replay-*/request.json'):
        job = path.parent
        # A concurrent launch writes the request before opening its worker lock.
        if not (job / 'active.lock').exists():
            continue
        request = json.loads(path.read_text())
        if request['checkpoint'] != str(checkpoint):
            continue
        result = inspect(job, wait=False)
        matches.append((path.stat().st_mtime_ns, {
            'job': str(job.resolve()), 'state': result['state'],
            'checkpoint_matches': request['sha256'] == current,
        }))
    matches.sort(key=lambda entry: entry[0], reverse=True)
    return [entry for _, entry in matches]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_subparsers(dest='action', required=True)
    launch = actions.add_parser('start')
    lookup = actions.add_parser('find', help='list jobs for a checkpoint path, newest first')
    for action in (launch, lookup):
        action.add_argument('--jobs', type=Path, default=ROOT / 'evidence-local/replays')
        action.add_argument('--checkpoint', type=Path, required=True)
    launch.add_argument('--against', type=Path, help='completed standalone Arunmor ending trace')
    launch.add_argument('--through', choices=STAGES, help='compare through this completed stage')
    launch.add_argument('--calibration', type=Path, help='isolated criminal-difficulty calibration log')
    comparison = actions.add_parser('compare')
    comparison.add_argument('native', type=Path)
    comparison.add_argument('standalone', type=Path)
    comparison.add_argument('--through', choices=STAGES)
    calibration = actions.add_parser('calibrate')
    calibration.add_argument('log', type=Path)
    launch.add_argument('command', nargs=argparse.REMAINDER)
    for action in ('status', 'wait'):
        actions.add_parser(action).add_argument('job', type=Path)
    args = parser.parse_args()
    if args.action == 'find':
        print(json.dumps(find_jobs(args.jobs, args.checkpoint), indent=2))
        return 0
    if args.action == 'start':
        return start(args)
    if args.action == 'calibrate':
        print(json.dumps(check_calibration(args.log)))
        return 0
    if args.action == 'compare':
        result = compare(args.native, args.standalone, args.through)
        print(json.dumps(result))
        return int(result['state'] != 'matched')
    result = inspect(args.job, args.action == 'wait')
    print(json.dumps({'job': str(args.job.resolve()), 'trace': str((args.job / 'trace.log').resolve()), **result}))
    return int(result['state'] in ('failed', 'diverged'))


if __name__ == '__main__':
    if sys.argv[1:2] == ['_worker']:
        job = Path(sys.argv[2])
        with os.fdopen(int(sys.argv[3]), 'rb') as lock:
            try:
                result = run(job)
            except Exception as error:
                result = {'state': 'failed', 'error': str(error)}
            publish(job, result)
    else:
        try:
            sys.exit(main())
        except (OSError, ValueError) as error:
            sys.exit(str(error))
