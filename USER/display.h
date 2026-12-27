#ifndef PLANT_DISPLAY_H
#define PLANT_DISPLAY_H
#include "garden.h"
void display_start(void);
void display_garden(const Garden *g,unsigned demo,unsigned hour,unsigned minute,unsigned frame,const char *notice);
#endif
