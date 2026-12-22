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
static int16_t mask,ax,ay;static int fmt=0,peak=0;static unsigned width,height;static unsigned char pixels[1024*512*4];
static uint32_t *r;
static FILE *recording;
static int max(int a,int b){return a>b?a:b;}
static bool env(unsigned cmd,void *data){static const char *path="./build";if(cmd==10){fmt=*(int*)data;return true;}if(cmd==51)return true;if((cmd==9||cmd==30||cmd==31)&&data){*(const char**)data=path;return true;}return false;}
static void vid(const void *p,unsigned w,unsigned h,size_t pitch){if(!p)return;unsigned bpp=fmt==1?4:2;if(w*h*bpp>sizeof(pixels))return;width=w;height=h;for(unsigned y=0;y<h;y++)memcpy(pixels+y*w*bpp,(const unsigned char*)p+y*pitch,w*bpp);}
static void au(int16_t l,int16_t rr){if(recording){int16_t pair[]={l,rr};fwrite(pair,4,1,recording);}peak=max(peak,max(abs(l),abs(rr)));}
static size_t batch(const int16_t *p,size_t n){if(recording)fwrite(p,4,n,recording);for(size_t i=0;i<2*n;i++)peak=max(peak,abs(p[i]));return n;}
static void poll(void){}
static int16_t inp(unsigned port,unsigned dev,unsigned index,unsigned num){if(port)return 0;if(dev==5)return index?0:num==0?ax:num==1?ay:0;return dev!=1?0:num==256?mask:!!(mask&(1u<<num));}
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
 char path[4096];assert(realpath("HIT SPEED.cue",path));FILE *f=fopen(path,"rb");char data[512];size_t sz=fread(data,1,sizeof data,f);fclose(f);struct game g={path,data,sz,NULL};assert(((bool(*)(const struct game*))dlsym(lib,"retro_load_game"))(&g));
 r=(uint32_t*)((unsigned char*)((void*(*)(unsigned))dlsym(lib,"retro_get_memory_data"))(2)+0x1f0000);
 runkey(300,0);press(CROSS);assert(r[1]==0);press(START);assert(r[1]==1);
 for(int v=0;v<4;v++){
  assert(r[2]==v);
  for(int n=0;n<12;n++){runkey(23,0);char name[31];snprintf(name,sizeof(name),"showroom-%02d",v*12+n);snap(name,0);}
  press(RIGHT);
 }
 assert(r[2]==0);press(LEFT);assert(r[2]==3);press(RIGHT);press(RIGHT);press(RIGHT);assert(r[2]==2);
 press(4);assert(r[99]);snap("credits-515",0);press(CIRCLE);assert(!r[99]&&r[2]==2);press(CROSS);assert(r[1]==2);
 press(CIRCLE);assert(r[1]==1&&r[2]==2);press(RIGHT);assert(r[2]==3);press(CROSS);press(CROSS);assert(r[1]==3);while(r[89])runkey(1,0);
 runkey(110,CROSS);snap("sucker-race",1);runkey(22,CROSS|LEFT);snap("sucker-race-left",1);runkey(51,CROSS|RIGHT);snap("sucker-race-right",1);
 puts("PASS all 4 showroom selections, wrapping, Credits and race selection");
 unload();deinit();return 0;
}
