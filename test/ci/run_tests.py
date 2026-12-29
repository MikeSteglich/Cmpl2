#!/usr/bin/env python3
"""Runs the lines of test/test-all in parallel, each in its own copy of the test folder, and keeps all outputs.
usage: run_tests.py <Cmpl2 folder with test/> <cmpl binary> <output folder> [--jobs n] [--solvers HIGHS,SCIP,...]
Same comparison as test/test-cmpl (diff -b), all differences are written to <output folder>/result.json."""

import argparse
import difflib
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

EXT = ['mps', 'nl', 'stdout', 'stderr', 'cmsg', 'sol', 'csv', 'csol']

ap = argparse.ArgumentParser()
ap.add_argument('repo', type=Path)
ap.add_argument('cmpl', type=Path)
ap.add_argument('out', type=Path)
ap.add_argument('--jobs', type=int, default=3)
ap.add_argument('--solvers', default='HIGHS,SCIP')
ap.add_argument('--timeout', type=int, default=300)
a = ap.parse_args()
cmpl = a.cmpl.resolve()
testdir = (a.repo / 'test').resolve()
out = a.out.resolve()
shutil.rmtree(out, ignore_errors=True)
out.mkdir(parents=True)
available = set(a.solvers.upper().split(','))


def lines():
    n = {}
    for l in (testdir / 'test-all').read_text(encoding='utf-8').splitlines():
        l = l.strip()
        if l.startswith('./test-cmpl '):
            args = shlex.split(l, comments=True)[1:]
            base = args[0][:-len('.cmpl')]
            n[base] = n.get(base, 0) + 1
            yield (base if n[base] == 1 else f'{base}#{n[base]}'), base, args


def norm(p):
    text = p.read_text(encoding='utf-8', errors='replace') if p.exists() else ''
    return [re.sub(r'[ \t\r]+', ' ', x).rstrip() for x in text.splitlines()]


def work(t):
    name, base, args = t
    m = re.search(r'-solver[= ](\w+)', ' '.join(args))
    if m and m.group(1).upper() not in available and '-fm' not in args:
        return name, {'status': 'skipped', 'solver': m.group(1)}
    tmp = Path(tempfile.mkdtemp(prefix='cmpltest-'))
    try:
        d = tmp / 'test'
        shutil.copytree(testdir, d, symlinks=True)
        for e in EXT:
            (d / f'{base}.{e}').unlink(missing_ok=True)
        if base.startswith('15'):
            shutil.copy(d / '15_Excel.orig.xlsx', d / '15_Excel.xlsx')
            if base != '15_Excel':      # reads what 15_Excel has written
                subprocess.run([str(cmpl), '15_Excel.cmpl', '-solver', 'highs', '-silent'], cwd=d, capture_output=True, timeout=a.timeout)
        start = time.time()
        with open(d / f'{base}.stdout', 'wb') as so, open(d / f'{base}.stderr', 'wb') as se:
            try:
                rc = subprocess.run([str(cmpl), *args], cwd=d, stdout=so, stderr=se, stdin=subprocess.DEVNULL, timeout=a.timeout).returncode
            except subprocess.TimeoutExpired:
                rc = 'timeout'
        res = {'rc': rc, 'time': round(time.time() - start, 1), 'args': args, 'diff': {}}
        for e in EXT:
            f, c = d / f'{base}.{e}', d / f'{base}.comp.{e}'
            if f.exists():
                (out / name).mkdir(exist_ok=True)
                shutil.copy(f, out / name / f'{base}.{e}')
            x, y = norm(f), norm(c)
            if x != y:
                res['diff'][e] = list(difflib.unified_diff(y, x, 'expected', 'got', lineterm='', n=0))[:60]
        res['status'] = 'OK' if not res['diff'] and rc != 'timeout' else 'differs'
        return name, res
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


with ThreadPoolExecutor(a.jobs) as ex:
    results = dict(ex.map(work, list(lines())))
(out / 'result.json').write_text(json.dumps(results, indent=1), encoding='utf-8')
for k, v in results.items():
    print(f"{k:50} {v['status']:8} rc={v.get('rc')} {v.get('time', '')}s {' '.join(v.get('diff', {}))}")
n = [v['status'] for v in results.values()]
print({s: n.count(s) for s in sorted(set(n))})
sys.exit(0)
