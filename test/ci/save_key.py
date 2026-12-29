#!/usr/bin/env python3
"""Tests -save-key in a terminal and with a pipe, with an own home directory. usage: save_key.py <cmpl> <work folder>
Windows: needs pywinpty"""
import os, re, subprocess, sys, time
from pathlib import Path

cmpl, work = str(Path(sys.argv[1]).absolute()), Path(sys.argv[2]).absolute()
WIN = os.name == 'nt'
A, B = 'http://127.0.0.1:9/a', 'http://127.0.0.1:9/b'
FULL = '# comment\n%s key-a\n%s key-b\ndefault %s\n' % (A, B, A)
bad = n = 0


def terminal(args, env, answers):
    """answers: (text to wait for, input) - returns exit code and output"""
    out = ''
    if WIN:
        from winpty import PtyProcess
        p = PtyProcess.spawn([cmpl] + args, env=env, cwd=str(work), dimensions=(40, 200))
        import threading
        buf = []

        def reader():
            try:
                while True:
                    buf.append(p.read(1000))
            except EOFError:
                pass
        t = threading.Thread(target=reader, daemon=True)
        t.start()
        end = time.time() + 30
        for wait, text in answers:
            while wait not in ''.join(buf) and time.time() < end and p.isalive():
                time.sleep(.05)
            p.write(text.replace('\n', '\r'))
        while p.isalive() and time.time() < end:
            time.sleep(.05)
        t.join(2)
        if p.isalive():
            p.terminate(True)
            return 'time', ''.join(buf)
        return p.exitstatus, re.sub(r'\x1b(\[[0-9;?]*[ -/]*[@-~]|\][^\x07]*\x07)', '', ''.join(buf))
    import pty, select
    pid, fd = pty.fork()
    if pid == 0:
        os.chdir(work)
        os.execve(cmpl, [cmpl] + args, env)
    end = time.time() + 30
    todo = list(answers)
    while time.time() < end:
        if select.select([fd], [], [], .05)[0]:
            try:
                d = os.read(fd, 1000)
            except OSError:
                break
            if not d:
                break
            out += d.decode()
        if todo and todo[0][0] in out:
            time.sleep(.1)
            os.write(fd, todo.pop(0)[1].encode())
    os.close(fd)
    return os.waitstatus_to_exitcode(os.waitpid(pid, 0)[1]), out


def check(name, before, url, answers, after, texts, absent=(), pipe=None, code=0):
    global bad, n
    n += 1
    home = work / ('home%d \u00fc' % n)
    f = home / '.cmpl3' / 'servers'
    f.parent.mkdir(parents=True)
    if before is not None:
        f.write_text(before)
    env = dict(os.environ, **{'USERPROFILE' if WIN else 'HOME': str(home)})
    for k in ('CMPL_API_KEY', 'CMPLHOME'):
        env.pop(k, None)
    args = (['-url', url] if url else []) + ['-save-key']
    if pipe is None:
        rc, out = terminal(args, env, answers)
    else:
        p = subprocess.run([cmpl] + args, env=env, cwd=work, input=pipe.encode(), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=30)
        rc, out = p.returncode, p.stdout.decode('utf-8', 'replace')
    flat = ' '.join(out.split())
    now = f.read_text() if f.exists() else None
    why = []
    if now != after:
        why.append('file is %r' % now)
    if (rc == 0) != (code == 0):
        why.append('exit %s' % rc)
    why += ['missing: ' + t for t in texts if t not in flat] + ['not expected: ' + t for t in absent if t in flat]
    if why:
        bad += 1
    print('OK  ' if not why else 'FAIL', name, '; '.join(why), '' if not why else repr(flat[-500:]))


Q, P = 'Delete the stored key', 'is not displayed'
NO_A = '# comment\n%s key-b\n' % B
for ans in ('n', '', 'no', 'x', 'yy'):
    check('terminal, empty, answer %r keeps' % ans, FULL, A, [(P, '\n'), (Q, ans + '\n')], FULL, [Q, 'The stored key is kept.'])
for ans in ('y', 'Y', 'yes', ' y '):
    check('terminal, empty, answer %r deletes' % ans, FULL, A, [(P, '\n'), (Q, ans + '\n')], NO_A, [Q, 'Key deleted in'])
check('terminal, other server deleted, default kept', FULL, B, [(P, '\n'), (Q, 'y\n')], '# comment\n%s key-a\ndefault %s\n' % (A, A), ['Key deleted in'])
check('terminal, default server without -url', FULL, '', [(P, '\n'), (Q, 'n\n')], FULL, [A, 'The stored key is kept.'])
check('terminal, spaces as input', FULL, A, [(P, '   \n'), (Q, 'n\n')], FULL, ['The stored key is kept.'])
check('terminal, unknown server', FULL, 'http://127.0.0.1:9/c', [(P, '\n')], FULL, ['nothing is deleted'], [Q])
check('terminal, no file', None, A, [(P, '\n')], None, ['nothing is deleted'], [Q])
check('terminal, new key is not displayed', None, A, [(P, 'secret123\n')], '%s secret123\ndefault %s\n' % (A, A), ['Key stored in'], ['secret123', Q])
check('terminal, key replaced', FULL, A, [(P, 'secret123\n')], '# comment\n%s key-b\ndefault %s\n%s secret123\n' % (B, A, A), ['Key stored in'], ['secret123', Q])
check('pipe, empty line deletes', FULL, A, [], NO_A, ['Key deleted in'], [Q], pipe='\n')
check('pipe, unknown server', FULL, 'http://127.0.0.1:9/c', [], FULL, ['nothing is deleted'], [Q], pipe='\n')
check('pipe, new key', FULL, B, [], '# comment\n%s key-a\ndefault %s\n%s k2\n' % (A, A, B), ['Key stored in'], ['k2 '], pipe='k2\n')
check('pipe, no default server', None, '', [], None, ['there is no default server'], pipe='\n', code=1)
print('%d of %d failed' % (bad, n))
sys.exit(1 if bad else 0)
