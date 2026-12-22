#!/usr/bin/env python3
"""Approved full-frame artwork: 4:3 JPEG to native PSX 320x240, no overlays."""
from PIL import Image
from pathlib import Path
import struct,hashlib,sys
source=Path(sys.argv[1])
assert hashlib.sha256(source.read_bytes()).hexdigest()=="bd5f226f529a6616fa8f98d3407b23cc92e84d2d34e912e10c5e3365cd978e7d"
im=Image.open(source)
assert im.size==(2304,1728) and im.format=="JPEG"
im=im.convert('RGB').resize((320,240),Image.Resampling.LANCZOS)
raw=bytearray()
for r,g,b in im.getdata():
 raw+=struct.pack('<H',((r*31+127)//255)|(((g*31+127)//255)<<5)|(((b*31+127)//255)<<10))
assert len(raw)==153600
Path('splash.rgb555').write_bytes(raw)
if len(sys.argv)>2:
 im.save(sys.argv[2])
