#!/usr/bin/env python3
"""Runs the examples of the manual.

usage: check_examples.py [--update] <cmpl> [<chapter.md> ...]     (default: all chapters)

Blocks of code in the chapters can have these attributes:
  ```cmpl file=<name> [objective=<value>]    file for the examples; it is solved and the objective value compared
  ```cdat file=<name>, ```text file=<name>   data file
  ```text output=<name>                      output of cmpl for this file; checked, or replaced with --update

Models without objective= are only run if there is an output block. The files of the folder "files" are available.
"""
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
BLOCK = re.compile(r'^```(\S+ [^\n]*)\n(.*?)^```', re.M | re.S)


def attributes(info):
    return dict(x.split('=', 1) for x in info.split()[1:] if '=' in x)


def report(out):
    """solution report, or for models without a solution report the output of the echo functions"""
    m = re.search(r'^-{50,}\nProblem .*', out, re.M | re.S)
    if m:
        t = m[0]
    else:
        t = out.split('CMPL: Interpreting Cmpl code\n', 1)[-1]
    t = re.sub(r'^CMPL: .*\n?', '', t, flags=re.M)
    return '\n'.join(line.rstrip() for line in t.strip().split('\n')) + '\n'


def check(chapter, cmpl, update):
    text = chapter.read_text(encoding='utf-8')
    bad = 0
    with tempfile.TemporaryDirectory() as folder:
        d = pathlib.Path(folder)
        for f in (ROOT / 'files').glob('*'):
            shutil.copy(f, d)
        objectives, wanted = {}, []
        for info, code in BLOCK.findall(text):
            a = attributes(info)
            if 'file' in a:
                (d / a['file']).write_text(code, encoding='utf-8')
                if 'objective' in a:
                    objectives[a['file']] = float(a['objective'])
            if 'output' in a:
                wanted.append(a['output'])
        outputs = {}
        for f in dict.fromkeys(list(objectives) + wanted):
            p = subprocess.run([cmpl, f], cwd=d, capture_output=True, text=True, timeout=300)
            out = p.stdout + p.stderr
            outputs[f] = report(p.stdout)
            error = re.search(r'^(fatal )?error .*', out, re.M)
            ok = not error
            got = error[0] if error else ''
            if ok and f in objectives:
                m = re.search(r'^Objective value +(\S+) \(', out, re.M)
                want = objectives[f]
                got = m[1] if m else 'no solution'
                ok = bool(m) and abs(float(m[1]) - want) <= 5e-6 * max(1, abs(want))
            bad += not ok
            print('ok    ' if ok else 'FAILED', chapter.name, f, got)

    def replace(m):
        nonlocal bad
        a = attributes(m[1])
        if 'output' not in a or m[2] == outputs[a['output']]:
            return m[0]
        if update:
            print('update', chapter.name, a['output'])
            return '```%s\n%s```' % (m[1], outputs[a['output']])
        print('FAILED', chapter.name, a['output'], 'other output')
        bad += 1
        return m[0]

    new = BLOCK.sub(replace, text)
    if new != text:
        chapter.write_text(new, encoding='utf-8')
    return bad


def main():
    args = sys.argv[1:]
    update = '--update' in args
    args = [a for a in args if a != '--update']
    if not args:
        sys.exit(__doc__)
    cmpl = shutil.which(args[0]) or str(pathlib.Path(args[0]).resolve())
    chapters = [pathlib.Path(a) for a in args[1:]] or sorted(ROOT.glob('*.md')) + sorted(ROOT.glob('examples/*.md'))
    sys.exit(sum(check(c, cmpl, update) for c in chapters) > 0)


if __name__ == '__main__':
    main()
