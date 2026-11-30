# Confere se cada funcao importada pelas DLLs do pacote existe na DLL do pacote que deveria ter ela
import subprocess,sys,os,re
root=sys.argv[1]; od=sys.argv[2]
files={}
for d,_,fs in os.walk(root):
    for f in fs:
        if f.lower().endswith(('.dll','.exe')): files[f.lower()]=os.path.join(d,f)
def dump(p):
    t=subprocess.run([od,'-p',p],capture_output=True,text=True,errors='replace').stdout
    imp={};cur=None;exp=set();mode=None
    for l in t.splitlines():
        m=re.match(r'\s+DLL Name: (\S+)',l)
        if m: cur=m[1].lower();imp.setdefault(cur,set());mode='i';continue
        if 'Export Table' in l: mode='e';continue
        if mode=='i':
            m=re.match(r'\s+\d+\s+(\S+)$',l)
            if m: imp[cur].add(m[1])
        elif mode=='e':
            m=re.match(r'\s+\d+\s+0x[0-9a-f]+\s+(\S+)',l) or re.match(r'\s+\d+\s+(\S+)\s*$',l)
            if m: exp.add(m[1])
    return imp,exp
D={k:dump(p) for k,p in files.items()}
bad=0
for k,(imp,_) in sorted(D.items()):
    for dll,names in imp.items():
        if dll in D:
            miss=sorted(names-D[dll][1])
            if miss: bad+=1; print(k,'<-',dll,len(miss),miss[:4])
print('exports lidos:',{k:len(v[1]) for k,v in D.items() if k in('libc++.dll','libunwind.dll','qt6core.dll')})
print('sistema:',sorted({d for i,_ in D.values() for d in i if d not in D and d.startswith('api-ms-win-core')}))
sys.exit(1 if bad else 0)
