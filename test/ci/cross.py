import json,os,random,subprocess,sys,tempfile,itertools,shutil,glob
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
R=Path(__file__).resolve().parent.parent; C=os.environ.get('CMPL_BIN') or R/'Cmpl2/bin/cmpl'
S=os.environ.get('CMPL_TEST_SOLVERS','highs,scip,cplex,gurobi').split(',')
def run(d,model,solver,*args,to=60):
    s=Path(d)/f'{solver}.json'
    try: r=subprocess.run([str(C),model,'-solver',solver,'-solution',str(s),'-silent',*args],cwd=d,stdin=subprocess.DEVNULL,capture_output=True,text=True,errors='replace',timeout=to)
    except subprocess.TimeoutExpired: return 'timeout',None
    if not s.exists(): return 'rc%d: %s'%(r.returncode,(r.stderr+r.stdout).strip()[:260]),None
    j=json.loads(s.read_text(),parse_constant=lambda c:1/0)
    return r.stderr.strip()[:200],j
if __name__=='__main__' and sys.argv[1:]==['show']:
    d=tempfile.mkdtemp(); shutil.copy(R/'Cmpl2/test/21a_Zielauswahl.cmpl',d); print(json.dumps(run(d,'21a_Zielauswahl.cmpl','cplex')[1],indent=1))
