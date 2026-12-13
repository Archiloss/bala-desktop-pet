// Offline driver. No window host, screen capture, or input hooks.
#define main original_main
#include "test.c"
#undef main
static void perch(void){
 Ledge e={{120,470,1320,820},81};
 surfaces(&e,1);environment(area,e.box,1);command(PERCH);
 advance(.4);assert(mode==FLY&&landing==EDGE);
}
static void lose(void){
 surfaces(NULL,0);environment(area,(RectD){0},1);
 assert(mode==FLY&&landing==GROUND&&!anchorID);
}
int main(void){
 boot();tick(0,-800,-800);
 perch();command(FOOD);lose();assert(afterFlight==FOOD);
 int meals=0,starts=0;
 for(int i=0;i<180;i++){
  int previous=mode;advance(1./60);
  starts+=mode==SNACK&&previous!=SNACK;
  meals+=oldIndex>=F_MEAL1&&oldIndex<=F_MEAL9;
 }
 assert(starts==1&&meals>0&&afterFlight==-1&&place==GROUND&&baseY==area.b);
 printf("Landing then meal: %d start, %d visible meal samples / 180\n",starts,meals);
 perch();command(TOY);command(FOOD);lose();command(BALL);
 advance(1.25);assert(mode==YARN&&afterFlight==-1);
 perch();command(CHASE);assert(checked(CHASE));lose();command(CHASE);
 advance(1.6);assert(!checked(CHASE)&&mode==REST);
 perch();command(WALK);command(STAY);lose();advance(1.6);
 assert(mode==REST&&checked(STAY));command(STAY);
 perch();command(FOOD);lose();command(HOME);advance(1.6);assert(mode==REST);
 perch();command(FOOD);down(cx,baseY-80);move_pet(550,790);
 assert(mode==HELD&&afterFlight==-1);
 up(550,790);advance(1.6);assert(place==GROUND&&mode==REST);
 perch();command(FOOD);advance(1.25);assert(mode==SNACK&&afterFlight==-1);
 lose();advance(1.6);assert(place==GROUND&&mode==REST&&afterFlight==-1);
 puts("Overwrite, cancel, stay, drag and no replay passed");
 free(bytes);return 0;
}
