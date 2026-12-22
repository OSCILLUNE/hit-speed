#undef NDEBUG
/* Native libretro QA driver, no BIOS or external game data needed. */
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include <dlfcn.h>
typedef void(*runfn)(void);
static runfn run,init,deinit,unload;
static int16_t mask;static int fmt=0,peak=0;static unsigned width,height;static unsigned char pixels[1024*512*4];
static uint32_t *r;
static FILE *recording;
static int max(int a,int b){return a>b?a:b;}
static bool env(unsigned cmd,void *data){static const char *path="./build";if(cmd==10){fmt=*(int*)data;return true;}if(cmd==51)return true;if((cmd==9||cmd==30||cmd==31)&&data){*(const char**)data=path;return true;}return false;}
static void vid(const void *p,unsigned w,unsigned h,size_t pitch){if(!p)return;unsigned bpp=fmt==1?4:2;if(w*h*bpp>sizeof(pixels))return;width=w;height=h;for(unsigned y=0;y<h;y++)memcpy(pixels+y*w*bpp,(const unsigned char*)p+y*pitch,w*bpp);}
static void au(int16_t l,int16_t rr){if(recording){int16_t pair[]={l,rr};fwrite(pair,4,1,recording);}peak=max(peak,max(abs(l),abs(rr)));}
static size_t batch(const int16_t *p,size_t n){if(recording)fwrite(p,4,n,recording);for(size_t i=0;i<2*n;i++)peak=max(peak,abs(p[i]));return n;}
static void poll(void){}
static int16_t inp(unsigned port,unsigned dev,unsigned index,unsigned num){(void)index;return port||dev!=1?0:num==256?mask:!!(mask&(1u<<num));}
enum { CROSS=1, SQ=2,START=8, UP=16, DOWN=32, LEFT=64, RIGHT=128,CIRCLE=256,L1=1024 };
static void runkey(int n,int key){mask=key;while(n--)run();}
static void press(int key){runkey(5,key);runkey(8,0);}
static void snap(const char* label,int track){char name[100];snprintf(name,sizeof name,"build/QA-native-%d-%s.ppm",track,label);FILE *f=fopen(name,"wb");assert(f);fprintf(f,"P6\n%u %u\n255\n",width,height);for(unsigned i=0;i<width*height;i++){unsigned char col[3];if(fmt==1){col[0]=pixels[4*i+2];col[1]=pixels[4*i+1];col[2]=pixels[4*i];}else{uint16_t v;memcpy(&v,pixels+2*i,2);col[0]=((v>>(fmt==2?11:10))&31)*255/31;col[1]=((v>>5)&(fmt==2?63:31))*255/(fmt==2?63:31);col[2]=(v&31)*255/31;}fwrite(col,3,1,f);}fclose(f);}
struct game {const char*path;const void*data;size_t size;const char*meta;};
#define SET(sym,cb) ((void(*)(void*))dlsym(lib,"retro_set_" sym))((void*)(cb))
int main(int argc,char **argv){
 assert(argc==2||argc==3);bool linger=argc==3;void *lib=dlopen(argv[1],RTLD_NOW);assert(lib);
 SET("environment",env);SET("video_refresh",vid);SET("audio_sample",au);SET("audio_sample_batch",batch);SET("input_poll",poll);SET("input_state",inp);
 run=dlsym(lib,"retro_run");init=dlsym(lib,"retro_init");deinit=dlsym(lib,"retro_deinit");unload=dlsym(lib,"retro_unload_game");init();
 char path[4096];assert(realpath(getenv("HIT_QA_DISC")?getenv("HIT_QA_DISC"):"HIT SPEED.cue",path));FILE *f=fopen(path,"rb");char data[512];size_t sz=fread(data,1,sizeof data,f);fclose(f);struct game g={path,data,sz,NULL};assert(((bool(*)(const struct game*))dlsym(lib,"retro_load_game"))(&g));
 r=(uint32_t*)((unsigned char*)((void*(*)(unsigned))dlsym(lib,"retro_get_memory_data"))(2)+0x1f0000);
 if(!linger){recording=fopen("build/stage0-output.pcm","wb");assert(recording);}
 runkey(300,0);assert(r[0]!=0x52414345);snap("splash",0);
 press(CROSS);for(int wait=0;wait<60&&r[0]!=0x52414345;wait++)runkey(1,0);assert(r[0]==0x52414345);
 if(!linger){runkey(2150,0);fclose(recording);recording=NULL;puts("MENU LINGER 35s");}
 press(START);press(CROSS);assert(r[1]==2);press(DOWN);assert(r[3]==0&&r[92]==0);press(CIRCLE);assert(r[1]==1);for(int q=0;q<5;q++)press(L1);assert(r[94]);press(CROSS);assert(r[93]);press(CROSS);assert(r[1]==2);snap("menu",0);
 for(int t=linger?4:0;t<5;t++){
  assert(r[1]==2);while(r[3]<t)press(DOWN);assert(r[3]==t);press(CROSS);assert(r[1]==3);
  assert(r[89]>0&&r[4]==0&&r[6]==0);
  uint32_t grid[9];memcpy(grid,r+44,sizeof grid);int prev=4;
  while(r[89]>0){
    int count=(r[89]+59)/60;
    if(count!=prev){char label[32];snprintf(label,sizeof label,"countdown-%d",count);snap(label,t+1);prev=count;printf("COUNTDOWN stage=%d number=%d frame=%u elapsed=%u peak=%d\n",t+1,count,r[11],r[4],peak);}
    runkey(1,CROSS);if(r[89])assert(r[4]==0&&r[6]==0&&memcmp(grid,r+44,sizeof grid)==0);else assert(r[4]<=16&&r[6]<1200);
  }
  {char name[80];snprintf(name,sizeof name,"build/stage%d%s-output.pcm",t+1,linger?"-long":"");recording=fopen(name,"wb");assert(recording);}
  runkey(2,CROSS);snap("start-go",t+1);printf("GO stage=%d frame=%u elapsed=%u peak=%d\n",t+1,r[11],r[4],peak);fflush(stdout);
  assert(r[90]>0&&r[4]<25);
  int ss=0,ee=0,ex=0,mm=0,star=0,exitmoon=0,sand=0,window=0,sanddry=0,sandwet=0,late_min=32768,late_max=0;
  int wet=0,dry=0,storm=0,wetbrake=0,drybrake=0;
  for(int n=0;n<24000&&r[1]==3;n++){
    int want=(n/220)%3==0?0:(n/220)%3==1?470:-470;
    if(t==3){
     int q=(int32_t)r[6]-((int32_t)r[5]*115*35/100);
     if(q>=-7500&&q<76500)want=q<14800?-560:675;
    }
    int speed=r[7],den[5]={570,520,505,485,455};int dx=(int)r[33]*max(0,speed-43)/den[t];if(t>=2){if(dx>26)dx=26;if(dx< -26)dx=-26;}int err=want-(int)r[14]-(int)r[26]+dx;
    runkey(1,linger&&n<7200?0:CROSS|(err>12?RIGHT:err< -12?LEFT:0)|(n%100==0?CIRCLE:0));
    if(t<4&&n>30){
     if(r[103]&&!wet){wet=1;snap("slippery",t+1);}
     if(!r[103]&&!dry){dry=1;snap("dry",t+1);}
     if(r[104]&&!storm){storm=1;snap("weather",t+1);}
     if((r[103]?!wetbrake:!drybrake)&&r[7]>8){
      for(int k=0;k<4;k++){
       runkey(1,SQ);int active=r[103];unsigned loss=r[105];
       if(loss){assert(loss==(active?4:6));if(active)wetbrake=1;else drybrake=1;}
      }
     }
    }
    if(n%60==0){if(t<2&&r[5]-r[4]<480&&r[5]-r[4]>60){if(peak<late_min)late_min=peak;if(peak>late_max)late_max=peak;}if(n%600==0|| (t<2&&r[5]-r[4]<480))printf("AUDIO track=%d secs=%d peak=%d\n",t+1,n/60,peak);if(n>120)window=max(window,peak);peak=0;}
    if(n>100&&!ss){snap("start",t+1);ss=1;}
    if(t==3&&r[106]>=940&&!sand){snap("sand-drift",4);sand=1;}
    if(t==3&&r[106]>=750&&(int32_t)r[14]< -60&&!r[103])sanddry=1;
    if(t==3&&r[106]>=750&&(int32_t)r[14]>370&&r[103])sandwet=1;
    if(t==4&&r[91]&&!mm){runkey(2,CROSS);snap("moon-entry",t+1);mm=1;printf("MOON entry ticks=%u\n",r[4]);}
    if(t==4&&r[91]&&r[4]>=2630&&!star){snap("moon-shooting-star",t+1);star=1;}
    if(t==4&&mm&&!r[91]&&!exitmoon){runkey(2,CROSS);snap("moon-exit",t+1);exitmoon=1;printf("MOON exit ticks=%u\n",r[4]);}
    if(t==4&&r[88]&&!ex){runkey(2,CROSS);snap("escape",t+1);ex=1;printf("HEAVEN entry ticks=%u elapsed_ms=%u\n",r[4],r[4]*1000/60);fflush(stdout);}
    if(((t<4&&r[4]>r[5]-50)||(t==4&&r[6]>r[67]-3500))&&!ee){snap("end",t+1);ee=1;}
    if(n%1000==0){printf("track=%d frame=%d ticks=%d distance=%d speed=%d\n",t+1,n,r[4],r[6],r[7]);fflush(stdout);}
  }
  if(t==2)assert(r[4]==7041);
  if(t==3){printf("SAND ticks=%u covered-slip=%d dry-opposite=%d\n",r[4],sandwet,sanddry);fflush(stdout);assert(r[4]==5793&&sanddry&&sandwet);puts("PASS beach: sand can extend to midline and is slippery only on the covered right-hand strip");}
  if(t<4){printf("TRACTION stage=%d wet=%d dry=%d wetbrake=%d drybrake=%d\n",t+1,wet,dry,wetbrake,drybrake);fflush(stdout);assert(wet&&dry&&wetbrake&&drybrake);if(t==1||t==2)assert(storm);printf("PASS stage %d dry/wet physical braking: 6 / 4 speed units per tick\n",t+1);}
  if(linger)assert(r[4]>12900);
  assert(r[1]==6);assert(r[12]>=1&&r[12]<=9&&r[64]<9);unsigned dur=r[4],dist=r[6],place=r[12],winner=r[64];
  assert(t==4?r[6]>=r[67]:r[4]==r[5]);if(t==0&&place==1)assert(r[92]==1);{long at_line=ftell(recording);runkey(60,0);snap("depart",t+1);runkey(14,0);long at_horizon=ftell(recording);runkey(26,0);
   long at_end=ftell(recording);
   printf("AUDIO-MARK track=%d line=%ld horizon=%ld after=%ld game_ticks=%u\n",t+1,at_line/4,at_horizon/4,at_end/4,dur);
   fclose(recording);recording=NULL;}
  assert(r[4]==dur&&r[6]==dist);
  if(t==4)assert(mm&&exitmoon&&ex);
  if(r[1]==7){runkey(100,0);snap("champion",t+1);press(CROSS);}
  if(r[1]==5)press(CROSS);
  assert(r[1]==4);snap("standings",t+1);
  printf("PASS TR %d place=%u winner=%u ticks=%u distance=%u peak=%d last_music_min=%d max=%d\n",t+1,place,winner,dur,dist,window,late_min,late_max);fflush(stdout);
  assert(t<2?late_max>1000:t==4?window>1000:window>300);press(CROSS);assert(r[1]==2);
 }
 unload();deinit();puts("PASS all five races");return 0;
}
