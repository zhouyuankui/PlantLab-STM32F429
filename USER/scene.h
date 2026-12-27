#ifndef SCENE_H
#define SCENE_H
#include "garden.h"
typedef struct { int8_t t[60]; uint8_t h[60], n, pos; } History;
extern History charts[2];
extern unsigned screen,light,network;
void scene_draw(const Garden *g,unsigned demo,unsigned h,unsigned m,unsigned frame,const char *notice);
uint16_t *scene_buffer(void);
void history_add(const Garden *g,unsigned demo);
#endif
