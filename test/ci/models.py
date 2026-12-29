"""all test models and examples with all four solvers: objective values and feasibility (activities against bounds) have to agree"""
import sys,os,tempfile,shutil,re
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from cross import run,S,R
SRC=Path(os.environ.get('CMPL_SRC') or R/'Cmpl2'); T=SRC/'test'; X=SRC/'examples/nlp'
ms=[(T,p.name) for p in sorted(T.glob('*.cmpl')) if not re.match('0[345]_|14|15a|16a|tsp|18|19|21_',p.name)]+[(X,p.name) for p in sorted(X.glob('*.cmpl'))]
def one(t):
    (d0,m),s=t; d=tempfile.mkdtemp(prefix='mod-'); shutil.copytree(d0,d,dirs_exist_ok=True)
    if m.startswith('15'): shutil.copy(T/'15_Excel.orig.xlsx',Path(d)/'15_Excel.xlsx')
    e,j=run(d,m,s,to=45); shutil.rmtree(d,ignore_errors=True)
    if j is None: return e.replace('\n',' ')[:170]
    if not j['solutions']: return 'nosol '+j['status']
    so=j['solutions'][0]; bad=[]
    for k in ('variables','constraints'):
        for v in so[k]:
            a,l,u=v['activity'],v['lowerBound'],v['upperBound']
            if a is None or abs(a)>1e100: bad.append(f"{v['name']}={a}"); continue
            tol=1e-4*(1+abs(a))
            if (l is not None and a<l-tol) or (u is not None and a>u+tol): bad.append(f"{v['name']}={a} [{l},{u}]")
    return (round(so['objectiveValue'],5) if so['objectiveValue'] is not None else None, bad[:3])
with ThreadPoolExecutor(5) as ex: r=list(ex.map(one,[(m,s) for m in ms for s in S]))
for i,m in enumerate(ms):
    q=r[len(S)*i:len(S)*(i+1)]; v=[x[0] for x in q if isinstance(x,tuple)]
    same=len(q)==len(v) and max(v)-min(v)<=1e-4*(1+abs(v[0])) and not any(x[1] for x in q)
    print(('ok   ' if same else 'LOOK '),m[1],v[0] if same else '')
    if not same:
        for s,x in zip(S,q): print('       ',s,x)
