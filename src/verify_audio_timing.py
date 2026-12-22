#!/usr/bin/env python3
from pathlib import Path
from array import array
import math,re,sys,json
RATE=44100
work=Path(sys.argv[1]);log=Path(sys.argv[2])
def db(a,n,m):
 s=sum((a[i*2]-a[i*2+1])**2 for i in range(n,m))
 return 20*math.log10(max(.1,math.sqrt(s/max(1,m-n)))/32768)
def load(p):
 a=array('h',p.read_bytes())
 if sys.byteorder!='little':a.byteswap()
 return a
def analyze(f, marks):
 a=load(f);count=len(a)//2
 line,horizon,after,game=marks
 assert 0<line<horizon<after<=count
 interval=RATE//20
 last=max(i for i in range(max(0,line-RATE*5),horizon,interval) if db(a,i,min(i+interval,horizon))>=-66)
 check_start=min(horizon+RATE//12,after-interval)
 quiet=db(a,check_start,after)
 assert quiet<-76,(f,quiet)
 near=db(a,line,line+RATE//5)
 assert near>-68,(f,near)
 assert all(-32767<x<32767 for x in a)
 print(f'{f.name} game={game/60:.3f}s measured line={line/RATE:.3f}s horizon={horizon/RATE:.3f}s at-line={near:.1f}dBFS side last audible~{last/RATE:.3f}s (threshold -66dBFS) post-horizon={quiet:.1f}dBFS')
 if 'long' in f.name:
  for t in (104.82,209.64):
   # Tails overlap the next entrance; no zero-valued CDDA gaps at either join.
   check=[db(a,int((t+s)*RATE),int((t+s+.12)*RATE)) for s in (-.35,-.1,.15,.4,.65,.9,1.15,1.4,1.65,1.9,2.15,2.4)]
   assert min(check)>-57,check
   print(f'PASS Azure audible loop crossing near {t:.2f}s: weakest 120ms side window {min(check):.1f}dBFS')
for t,l,h,e,g in re.findall(r'AUDIO-MARK track=(\d+) line=(\d+) horizon=(\d+) after=(\d+) game_ticks=(\d+)',log.read_text()):
 f=(work/f'stage{t}{"-long" if "loop" in log.name else ""}-output.pcm')
 analyze(f,tuple(map(int,(l,h,e,g))))
print("PASS soundtrack audible at finish and muted by horizon")
