from array import array
from pathlib import Path
import math
def audio(p):
 v=array('h');v.frombytes(Path(f'build/{p}.pcm').read_bytes());return v
def rms(v):return math.sqrt(sum(x*x for x in v)/len(v))
def pairs(a,b,t,d=.10):
 x,y=audio(a),audio(b)
 i=int(44100*t)*2;j=min(len(x), len(y),i+int(44100*d)*2);assert j>i
 lr=[x[k]-x[k+1]-y[k]+y[k+1] for k in range(i,j,2)]
 mono=[x[k]+x[k+1]-y[k]-y[k+1] for k in range(i,j,2)]
 return round(rms(lr),2),round(rms(mono),2)
for a,b in [('driveby-control','driveby-X'),('driveby-control','driveby-Start'),('splash-control','splash-skip')]:
 print(a,b)
 for t in (0,1.3,1.5,1.55,1.7,2,2.4,2.8,3,3.3,3.8,4,5,6):
  print(t, *pairs(a,b,t))
 if a=='splash-control':
  for t in (8,9,13,16,24,31):print(t,*pairs(a,b,t))
