#!/usr/bin/env python3
"""Decode owner-supplied 44.1 kHz stereo MP3 to PCM without filters or resampling."""
from pathlib import Path
import hashlib, json, subprocess, sys
root=Path(sys.argv[1])
tracks=(
    ("EMUPLER - Sunset Slot (Petarda V1).mp3","e96439cd02e115e34700fed20ad1c6ba578aa4cdaeb3556241179f761232fc5d",14064),
    ("Last_Boss.mp3","db7179dd09fdccc00fda607358d0041ee87faf7bdc48fc668875e434acbcc7f1",119850),
    ("Over_The_Redline.mp3","5ee305405d0461027ed94d6237f8d3e7651f3eb1267a0e127d4c1381e05078af",66769),
    ("Twilight_Glide.mp3","961f9af1220ba2950767c7641750e19c13fde954186e26d529ed64a11cf47da7",120555),
    ("Azure_Pursuit.mp3","6857e0673fb6e99193e48aae30042c03cb10b1e33dd189d0f44d9f77c0441218",108539),
)
record=[]
for i,(name,sha,expected_ms) in enumerate(tracks,2):
    original=(root/name).resolve(strict=True)
    assert hashlib.sha256(original.read_bytes()).hexdigest()==sha
    meta=json.loads(subprocess.check_output(['ffprobe','-v','error','-select_streams','a:0','-show_entries','stream=sample_rate,channels','-of','json',str(original)]))['streams'][0]
    assert meta=={'sample_rate':'44100','channels':2}
    pcm=(subprocess.check_output(['node','render_sunset.cjs',str(root/'Petarda-V1-beat.js')]) if i==2 else
         subprocess.check_output(['ffmpeg','-v','error','-i',str(original),'-vn','-map','0:a:0','-f','s16le','-c:a','pcm_s16le','-']))
    assert len(pcm)%4==0
    frames=len(pcm)//4
    assert round(frames*1000/44100)==expected_ms
    Path(f'track{i:02d}.pcm').write_bytes(pcm)
    row={'cdda_track':i,'original':name,'mp3_sha256':sha,'sample_rate':44100,'channels':2,
         'sample_frames':frames,'duration_ms':expected_ms,'pcm_sha256':hashlib.sha256(pcm).hexdigest()}
    if i==2:
        row.update({'source':'direct Petarda V1 synthesis, original 0.78 playback gain',
                    'synthesis_source_sha256':hashlib.sha256((root/'Petarda-V1-beat.js').read_bytes()).hexdigest()})
    else:
        row['source']='owner-supplied original Gemini MP3, decoded without recoding, filtering or resampling'
    record.append(row)
Path('cdda-manifest.json').write_text(json.dumps(record,indent=2)+'\n')
print(json.dumps(record,indent=2))
