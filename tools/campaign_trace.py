# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare the native and standalone Arunmor ending probe transcripts."""
from dataclasses import dataclass, field
from itertools import zip_longest
from pathlib import Path
import re

STAGES = ('launch', 'outbreak-1', 'outbreak-2', 'outbreak-3', 'outbreak-4', 'raid',
          'outbreak-stop', 'containment', 'report-1', 'report-2', 'report-3')
NOTIFICATIONS = {1: 18, 2: 0, 3: 4, 4: 1, 5: 16, 6: 5, 7: 17, 8: 2, 9: 3}


@dataclass
class Stage:
    name: str
    date: int
    rng: int | None = None
    callbacks: list = field(default_factory=list)
    pending: list = field(default_factory=list)
    result: dict = field(default_factory=dict)


def date(text):
    if not text.startswith('['):
        return int(text)
    second, minute, hour, day, month, year = map(int, text.strip('[]').split(','))
    if not (0 <= second < 60 and 0 <= minute < 60 and 0 <= hour < 24 and
            1 <= day <= 30 and 1 <= month <= 12 and 1970 <= year <= 2108):
        raise ValueError(f'invalid game date {text}')
    return (((((year - 1970) * 12 + month - 1) * 30 + day - 1) * 24 + hour) * 60 + minute) * 60 + second


def native_kind(label):
    if label == 'npc-attempt':
        return '6'
    if label.startswith('plot '):
        return label.split()[1]
    if label.startswith('notification ') and int(label.split()[1]) in NOTIFICATIONS:
        return str(NOTIFICATIONS[int(label.split()[1])])
    raise ValueError(f'unsupported native event {label!r}')


def advance(cursor, draws):
    if draws < 0:
        raise ValueError('draw count decreased within a pass')
    for _ in range(draws):
        cursor ^= cursor >> 13
        cursor ^= (cursor << 21) & 0xffffffff
        cursor ^= cursor >> 11
    return cursor


def native_callback(line, stage, position):
    pass_id, count, cursor = position
    if line.startswith('PASS '):
        match = re.fullmatch(r'PASS ([12]) draws=(\d+) cursor=(\d+)', line)
        if not match or int(match[1]) != pass_id + 1:
            raise ValueError('invalid scheduler pass')
        return tuple(map(int, match.groups()))
    match = re.fullmatch(r'EVENT (.+) date=(\[.*\]) draws=(\d+)', line)
    if not match or not pass_id:
        raise ValueError('invalid callback or missing scheduler pass')
    current = int(match[3])
    cursor = advance(cursor, current - count)
    stage.callbacks.append(dict(pass_id=pass_id, kind=native_kind(match[1]), date=date(match[2]), rng=cursor))
    return pass_id, current, cursor


