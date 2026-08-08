#ifndef SPLASH_H
#define SPLASH_H

void show_splash_screen();

#ifdef USE_DEVICE_DISPLAY
void show_splash_screen_st7735();
#endif

#endif