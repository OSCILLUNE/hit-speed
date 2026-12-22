#!/usr/bin/env python3
"""Trim quiet endpoints only. No interior cut, resampling, or recoding."""
from array import array
from pathlib import Path
import math,sys,hashlib,json
RATE=44100
master=Path(sys.argv[1])
def read(src):
 a=array('h',src.read_bytes())
 if sys.byteorder!='little':a.byteswap()
 return a
def write(dst,a):
 if sys.byteorder!='little':a.byteswap()
 dst.write_bytes(a.tobytes())
def db(a):
 return round(20*math.log10(max(1,math.sqrt(sum(x*x for x in a)/len(a)))/32768),1)
end_sec={3:119.22,4:64.32,5:119.42,6:97.85,7:107.22}
race_sec=[116.8,63.53,117.35,96.55]
results={}
for track in range(2,8):
 name=f'track{track:02}.pcm'
 src=master/name
 a=read(src)
 total=len(a)/(2*RATE)
 meta={'source_sha256':hashlib.sha256(src.read_bytes()).hexdigest(),'source_seconds':total}
 track_end=end_sec.get(track,total)
 n=int(track_end*RATE)
 if track==2:out=a
 else:
  out=a[:2*n]
  if track==7:
   # Stitch only the outro/start boundaries. Primer, original arrangement
   # and every middle section remain unchanged. Two internal loops never seek.
   # CD media hunks contain 8 sectors, each carrying 588 stereo frames.
   # Align the repeat period so CHD can reference identical hunks.
   period=round((n-int(RATE*2.40))/4704)*4704
   f=n-period;join=f/RATE
   piece=out[:]
   for _ in range(2):
    at=len(out)-2*f
    for i in range(f):
     fade=(1-math.cos(math.pi*i/(f-1)))/2
     for c in range(2):
      j=at+2*i+c
      out[j]=round(piece[2*i+c]*fade+out[j]*(1-fade))
    out.extend(piece[f*2:])
   meta.update({'repeat_starts':[track_end-join,2*(track_end-join)],'join_seconds':join})
  meta.update({'kept_first_pass_seconds':track_end,'last_250ms_rms_dbfs':db(a[max(0,2*n-RATE//2):2*n]),'removed_suffix_rms_dbfs':db(a[2*n:])})
 write(Path(name),out)
 meta['disc_seconds']=len(out)/(RATE*2)
 meta['disc_pcm_sha256']=hashlib.sha256(Path(name).read_bytes()).hexdigest()
 results[str(track)]=meta
Path('race_audio_timing.h').write_text('#define AZURE_REPEAT_MS %d\n'%round(results['7']['disc_seconds']*1000)+''.join('#define CHASE%d_MS %d\n'%(i+1,round(v*1000)) for i,v in enumerate(race_sec)))
Path('race-audio-proof.json').write_text(json.dumps(results,indent=2)+'\n')
