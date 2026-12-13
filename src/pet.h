#pragma once
// Coordinates in screen pixels (Mac points), Y down. All passed times in seconds, monotonic.
// x,y = final window top left, size = width AND height. Render buffer is top-down premultiplied BGRA.
typedef struct {double l,t,r,b; } RectD;
typedef struct {int x,y,size,delay,dirty; const unsigned char *pixels;} Frame;
enum { PET=1,FOOD,NAP,TOY,BALL,STRETCH,WALK,PERCH,HOME,STAY,SMALL,NORMAL,LARGE,EXIT_APP,CHASE };
int start_pet(const unsigned char *data, unsigned long long length,RectD work,double dpiScale); // nonzero success
void environment(RectD work,RectD ledge,double dpiScale); // work = current monitor work area, ledge = eligible foreground window frame (zero if none). call every 250-500ms.
Frame tick(double dt,double mouseX,double mouseY); // call periodically with dt since prev call; use returned delay ms. dirty=1 redraw. pixels persist. BALA_NATIVE_PLATE returns NULL pixels and uses full_resolution().
void down(double mx,double my);
void move_pet(double mx,double my); // while button pressed
void up(double mx,double my);
void command(int id);
int checked(int id);
int hit(int x,int y); // LOCAL pixels
const unsigned char *full_resolution(void);
int mirrored(void);
#ifdef BALA_NATIVE_PLATE
RectD native_cat_box(Frame latest); // last tick only, before another render
#endif
int on_ledge(void);
typedef struct {RectD box;unsigned long long id;} Ledge;
void surfaces(const Ledge *items,int n);
