#!/usr/bin/env python3
"""Tests cmpl with spaces, dots and characters of other languages in folders and file names, and in texts and sets.
usage: names.py <folder of cmpl (with bin)> <solver file> <work folder> [<further folder for temporary files>]"""

import json, os, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

stage, solver_file, work = (Path(a).absolute() for a in sys.argv[1:4])
tmp2 = Path(sys.argv[4]).absolute() if len(sys.argv) > 4 else None
WIN = os.name == 'nt'
EXE = 'cmpl.exe' if WIN else 'cmpl'
TEST = Path(__file__).resolve().parent.parent
NAMES = {'ascii': 'plain', 'spaces': 'a b  c', 'dots': 'mein.modell.v1.2', 'dots+spaces': 'mein.modell v1.2 (neu)', 'dot first': '.mein modell', 'umlaut': 'Müller ß',
         'fr/es': 'été ñ', 'polish': 'Łódź', 'greek': 'Αθήνα', 'cyrillic': 'Москва', 'chinese': '北京', 'mixed': 'Łódź v1.2 été'}
MODEL = '''parameters:
 S := set("Köln", "Łódź", "Αθήνα", "Москва", "北京", "São Ñ", "a.b c");
 a[S] := (1, 2, 3, 4, 5, 6, 7);
 echo("Größe Łódź Αθήνα Москва 北京 ñ é");
 {i in S: echo(i + ": " + a[i]);}
variables:
 x[S]: integer[0..5];
objectives:
 ziel: sum{ i in S: a[i]*x[i] } -> max;
constraints:
 {i in S: c[i]: x[i] <= 1;}
 sum{ i in S: x[i] } <= 4;
'''
DATA = '''%%data%s : orte set, w[orte]
parameters:
 {i in orte: echo(i + "=" + w[i]);}
variables:
 x[orte]: integer[0..5];
objectives:
 z: sum{ i in orte: w[i]*x[i] } -> max;
constraints:
 sum{ i in orte: x[i] } <= 2;
'''
CDAT = '%orte set < "Köln" "Łódź" "北京" >\n%w[orte] < 1 2 3 >\n'
WORDS = ['Köln', 'Łódź', '北京']
XLS = (TEST / '15_Excel.cmpl').read_text(encoding='utf-8')
XDAT = (TEST / '15_Excel.xdat').read_text(encoding='utf-8')
solvers = dict(l.split(None, 1) for l in solver_file.read_text(encoding='utf-8').splitlines() if l.strip())
jobs = []


def add(what, name, solver, stem='m', folder='', tmp=None, home=None, files=None, words=WORDS, book=None, solver_path=None):
    d = work / ('r%d' % len(jobs)) / folder
    d.mkdir(parents=True)
    t = (tmp or work / 'tmp') / str(len(jobs))
    t.mkdir(parents=True)
    for f, c in (files or {stem + '.cmpl': MODEL}).items():
        (d / f).write_bytes(c.encode('utf-8'))
    if book:
        shutil.copy(TEST / '15_Excel.orig.xlsx', d / book)
    sf = solver_file
    if solver_path:
        sf = work / ('solvers%d.txt' % len(jobs))
        sf.write_text('%s %s\n' % (solver, solver_path), encoding='utf-8')
    jobs.append(dict(what=what, name=name, solver=solver, stem=stem, dir=d, tmp=t, home=home or stage, sf=sf, words=words, book=book))


def link(target, path):
    path.parent.mkdir(parents=True, exist_ok=True)
    if WIN:
        import _winapi
        _winapi.CreateJunction(str(target), str(path))
    else:
        path.symlink_to(target, target_is_directory=True)


