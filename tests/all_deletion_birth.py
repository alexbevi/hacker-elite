# SPDX-License-Identifier: GPL-3.0-or-later
"""Native ALL-deletion empty-pool births with no delivery-server allocation."""
from pathlib import Path
import sys
import tempfile
from all_theft_birth import run
from fixtures.all_theft_birth import selection


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='he deletion target birth ') as directory:
        root = Path(directory)
        def check(name, **values):
            return run(binary, data, base, root / name, dict(deletion=True, **values))
        first = check('native', seed=4)
        companies = first['before']['company_world']['companies']
        same = []
        for seed in range(1, 1000):
            _, kind, family, employer, owner, _ = selection(seed, companies)
            if 40 <= kind < 80 and family == 1 and employer == owner: same.append(seed)
        assert same
        check('same', seed=same[0])
        check('custom-source', seed=4, factory=True, custom=True)
        check('stale', seed=4, stale=True)
        check('source-last-slot-with-offer', seed=4, room=1)
        check('same-employer-last-slot', seed=same[0], room=1)
        extra = [dict(name=name, type=0 if name=='Inactive' else 2) for name in
                 ['Player', 'Government', 'Uplink', 'Sample Company', 'ARC', 'Arunmor', 'Darwin Research Associates', 'Inactive']]
        for seed in range(1, 1000):
            _, kind, family, employer, owner, rejected = selection(seed, companies + extra)
            if 40 <= kind < 80 and family == 1 and employer != owner and rejected: break
        else: raise AssertionError('No excluded-company deletion vector')
        check('excluded', seed=seed, excluded=True)
        for name, values in [('factory-late', dict(factory=True)), ('budget', dict(factory=True, budget=True)),
                             ('parent-late', dict(late=True)), ('cadence', dict(cadence=True)),
                             ('legacy', dict(legacy=True)), ('collision', dict(collision=True)), ('full', dict(room=0))]:
            check(name, seed=4, error=True, **values)
        print('ALL deletion native/custom source births, same-employer retention, capacity, rollback and saved opening passed')
