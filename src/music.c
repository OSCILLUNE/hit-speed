#include "music.h"
#include "vehicle_sfx.h"

#define R16(a) (*(volatile uint16_t*)(0x1f800000u+(a)))
#define R32(a) (*(volatile uint32_t*)(0x1f800000u+(a)))
#define CTRL R16(0x1daa)
#define STAT R16(0x1dae)
#define DMA_CHCR R32(0x10c8)
#define SPU_ON 0xc000u
#define SPU_DMA 0x20u
#define DMA_BUSY 0x01000000u

static uint16_t ctl;
static unsigned signal_left, driveby_left;
static int engine_vol, rival_vol, skid_vol, sfx_ready, sfx_live, last_driver=-1,last_rival=-1;
/* Full 44.1 kHz stereo CD-DA. Track 01 is the PSX game data; tracks
 * 02–07 carry menu and races 1–5. This drive command loop does not block
 * rendering or vehicle sound while it changes tracks. */
#define CDR(n) (*(volatile uint8_t*)(0x1f801800u+(n)))
#define CD_MIX 1u
enum {CD_IDLE,CD_MODE,CD_PLAY_ACK,CD_PLAYING,CD_PAUSE_ACK,CD_PAUSE_END,CD_HELD};
static unsigned cd_phase, cd_wanted, cd_timeout, cd_restart, cd_current, cd_ui_paused, cd_hold, cd_level;
static unsigned sfx_level,cd_gain=256,cd_outro;
static int cd_issue(unsigned cmd,int param){
    CDR(0)=0;
    if(CDR(0)&0x80u)return 0;
    CDR(0)=1; CDR(3)=0x40; CDR(0)=0;
    if(param>=0)CDR(2)=(uint8_t)param;
    CDR(1)=(uint8_t)cmd;
    cd_timeout=120;
    return 1;
}
static unsigned cd_ack(void){
    CDR(0)=1;
    unsigned irq=CDR(3)&7u;
    if(irq){
        for(int i=0;i<16 && (CDR(0)&0x20u);i++)(void)CDR(1);
        CDR(3)=0x1f;
    }
    return irq;
}
static void set_ctrl(unsigned val);
static void cd_set_volume(void){
    unsigned on=cd_level&&!cd_ui_paused&&cd_wanted&&cd_current==cd_wanted&&cd_phase==CD_PLAYING&&!cd_restart;
    R16(0x1db0)=R16(0x1db2)=on?(cd_level==2?0x5800:0x2c00)*cd_gain/256:0;
    set_ctrl(on?SPU_ON|CD_MIX:SPU_ON);
}
void music_set_level(unsigned level){cd_level=level;cd_set_volume();}
void music_begin_outro(void){cd_outro=1;}
void music_outro_gain(unsigned level){cd_gain=level;cd_set_volume();}
void sfx_set_level(unsigned level){sfx_level=level;}
void music_pause(int paused){
    cd_ui_paused=!!paused;
    if(paused && signal_left){signal_left=0;R16(0x1c40)=R16(0x1c42)=0;R16(0x1d8c)=16;}
    cd_set_volume();
}
static void cd_tick(void){
    unsigned irq=cd_ack();
    if(cd_timeout)--cd_timeout;
    switch(cd_phase){
    case CD_IDLE:
        if(cd_wanted && !cd_ui_paused && cd_issue(0x0e,0x02))cd_phase=CD_MODE; /* Stop at next track boundary. */
        break;
    case CD_MODE:
        if(irq==3){
            if(cd_wanted && !cd_ui_paused){
                if(cd_issue(0x03,(int)cd_wanted)){
                    cd_current=cd_wanted;cd_restart=0;cd_phase=CD_PLAY_ACK;
                }else cd_phase=CD_IDLE;
            }else cd_phase=CD_IDLE;
        }else if(irq==5 || !cd_timeout){cd_phase=CD_IDLE;cd_wanted=0;}
        break;
    case CD_PLAY_ACK:
        if(irq==3){
            cd_phase=CD_PLAYING;
            cd_set_volume();
        }else if(irq==5 || !cd_timeout){cd_phase=CD_IDLE;cd_wanted=0;}
        break;
    case CD_PLAYING:
        if(irq==4 || irq==5){
            cd_phase=CD_IDLE;
            /* Menu loops natively. Keep desired track if a new request is pending.
               Finale has two continuous on-disc loop joins before a fallback seek. */
            if(!cd_restart&&(irq==5||cd_outro||(cd_wanted!=2&&cd_wanted!=7)))cd_wanted=0;
            cd_set_volume();
        }else if((!cd_wanted || cd_restart || cd_ui_paused) && cd_issue(0x09,-1)){
            cd_hold=cd_ui_paused&&!cd_restart&&cd_current==cd_wanted;
            cd_phase=CD_PAUSE_ACK;
        }
        break;
    case CD_PAUSE_ACK:
        if(irq==3)cd_phase=CD_PAUSE_END;
        else if(irq==5 || !cd_timeout)cd_phase=CD_IDLE;
        break;
    case CD_PAUSE_END:
        if(irq==2)cd_phase=cd_hold?CD_HELD:CD_IDLE;
        else if(irq==5 || !cd_timeout)cd_phase=CD_IDLE;
        break;
    case CD_HELD:
        if(!cd_wanted || cd_restart || cd_current!=cd_wanted)cd_phase=CD_IDLE;
        else if(!cd_ui_paused && cd_issue(0x03,-1))cd_phase=CD_PLAY_ACK; /* resume current disc position */
        break;
    }
}
static int await16(volatile uint16_t *p, unsigned mask, unsigned want) {
    for(unsigned n=0;n<8000000u;n++) if((*p&mask)==want) return 1;
    return 0;
}
static void set_ctrl(unsigned val) {
    ctl=(uint16_t)val;
    CTRL=ctl;
}
static int copy_spu(unsigned addr,const uint8_t *src,unsigned n) {
    /* Never reprogram an unfinished earlier DMA on a retry. */
    if((DMA_CHCR & DMA_BUSY) || !await16(&STAT,0x400,0)) return 0;
    set_ctrl(ctl & ~0x30u);
    if(!await16(&STAT,0x30,0)) return 0;
    R16(0x1da6)=(uint16_t)(addr>>3);
    set_ctrl(ctl | SPU_DMA);
    if(!await16(&STAT,0x30,SPU_DMA)) return 0;
    R32(0x10c0)=(uint32_t)(uintptr_t)src & 0x1fffffu;
    R32(0x10c4)=((n>>6)<<16)|16u;
    DMA_CHCR=0x01000201u;
    unsigned t=0;
    while(DMA_CHCR&DMA_BUSY) if(++t==8000000u) return 0;
    if(!await16(&STAT,0x400,0)) return 0;
    set_ctrl(ctl & ~0x30u);
    return 1;
}
void music_init(void) {
    set_ctrl(0);
    R16(0x1d8c)=0xffff;
    R16(0x1d8e)=0x00ff;
    R16(0x1d90)=R16(0x1d92)=R16(0x1d94)=R16(0x1d96)=0;
    R16(0x1d98)=R16(0x1d9a)=0;
    R16(0x1d84)=R16(0x1d86)=0;
    R16(0x1dac)=4;
    R32(0x10f0)|=1u<<19;
    set_ctrl(SPU_ON);
    R16(0x1d80)=R16(0x1d82)=0x3fff;
    R16(0x1db0)=R16(0x1db2)=0;
    /* Straight stereo attenuation matrix; no L/R crossfeed. */
    CDR(0)=2; CDR(2)=0x80; CDR(3)=0;
    CDR(0)=3; CDR(1)=0x80; CDR(2)=0; CDR(3)=0x20;
    CDR(0)=0;
    sfx_ready=copy_spu(0x68000,vehicle_sfx,sizeof(vehicle_sfx));
}
void music_stop(void) {
    cd_wanted=0;cd_restart=0;cd_ui_paused=0;cd_hold=0;cd_gain=256;cd_outro=0;
    R16(0x1db0)=R16(0x1db2)=0;
    set_ctrl(SPU_ON);
    R16(0x1c00)=R16(0x1c02)=0;
    R16(0x1d8c)=1;
}
void music_play(unsigned k) {
    static const uint8_t track[6]={2,3,4,5,6,7};
    music_stop();
    if(k>=6)return;
    cd_wanted=track[k];
    cd_restart=1;
}
static void driveby_tick(void);
void music_tick(void) {
    cd_tick();
    driveby_tick();
    if(signal_left && --signal_left==0){R16(0x1c40)=R16(0x1c42)=0;R16(0x1d8c)=16;}
}

