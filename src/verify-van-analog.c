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
 ((void(*)(unsigned,unsigned))dlsym(lib,"retro_set_controller_port_device"))(0,517);
 runkey(300,0);press(CROSS);assert(r[1]==0);press(START);assert(r[1]==1);
 press(RIGHT);assert(r[2]==1);press(CROSS);assert(r[1]==2);press(CROSS);assert(r[1]==3);while(r[89])runkey(1,0);
 assert(r[101]==0x73);
 ax=4600;runkey(15,0);assert((int32_t)r[102]==0 && (int32_t)r[26]==0);
 ax=11500;runkey(8,0);int p1=(int32_t)r[102],g1=(int32_t)r[26];assert(p1>0&&p1<120&&g1>0);
 ax=22500;runkey(8,0);int p2=(int32_t)r[102],g2=(int32_t)r[26];assert(p2>p1&&p2<256&&g2>g1);
 ax=32767;runkey(6,0);int p3=(int32_t)r[102];assert(p3==256);
 runkey(4,LEFT);assert((int32_t)r[102]==-256);
 ax=-32768;runkey(6,0);assert((int32_t)r[102]==-256);
 ax=0;runkey(12,0);assert((int32_t)r[102]==0&&(int32_t)r[26]==0);
 printf("PASS dualshock deadzone, no drift, sample magnitudes %d/%d/%d out of 256 with real increasing grip %d/%d, matched D-pad limits and priority\n",p1,p2,p3,g1,g2);
 press(4);press(DOWN);press(CROSS);while(r[89])runkey(1,0);
 int maxleft=0,maxright=0;
 for(unsigned n=0;n<1000;n++){
  int x=(int)r[14],g=(int)r[26],speed=r[7],dx=(int)r[33]*max(0,speed-43)/570;
  int target=(n/85)%3==0?0:(n/85)%3==1?570:-570,err=target-x-g+dx;
  int demand=err*84;if(demand< -31000)demand=-31000;if(demand>31000)demand=31000;ax=demand;
  runkey(1,CROSS);
  if((int)r[14]>maxright)maxright=(int)r[14];if((int)r[14]<maxleft)maxleft=(int)r[14];
  if(n%7==0){char name[31];snprintf(name,sizeof(name),"van-track-%03u",n/7);snap(name,1);}
 }
 assert(maxleft< -260&&maxright>260);printf("PASS 1000 full-race render frames with analog turn extremes %d / %d\n",maxleft,maxright);
 unload();deinit();return 0;
}
