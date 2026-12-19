#!/usr/bin/env python3
"""Evens out the presets' loudness (13 Dec 2026): measures every preset as a player hears it (tests/loudness.cpp: held
notes C3..C5 at three velocities, plucks/arps/basses retriggered in eighths, both sides, ear-weighted) and its peaks
(tests/peaks.cpp), and folds a factor for each into tools/level_norm.txt (gen_presets applies it to the level and the
morph trims), toward one target (the median less 1.5 dB, kept in /tmp/up/target), each capped so no key peaks over 0.8.
Run: python3 tools/normalise_levels.py 3; then run tests/render_test.cpp (morph ends, clipping) and fix any it flags."""
import subprocess, os, statistics, sys
os.makedirs('/tmp/up', exist_ok=True)
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
src=open('tools/gen_presets.py').read().replace('if __name__ == "__main__":\n    main()','')
g={'__file__':'tools/gen_presets.py'}; exec(src,g); ret=g['RETIRED']
names=[d['name'] for d in g['P']]
nf='tools/level_norm.txt'
F={n:1.0 for n in names}
if os.path.exists(nf):
    for l in open(nf): n,v=l.rstrip('\n').split('\t'); F[n]=float(v)
TARGET=None
for it in range(int(sys.argv[1])):
    open('presets.h','w').write(subprocess.run(['python3','tools/gen_presets.py'],capture_output=True,text=True,check=True).stdout)
    for prog in ['loud','pkall']:
        srcf = {"loud": "loudness", "pkall": "peaks"}[prog]
        subprocess.run(f'c++ -O2 -o /tmp/up/{prog} tests/{srcf}.cpp',shell=True,check=True)
    L={}; PK={}
    for l in subprocess.run(['/tmp/up/loud'],capture_output=True,text=True).stdout.splitlines():
        n,a,b,c=l.split('\t'); L[n]=float(a); PK[n]=float(b)
    for l in subprocess.run(['/tmp/up/pkall'],capture_output=True,text=True).stdout.splitlines():
        n,b=l.split('\t'); PK[n]=max(PK[n],float(b))
    live=[n for n in names if n not in ret]
    if TARGET is None: TARGET=statistics.median(L[n] for n in live)-1.5 if not os.path.exists("/tmp/up/target") else float(open("/tmp/up/target").read())
    open("/tmp/up/target","w").write(str(TARGET))
    off=[]
    for n in live:
        d=TARGET-L[n]
        gain=10**(d/20)
        cap=0.80/max(PK[n],1e-3)
        gain=min(gain,cap)
        if abs(20*__import__('math').log10(gain))>0.7: F[n]*=gain; off.append((n,round(d,1)))
    # retired presets follow their twin
    for n,t in ret.items(): F[n]=F[t]
    for n,v in g.get('LEVEL_PIN',{}).items(): F[n]=v   # (14 Dec) pinned by hand
    with open(nf,'w') as f:
        for n in names:
            if abs(F[n]-1)>1e-3: f.write('%s\t%.4f\n'%(n,F[n]))
    sp=[L[n]-TARGET for n in live]
    print('iter',it,'target',round(TARGET,1),'range',round(min(sp),1),round(max(sp),1),'changed',len(off))
open('presets.h','w').write(subprocess.run(['python3','tools/gen_presets.py'],capture_output=True,text=True,check=True).stdout)
