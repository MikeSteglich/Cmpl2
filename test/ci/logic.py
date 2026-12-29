"""random integer models with logical constraints: optimum by enumeration against all solvers"""
import random,itertools,tempfile,sys,os
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from cross import run,S
rnd=random.Random(29); U=6; N=int(sys.argv[1]) if len(sys.argv)>1 else 45
ops={'>':'>','<':'<','>=':'>=','<=':'<=','=':'==','<>':'!='}
def atom():
    k=rnd.random()
    if k<.25:
        b=rnd.choice('bc'); n=rnd.random()<.5
        return ('!' if n else '')+b, ('not ' if n else '')+b
    a1,a2=rnd.choice([1,2,-1,3]),rnd.choice([1,-1,2,-2]); o=rnd.choice(list(ops)); r=rnd.randint(-3,10)
    e=f'{a1}*x + {a2}*y'.replace('+ -','- ')
    return f'{e} {o} {r}', f'({a1}*x+({a2})*y {ops[o]} {r})'
def cond(d=0):
    k=rnd.random()
    if d>=2 or k<.35: return atom()
    if k<.45:
        a=cond(d+1); return f'!({a[0]})',f'(not ({a[1]}))'
    a,b=cond(d+1),cond(d+1); o=rnd.choice(['&&','||'])
    return f'({a[0]}) {o} ({b[0]})', f'(({a[1]}) {"and" if o=="&&" else "or"} ({b[1]}))'
models=[]
while len(models)<N:
    cs=[]
    for _ in range(rnd.randint(1,3)):
        a=cond(); 
        while not any(x in a[0] for x in ('&&','||','<>')): a=cond()
        cs.append(a)
    co=[rnd.randint(-4,5) for _ in range(4)]
    best=None
    for x,y,b,c in itertools.product(range(U+1),range(U+1),(0,1),(0,1)):
        if all(eval(p) for _,p in cs):
            v=co[0]*x+co[1]*y+co[2]*b+co[3]*c+2
            best=v if best is None else max(best,v)
    txt=f'var: x,y: integer[0..{U}]; b,c: binary;\nobj: f: {co[0]}*x+({co[1]})*y+({co[2]})*b+({co[3]})*c+2 -> max;\ncon:\n'+''.join(f' {a};\n' for a,_ in cs)
    models.append((txt,best))
def one(t):
    i,(txt,best),s=t; d=tempfile.mkdtemp(prefix='logic-'); (Path(d)/'m.cmpl').write_text(txt)
    m,j=run(d,'m.cmpl',s)
    got=None
    if j is None: return i,s,'ERR '+m
    if j['solutions']: got=j['solutions'][0]['objectiveValue']
    ok=(got is None)==(best is None) and (got is None or abs(got-best)<1e-6)
    return i,s,'ok' if ok else f'WRONG got {got} expected {best} {m}'
with ThreadPoolExecutor(6) as ex: res=list(ex.map(one,[(i,m,s) for i,m in enumerate(models) for s in S]))
from collections import Counter
print(Counter((s,r.split()[0]) for _,s,r in res), 'infeasible models:',sum(b is None for _,b in models))
seen=set()
for i,s,r in res:
    if r!='ok':
        if i not in seen and len(seen)<8: print(models[i][0]); seen.add(i)
        if len(seen)<=8: print(i,s,r)
