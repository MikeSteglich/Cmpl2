"""models and expected results for the CPLEX test on Windows; the expected values come from CPLEX on the Mac, for the random models from enumeration"""
import json,os,re,shutil,subprocess,sys,tempfile,types
from pathlib import Path
R=Path(__file__).resolve().parent.parent; K=R/'Cmpl2/test/cplex-windows'; M=K/'modelle'; T=R/'Cmpl2/test'
sys.path.insert(0,str(R/'ci'))
shutil.rmtree(M,ignore_errors=True); M.mkdir(parents=True)
src=(R/'ci/logic.py').read_text().split('def one(t)')[0]; sys.argv=['x','100']; ns={'__file__':str(R/'ci/logic.py')}; exec(src,ns)
cases=[]
def case(name,file,args='',best=None,nosol=False,text='',pool=0,tmp='',values=None): cases.append(dict(name=name,file=file,args=args,objective=best,noSolution=nosol,text=text,minSolutions=pool,temp=tmp,values=values or {}))
for i,(t,b) in enumerate(ns['models'],1):
    f=f'logik{i:03}.cmpl'; (M/f).write_text(t); case(f'Logik {i:03}',f,best=b,nosol=b is None)
names=[l.split()[1] for l in open(R/'results/models-all.txt') if l.startswith('ok')]+['07_Mehrkriteriell.cmpl','17_ZielNachNebenbedingungen.cmpl','04_Portfolio.cmpl']
for n in [x for x in names if x!='cross-docking.cmpl']:
    p=T/n if (T/n).exists() else R/'Cmpl2/examples/nlp'/n
    shutil.copy(p,M/n); case(n[:-5],n,best='?')
for n in ('08_SummeNegiert','13_Unzulaessig'): shutil.copy(T/f'{n}.cmpl',M); case(n,n+'.cmpl',nosol=True)
for f in T.glob('*.cdat'): shutil.copy(f,M)
for f in list(T.glob('15_*.xdat')): shutil.copy(f,M)
shutil.copy(T/'15_Excel.orig.xlsx',M/'15_Excel.xlsx'); shutil.copy(T/'09_Include.gen',M)
if (T/'a').is_dir(): shutil.copytree(T/'a',M/'a')
shutil.copy(T/'07b_Quadratisch.cmpl',M); shutil.copy(T/'21a_Zielauswahl.cmpl',M)
(M/'konvex.cmpl').write_text('var: x: real[0..10]; y: real[0..10];\nobj: f: x + y + 3 -> max;\ncon: c1: x^2 + y^2 <= 8; c2: x <= 9;\n')
(M/'nichtkonvex.cmpl').write_text('var: x: real[0..4]; y: real[0..4];\nobj: f: x*y -> max;\ncon: c1: x + y <= 6;\n')
(M/'unbeschraenkt.cmpl').write_text('var: x: real[0..];\nobj: f: x -> max;\ncon: c: x >= 1;\n')
case('Quadratische Nebenbedingung','konvex.cmpl',best=7)
case('Nichtkonvex ohne Option','nichtkonvex.cmpl',text='not convex')
case('Nichtkonvex mit optimalitytarget=3','nichtkonvex.cmpl','-opt cplex optimalitytarget=3',best=9)
case('Nichtkonvexe Nebenbedingung','07b_Quadratisch.cmpl',text='not convex')
case('Unbeschraenkt','unbeschraenkt.cmpl',nosol=True)
case('Mehrere Ziele, f1','21a_Zielauswahl.cmpl','-obj f1',best=21,values={'f2':8,'f3':8})
case('Mehrere Ziele, f2','21a_Zielauswahl.cmpl','-obj f2',best=25,values={'f1':11,'f3':8})
case('Falsche Option','konvex.cmpl','-opt cplex no/such/option=1',best=7,text='Option for CPLEX is ignored')
case('Loesungspool','covering-location-cplex-solutionpool.cmpl','-display solutionPool',best='?',pool=2)
case('Temp-Ordner mit Leerzeichen','konvex.cmpl',best=7,tmp='Temp mit Leerzeichen')
case('Temp-Ordner mit Umlaut','konvex.cmpl',best=7,tmp='Temp für Tests')
bad=0
d=Path(tempfile.mkdtemp())/'m'; shutil.copytree(M,d)
for c in cases:
    s=d/'s.json'; s.unlink(missing_ok=True); e=dict(os.environ)
    if c['temp']: t=d.parent/c['temp']; t.mkdir(exist_ok=True); e['TMPDIR']=str(t)
    r=subprocess.run([str(R/'w3/bin/cmpl'),c['file'],'-solver','cplex','-solution','s.json','-silent',*c['args'].split()],cwd=d,env=e,stdin=subprocess.DEVNULL,capture_output=True,text=True,errors='replace',timeout=60)
    o=r.stdout+r.stderr; j=json.loads(s.read_text()) if s.exists() else None
    sol=j['solutions'] if j else []
    if c['objective']=='?': c['objective']=sol[0]['objectiveValue']
    ok=(not c['text'] or c['text'] in o) and (not c['noSolution'] or (j and not sol)) and (c['objective'] is None or (sol and abs(sol[0]['objectiveValue']-c['objective'])<1e-4*(1+abs(c['objective'])))) and len(sol)>=c['minSolutions']
    if sol: ok=ok and all(any(k['name']==n and abs(k['activity']-v)<1e-4 for k in sol[0]['constraints']) for n,v in c['values'].items())
    mx=j and max(j['model']['variables'],j['model']['constraints'])
    if not ok or (mx or 0)>900: print('PROBLEM' if not ok else 'BIG',c,mx,o[:300]); bad+=1
(K/'faelle.json').write_text(json.dumps(cases,indent=1,ensure_ascii=True)+'\n'); print(len(cases),'cases',bad,'problems')