for k, v in NAMES.items():
    home = work / 'home' / v
    shutil.copytree(stage, home)
    for s, path in solvers.items():
        add('temporary folder', k, s, tmp=work / 't' / v)
        if tmp2:
            add('temporary folder 2', k, s, tmp=tmp2 / v)
        add('model folder', k, s, folder=v)
        add('model name', k, s, stem=v)
        add('cmpl folder', k, s, home=home)
        p = Path(path)
        # the program needs its neighbour folders
        root = p.parent.parent if p.parent.name == 'bin' else p.parent
        l = work / 'solver' / s / v
        link(root, l)
        add('solver path', k, s, solver_path=l / p.relative_to(root))
    s = 'HIGHS'
    add('%data with name', k, s, files={'m.cmpl': DATA % (' "%s.cdat"' % v), v + '.cdat': CDAT})
    add('%data of the model', k, s, stem=v, files={v + '.cmpl': DATA % '', v + '.cdat': CDAT})
    add('%include', k, s, files={'m.cmpl': '%include "' + v + '.cmpl"\n', v + '.cmpl': MODEL})
    add('%include in a folder', k, s, folder=v, files={'m.cmpl': '%include "sub.cmpl"\n', 'sub.cmpl': MODEL})
    add('%xlsdata with name', k, s, words=[], book=v + '.xlsx', files={'m.cmpl': XLS.replace('%xlsdata', '%xlsdata "' + v + '.xdat"'), v + '.xdat': XDAT.replace('15_Excel', v)})
    add('%xlsdata of the model', k, s, words=[], stem=v, book=v + '.xlsx', files={v + '.cmpl': XLS, v + '.xdat': XDAT.replace('15_Excel', v)})


def run(j):
    env = dict(os.environ, CMPL_SOLVERS=str(j['sf']))
    env.pop('CMPLHOME', None)
    for n in ('TMP', 'TEMP', 'TMPDIR'):
        env[n] = str(j['tmp'])
    d, stem = j['dir'], j['stem']
    before = set(os.listdir(d))
    book = (d / j['book']).read_bytes() if j['book'] else None
    try:
        p = subprocess.run([str(j['home'] / 'bin' / EXE), stem + '.cmpl', '-solver', j['solver'].lower(), '-solution', '-solutionCsv', '-solutionAscii'],
                           cwd=d, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=90)
        out = p.stdout
        why = []
        new = sorted(set(os.listdir(d)) - before)
        files = sorted(f for f in new if f.endswith(('.json', '.csv', '.txt', '.sol')))
        expected = sorted(stem + e for e in ('.solution.json', '.csv', '.sol'))
        z = None
        if files != expected:
            why.append('files %s instead of %s' % (files, expected))
        if stem + '.solution.json' in files:
            z = float(json.loads((d / (stem + '.solution.json')).read_bytes().decode('utf-8'))['solutions'][0]['objectiveValue'])
            for f in files + ['']:
                b = (d / f).read_bytes() if f else out
                why += ['%s without %s' % (f or 'output', w) for w in j['words'] if w.encode('utf-8') not in b]
        if p.returncode or z is None:
            why.insert(0, 'exit %s' % p.returncode)
        if j['book'] and (d / j['book']).read_bytes() == book:
            why.append('Excel file not written')
        if os.listdir(j['tmp']):
            why.append('temporary files left: %s' % os.listdir(j['tmp']))
        if why:
            why += [l for l in out.decode('utf-8', 'backslashreplace').splitlines() if 'error' in l.lower() and '0 errors' not in l and 'objective error' not in l or 'cannot' in l.lower()][:2]
        return z, why
    except Exception as e:
        return None, [repr(e)]


with ThreadPoolExecutor(4) as ex:
    results = list(ex.map(run, jobs))
base = {(j['what'], j['solver']): z for j, (z, w) in zip(jobs, results) if j['name'] == 'ascii'}
table, first, bad = {}, {}, 0
for j, (z, why) in zip(jobs, results):
    k = (j['what'], j['solver'])
    if not why and (base[k] is None or abs(z - base[k]) > 1e-6):
        why = ['objective %s instead of %s' % (z, base[k])]
    table.setdefault(j['what'], {}).setdefault(j['name'], [])
    if why:
        bad += 1
        table[j['what']][j['name']].append(j['solver'])
        first.setdefault((j['what'], why[0][:12]), '%s, %s, %s: %s' % (j['what'], j['solver'], j['name'], ' | '.join(why)[:330]))
res = []
for w, t in table.items():
    f = ['%s (%s)' % (n, ', '.join(s) if len(s) < len(solvers) else 'all solvers') for n, s in t.items() if s]
    res.append('%s: %s' % (w, 'FAIL ' + '; '.join(f) if f else 'all ok'))
res += ['-- ' + t for t in first.values()]
res.append('%d of %d failed' % (bad, len(jobs)))
t = '\n'.join(res).encode('ascii', 'backslashreplace').decode()
print(t)
if os.environ.get('GITHUB_ACTIONS'):
    print('::notice title=result %s::' % os.environ.get('VERSION', '') + t.replace('%', '%25').replace('\r', '').replace('\n', '%0A'))