def parse(path, native, through):
    stages = []
    native_start = None
    next_stage_seen = False
    finished = False
    position = (0, 0, 0)
    stage = None
    try:
        with path.open(encoding='utf-8') as stream:
            for number, line in enumerate(stream, 1):
                line = line.strip()
                if native:
                    if '.java> ' not in line:
                        continue
                    line = line.split('.java> ', 1)[1].removesuffix(' (GhidraScript)')
                if line.startswith('COUNTEROFFER STAGE '):
                    _, _, name, label, stamp = line.split(maxsplit=4)
                    if label != 'DATE' or len(stages) >= len(STAGES) or name != STAGES[len(stages)]:
                        raise ValueError(f'unexpected stage header {line}')
                    if stage and stage.name == through:
                        next_stage_seen = True
                        break
                    stage = Stage(name, date(stamp), native_start)
                    native_start = None
                    stages.append(stage)
                    position = (0, 0, 0)
                elif line.startswith('ENDING START RNG '):
                    value = int(line.removeprefix('ENDING START RNG '))
                    if native:
                        if native_start is not None:
                            raise ValueError('duplicate native start cursor')
                        native_start = value
                    elif stage and stage.rng is None:
                        stage.rng = value
                    else:
                        raise ValueError('unexpected standalone start cursor')
                elif native and line == 'NATIVE ARUNMOR ENDING SAVED':
                    if not stage or stage.name != STAGES[-1]:
                        raise ValueError('unexpected ending marker')
                    finished = True
                elif not native and line.startswith('ARUNMOR ENDING SAVED'):
                    marker = re.fullmatch(r'ARUNMOR ENDING SAVED balance=(-?\d+) rng=(\d+)', line)
                    if not marker or not stage or stage.name != STAGES[-1] or (int(marker[1]), int(marker[2])) != (
                            stage.result.get('balance'), stage.result.get('rng')):
                        raise ValueError('ending marker disagrees with final result')
                    finished = True
                elif line.startswith(('PASS ', 'EVENT ')) and native:
                    position = native_callback(line, stage, position)
                elif line.startswith('SCENE ') and not native:
                    _, kind, pass_id, event, stamp, rng = line.split()
                    if kind not in ('PLOT', 'EVENT'):
                        raise ValueError('unknown callback')
                    stage.callbacks.append(dict(pass_id=int(pass_id), kind=event, date=date(stamp), rng=int(rng)))
                elif line.startswith('QUEUED ') and native:
                    kind, stamp = line[7:].split(' [')
                    stage.pending.append(dict(kind=native_kind(kind), date=date('[' + stamp)))
                elif line.startswith('PENDING ') and not native:
                    kind, stamp = line.removeprefix('PENDING ').removeprefix('PLOT ').split()
                    stage.pending.append(dict(kind=kind, date=date(stamp)))
                elif line.startswith('COUNTEROFFER RESULT '):
                    match = re.fullmatch(r'COUNTEROFFER RESULT phase=(\d+/\d+) rng=(\d+) balance=(-?\d+) board=(\d+) news=(\d+)', line)
                    if not match or stage.result:
                        raise ValueError('invalid or repeated stage result')
                    stage.result = dict(phase=match[1], rng=int(match[2]), balance=int(match[3]),
                                        board=int(match[4]), news=int(match[5]))
    except (AttributeError, IndexError, ValueError) as error:
        raise ValueError(f'{path}:{number}: {error}') from error
    expected = STAGES[:STAGES.index(through) + 1] if through else STAGES
    complete = tuple(s.name for s in stages) == expected and (next_stage_seen or (finished and expected == STAGES))
    completed = stages if complete else stages[:-1]
    for stage in completed:
        if stage.rng is None or not stage.result or not stage.callbacks or not stage.pending:
            raise ValueError(f'{path}: incomplete stage {stage.name}')
    return completed, complete


def compare(native_path: Path, standalone_path: Path, through=None):
    native, native_complete = parse(native_path, True, through)
    standalone, standalone_complete = parse(standalone_path, False, through)
    last_stage = last_callback = None
    callbacks = pending = 0
    for left, right in zip(native, standalone):
        cursors = [left.rng, right.rng]
        for kind, left_rows, right_rows in (
            ('start', [dict(date=left.date, rng=left.rng)], [dict(date=right.date, rng=right.rng)]),
            ('callback', left.callbacks, right.callbacks), ('pending', left.pending, right.pending),
            ('result', [left.result], [right.result])):
            for index, (a, b) in enumerate(zip_longest(left_rows, right_rows), 1):
                if kind == 'pending':
                    cursors = [left.result['rng'], right.result['rng']]
                elif kind in ('callback', 'result'):
                    cursors = [row['rng'] if row else None for row in (a, b)]
                if a != b:
                    key = next((key for key in a if a[key] != b[key]), None) if a and b else None
                    return dict(state='diverged', stage=left.name, last_matching_stage=last_stage,
                                last_matching_callback=last_callback, record=kind, index=index, field=key or 'presence',
                                native=a[key] if key else a, standalone=b[key] if key else b,
                                native_rng=cursors[0], standalone_rng=cursors[1])
                if kind == 'callback':
                    callbacks += 1
                    last_callback = dict(stage=left.name, index=index, **a)
                elif kind == 'pending':
                    pending += 1
        last_stage = left.name
    if not native_complete or not standalone_complete:
        path = native_path if not native_complete else standalone_path
        raise ValueError(f'{path}: incomplete or unsupported ending trace')
    return dict(state='matched', checkpoint=last_stage, stages=len(native), callbacks=callbacks, pending=pending)


def check_calibration(path):
    """Read the isolated Linux seed-3568646717 probe's FISTP observation."""
    matches = re.findall(r'^.*LinuxSeed7CriminalDifficultyIsolated\.java> RECORD DIFFICULTY PROVED '
                         r'emulator=(\d+) native=(\d+) \(GhidraScript\)\s*$',
                         path.read_text(), re.MULTILINE)
    if len(matches) != 1 or int(matches[0][1]) != 5:
        raise ValueError(f'{path}: expected one isolated difficulty result truncated to 5')
    return dict(operation='criminal difficulty', emulator=int(matches[0][0]), native=5)
