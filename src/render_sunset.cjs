/* Capture the original OSCILLUNE/Petarda V1 deterministic synthesis, PCM only. */
'use strict';
const fs=require('node:fs'),crypto=require('node:crypto'),vm=require('node:vm');
const source=fs.readFileSync(process.argv[2]);
if(crypto.createHash('sha256').update(source).digest('hex')!=='2fb8cc0d3b48fbb125c7988378f7a909a49f775ab3ce1e943a6020b99a21139f')throw Error('wrong synthesis source');
const snippet=source.toString('utf8').split('window.emuBeat=')[0];
if(!snippet.includes('function soundcheck()')||snippet.length>=source.length)throw Error('missing original synthesis boundary');
const {L,R,rate}=vm.runInNewContext(snippet+'return soundcheck();})()',{}, {timeout:3000});
if(rate!==44100||L.length!==R.length||Math.round(L.length*1000/rate)!==14064)throw Error('different master');
const pcm=Buffer.alloc(L.length*4);
for(let i=0;i<L.length;i++){
 for(const [ch,value] of [[0,L[i]],[1,R[i]]]){
  const n=Math.max(-32768,Math.min(32767,Math.round(value*0.78*32768)));
  pcm.writeInt16LE(n,i*4+ch*2);
 }
}
process.stdout.write(pcm);
