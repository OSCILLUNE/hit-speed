#!/usr/bin/env python3
"""Original procedural SPU ADPCM loops, independent of soundtrack; filter zero."""
from pathlib import Path
import math,random
def encode(values):
    out=bytearray()
    for i in range(0,len(values),28):
        q=[max(-8,min(7,round(x*7)))&15 for x in values[i:i+28]]
        out+=bytes([2,4 if i==0 else 3 if i+28==len(values) else 0])+bytes(q[k]|q[k+1]<<4 for k in range(0,28,2))
    return out
waves=[]
for k in range(3):
    n=224
    wave=[(.54*math.sin(2*math.pi*i/n)+(.21+.025*k)*math.sin(4*math.pi*i/n)+.10*math.sin((6+2*k)*math.pi*i/n)+.04*math.sin(10*math.pi*i/n)) for i in range(n)]
    waves+=list(encode(wave))
rng=random.Random(222); n=224; noise=[rng.uniform(-1,1) for i in range(n)]
noise=[.4*(noise[i]+noise[(i-1)%n]+noise[(i-2)%n])/3 for i in range(n)]
waves+=list(encode(noise))
# Original starting signal: a single smooth sine cycle, looped on voice 4.
waves+=list(encode([.78*math.sin(2*math.pi*i/224) for i in range(224)]))
waves+=list(encode([.45*math.sin(2*math.pi*i/224)+.20*math.sin(10*math.pi*i/224)+.08*math.sin(18*math.pi*i/224) for i in range(224)]))
# Bright original six-cylinder exhaust loop for the splash only.
waves+=list(encode([sum(a*math.sin(2*math.pi*i*k/224) for k,a in
 ((1,.35),(2,.25),(3,.13),(5,.12),(7,.075),(11,.045))) for i in range(224)]))
Path('vehicle_sfx.h').write_text('/* Original procedural SPU ADPCM loops; independent of soundtrack. */\nstatic const unsigned char vehicle_sfx[896] __attribute__((aligned(64)))={\n'+',\n'.join(','.join(str(x) for x in waves[i:i+32]) for i in range(0,len(waves),32))+'\n};\n')
