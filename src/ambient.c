#define main original_main
#include "emotetest.c"
#undef main
int main(void){
 boot();autoAt=1e8;cx=720;facing=1;
 int seen=0,sessions=0,was=0;double last=-100;
 for(int i=0;i<18000;i++){
  tick(1./60,-800,-800);
  if(grooming){
   if(!was){sessions++;printf("scratch %.2f gap %.2f\n",clockS,clockS-last);assert(clockS-last>=32);last=clockS;}
   assert(mode==REST&&plate>=SCRATCH0&&plate<BREATH0);
   seen|=1<<(plate-SCRATCH0);
  }
  was=grooming;
 }
 printf("sessions %d mask %x\n",sessions,seen);
 assert(sessions&&seen==65535);
 free(bytes);return 0;
}