/* SPU voices 1–3 are reserved for vehicle ambience. Music is CD-DA.
 * Pitch and gain are bounded; retired voices are keyed off, not left buzzing. */
static void voice_setup(int voice,int asset){
 unsigned b=0x1c00+voice*16u;
 R16(b)=R16(b+2)=0;
 R16(b+4)=0x500; R16(b+6)=R16(b+14)=(0x68000u+asset*128u)>>3;
 R16(b+8)=0x00ff;R16(b+10)=R16(b+12)=0;
}
static void voice_gain(int voice,int left,int right,int pitch){
 unsigned b=0x1c00+voice*16u;
 if(sfx_level==0)left=right=0;
 else if(sfx_level==2){left+=left/4;right+=right/4;}
 R16(b)=left;R16(b+2)=right;R16(b+4)=pitch;
}
/* Voice 5: independent splash drive-away. The CD mixer is never touched here. */
void splash_driveby_stop(void){
 driveby_left=0;voice_gain(5,0,0,0x500);R16(0x1d8c)=32;
}
void splash_driveby_start(void){
 if(!sfx_ready)return;
 voice_setup(5,6);driveby_left=180;R16(0x1d88)=32;
}
static void driveby_tick(void){
 if(!driveby_left)return;
 unsigned t=180-driveby_left;
 unsigned vol=t<7?(0x9a0*t)/7:t<33?0x9a0:(0x9a0*driveby_left*driveby_left)/(147u*147u);
 unsigned pitch=t<32?0x8c0+t*53:t<58?0xf60-(t-32)*46:0xab4-(t-58)*10;
 voice_gain(5,vol*(230-t)/256,vol*(142+t/2)/256,pitch);
 if(--driveby_left==0)splash_driveby_stop();
}
static int approach(int x,int y){return x+(y-x)/4+(x==y?0:x<y?1:-1);}
void vehicle_audio(int enabled,int model,int speed,int braking,int slip,int rival_model,int rival_speed,int rival_distance){
 if(!sfx_ready)return;
 if(!enabled){
  if(sfx_live){voice_gain(1,0,0,0x500);voice_gain(2,0,0,0x500);voice_gain(3,0,0,0x500);R16(0x1d8c)=14;}
  engine_vol=rival_vol=skid_vol=sfx_live=0;last_driver=last_rival=-1;return;
 }
 if(!sfx_live||model!=last_driver){
  voice_setup(1,model==3?5:model);R16(0x1d88)=2;last_driver=model;
 }
 if(!sfx_live||rival_model!=last_rival){voice_setup(2,rival_model==3?5:rival_model);R16(0x1d88)=4;last_rival=rival_model;}
 if(!sfx_live){voice_setup(3,3);R16(0x1d88)=8;sfx_live=1;}
 engine_vol=approach(engine_vol,speed>0?0x700+speed*8:0x2a0);
 rival_vol=approach(rival_vol,rival_distance<1800?(1800-rival_distance)*2/5:0);
 skid_vol=approach(skid_vol,(braking||slip)&&speed>15?0x360+speed*4:0);
 voice_gain(1,engine_vol,engine_vol,(model==3?0x850:0x340)+speed*(model==1?7:model==3?11:9));
 voice_gain(2,rival_vol,rival_vol,(rival_model==3?0x850:0x340)+rival_speed*(rival_model==1?7:rival_model==3?11:9));
 voice_gain(3,skid_vol,skid_vol,0x500+speed*3);
}

/* Moderate short start-light tones; independent SPU voice, never competes with the song. */
void start_signal(int go,int enabled){
 if(!sfx_ready||!enabled)return;
 voice_setup(4,4);voice_gain(4,0x0c00,0x0c00,go?0x3000:0x2000);
 R16(0x1d88)=16;signal_left=go?24:12;
}
