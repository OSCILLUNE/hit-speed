#!/usr/bin/env python3
"""Identify each stereo song in PCSX output independent of vehicle effects."""
from array import array
from pathlib import Path
from math import sqrt
import sys
RATE=44100
BLOCK=512
def load(path):
    a=array('h')
    a.frombytes(Path(path).read_bytes())
    if sys.byteorder!='little':a.byteswap()
    return a
def side(a):
    jump=BLOCK*2
    return [sum(abs(x-y) for x,y in zip(a[i:i+jump:2],a[i+1:i+jump:2])) for i in range(0,len(a)-jump+1,jump)]
def check(ref,capture,windows):
    src=load(ref)
    rec=load(capture)
    print(f'{capture}: capture={len(rec)/(RATE*2):.5f}s peak={max(-min(rec),max(rec))} source={len(src)/(RATE*2):.5f}s')
    s,r=side(src),side(rec)
    for source_sec,out_sec in windows:
        start=int(source_sec*RATE/BLOCK)
        out=int(out_sec*RATE/BLOCK)
        want=s[start:start+300:1]
        m=sum(want)/len(want)
        centered=[x-m for x in want]
        sx=sum(x*x for x in centered)
        assert sx>0
        best=(-2,0,0.)
        for off in range(-170,171):
            if out+off<0:continue
            actual=r[out+off:out+off+300:1]
            if len(actual)!=len(want): continue
            m=sum(actual)/len(actual)
            dot=sum(x*y for x,y in zip(centered,actual))
            xx=sum((x-m)*(x-m) for x in actual)
            if not xx:continue
            score=dot/sqrt(sx*xx)
            if score>best[0]:best=score,off,dot/sx
        ms=best[1]*BLOCK/RATE
        print(f'  source {source_sec:6.2f}s at out {out_sec+ms:6.2f}s  rho={best[0]:.4f} offset={ms:+.4f}s  side_gain={best[2]:.4f}')
        assert best[0]>.75,f'No proven source match at {out_sec}s'
    assert max(-min(rec),max(rec))<32700
if len(sys.argv)>1 and sys.argv[1]=='linger':
    check('track07.pcm','build/stage5-long-output.pcm',[
        (2,2),(39,39),(51,51),(87,87),(99,99),(108,108),(150,150),(210,210),(215,215)])
else:
    check('track02.pcm','build/stage0-output.pcm',[(2,2),(10,10),(2,16.064),(10,24.064),(2,30.128)])
    check('track03.pcm','build/stage1-output.pcm',[(i,i) for i in (2,45,80,105,112)])
    check('track04.pcm','build/stage2-output.pcm',[(i,i) for i in (2,45,57,60)])
    check('track05.pcm','build/stage3-output.pcm',[(i,i) for i in (2,45,80,105,113)])
    check('track06.pcm','build/stage4-output.pcm',[(i,i) for i in (2,25,55,80,92)])
    check('track07.pcm','build/stage5-output.pcm',[(i,i) for i in (2,39,51,87,98)])
print('PASS: expected stereo song matched at every sampled time; no clipping')
