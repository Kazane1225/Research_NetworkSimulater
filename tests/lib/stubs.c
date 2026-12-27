/* Stand-ins for the SDL window and the functions of main.c/graphics.c that the tree code
   calls, so that src/ can be linked without a window. Shared by every C suite. */
#include "main.h"

static WindowData stubWindow;
WindowData *win1=&stubWindow;
float separator=0.5f;
bool quit=false;
void SetWindowContext(WindowData *win){ (void)win; }
void DisplayMessage(const char *format,...){ (void)format; }
void UndisplayMessage(void){}
void Exit(const char *m){ fprintf(stderr,"%s\n",m); exit(1); }
Uint64 SDL_GetPerformanceCounter(void){ return 0; }
Uint64 SDL_GetPerformanceFrequency(void){ return 1000000; }
Uint64 SDL_GetTicks(void){ return 0; }
