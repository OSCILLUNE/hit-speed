#!/usr/bin/env python3
"""Deterministic PSX game data track plus six full-stereo CD-DA tracks."""
from pathlib import Path
import struct
from hashlib import sha256
p=Path(__file__).parent
exe=(p/'build/game.raw').read_bytes()
assert len(exe) < 0x1e0000
base=0x80010000
exe+=bytes(-len(exe)%2048)
header=bytearray(2048);header[:8]=b'PS-X EXE'
struct.pack_into('<IIII',header,0x10,base,0,base,len(exe))
struct.pack_into('<I',header,0x30,0x801fff00)
exe=header+exe
(p/'build/OVERDRIV.EXE').write_bytes(exe)
cnf=b'BOOT = cdrom:\\OVERDRIV.EXE;1\r\nTCB = 4\r\nEVENT = 10\r\nSTACK = 801FFF00\r\n'
B=2048
count=max(200,24+(len(exe)+B-1)//B)
im=bytearray(count*B)
both16=lambda v:struct.pack('<H',v)+struct.pack('>H',v)
both32=lambda v:struct.pack('<I',v)+struct.pack('>I',v)
def dr(n,loc,size,flags):
    body=bytes([0])+both32(loc)+both32(size)+bytes([126,12,21,0,0,0,0,flags,0,0])+both16(1)+bytes([len(n)])+n
    body+=bytes((len(body)+1)%2)
    return bytes([len(body)+1])+body
pv=memoryview(im)[16*B:17*B]
pv[0:8]=b'\1CD001\1\0'
pv[8:40]=b'PLAYSTATION'.ljust(32,b' ')
pv[40:72]=b'HIT_SPEED'.ljust(32,b' ')
pv[80:88]=both32(count)
pv[120:124]=both16(1);pv[124:128]=both16(1);pv[128:132]=both16(B)
pv[132:140]=both32(10)
struct.pack_into('<I',pv,140,18)
struct.pack_into('>I',pv,148,19)
pv[156:190]=dr(b'\0',20,B,2)
pv[190:813]=b' '*623
for i in (813,830,847,864):pv[i:i+17]=b'2026122100000000\0'
pv[881]=1
im[17*B:17*B+7]=b'\xffCD001\1'
im[18*B:18*B+10]=b'\1\0'+struct.pack('<IH',20,1)+b'\0\0'
im[19*B:19*B+10]=b'\1\0'+struct.pack('>IH',20,1)+b'\0\0'
root=dr(b'\0',20,B,2)+dr(b'\1',20,B,2)+dr(b'OVERDRIV.EXE;1',22,len(exe),0)+dr(b'SYSTEM.CNF;1',21,len(cnf),0)
im[20*B:20*B+len(root)]=root
im[21*B:21*B+len(cnf)]=cnf
im[22*B:22*B+len(exe)]=exe
edc_table=[]
for n in range(256):
  for _ in range(8): n=(n>>1)^(0xd8018001 if n&1 else 0)
  edc_table.append(n)
gf=[(i<<1)^(0x11d if i&128 else 0) for i in range(256)]
rev=[0]*256
for i in range(256):rev[i^gf[i]]=i
def ecc(data,major,minor,step,stride):
    a_out,b_out=bytearray(major),bytearray(major)
    for m in range(major):
        k=(m>>1)*step+(m&1); a=b=0
        for _ in range(minor):
            v=data[k]; k=(k+stride)%(major*minor)
            a=gf[a^v];b^=v
        a=rev[gf[a]^b];a_out[m]=a;b_out[m]=a^b
    return a_out+b_out
def bcd(i):return (i//10)*16+i%10
def sector(data,i):
    n=i+150
    # Mode 2 Form 1 is the ordinary Playstation data track. The XA subheader is duplicated.
    hdr=bytes((bcd(n//4500),bcd((n//75)%60),bcd(n%75),2))
    q=b'\0\0\x08\0'*2
    s=bytearray(b'\0'+b'\xff'*10+b'\0'+hdr+q+data)
    edc=0
    for v in s[16:]:edc=(edc>>8)^edc_table[(edc^v)&255]
    s.extend(struct.pack('<I',edc));s[12:16]=b'\0'*4
    s.extend(ecc(s[12:],86,24,2,86));s.extend(ecc(s[12:],52,43,86,88))
    s[12:16]=hdr
    assert len(s)==2352
    return s
raw=b''.join(sector(im[k:k+2048],k//2048) for k in range(0,len(im),2048))
assert b''.join(raw[k+24:k+2072] for k in range(0,len(raw),2352))==im

def cue_msf(sectors):
    return f'{sectors//4500:02d}:{(sectors//75)%60:02d}:{sectors%75:02d}'
stem='HIT SPEED'
b=p/(stem+'.bin')
c=p/(stem+'.cue')
cue=[f'FILE "{b.name}" BINARY','  TRACK 01 MODE2/2352','    INDEX 01 00:00:00']
location=count
with b.open('wb') as out:
    out.write(raw)
    for track in range(2,8):
        # Store a zero pregap before each track; audio starts at INDEX 01.
        cue+= [f'  TRACK {track:02d} AUDIO',f'    INDEX 00 {cue_msf(location)}']
        out.write(bytes(150*2352))
        location+=150
        cue+= [f'    INDEX 01 {cue_msf(location)}']
        audio=(p/f'track{track:02d}.pcm').read_bytes()
        assert len(audio)%4==0 and len(audio)>44100*4
        pad=-len(audio)%2352
        out.write(audio)
        out.write(bytes(pad))
        location+=(len(audio)+pad)//2352
c.write_text('\n'.join(cue)+'\n')
assert b.stat().st_size==location*2352
(p/'SHA256SUMS.txt').write_text(''.join(f'{sha256(f.read_bytes()).hexdigest()}  {f.name}\n' for f in (c,b)))
print('Mode 2 Form 1 + six CD-DA tracks:',b.stat().st_size,'bytes, executable:',len(exe))
