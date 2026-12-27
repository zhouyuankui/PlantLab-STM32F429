#ifndef INTERACTION_H
#define INTERACTION_H
#include <stdint.h>
#define CAM_W 320
#define CAM_H 240
enum { NONE, NEAR_WATER, NEAR_FEED, SWIPE_L, SWIPE_R, PALM };
enum { BOTH, AIR_ONLY, CAM_ONLY, QUIET };
typedef struct {
    int imu,ap,cam,fps,mode,ax,ay,az,tilt,shake,leaves,surprise,moving;
    int ps,als,base,nearby,valid,area,cx,cy,fingers,warm;
    unsigned samples,readings,images,shakes,events,last;
    const uint16_t *preview;
    int flip,oled;
} Controls;
extern Controls io;
void camera_init(void);
const uint16_t *camera_poll(uint32_t now);
void inputs_init(void);
int inputs_poll(uint32_t now);
void inputs_reset(void);
void motion_sample(uint32_t now,int x,int y,int z);
int air_sample(uint32_t now,int ps);
int vision_sample(uint32_t now,const uint16_t *pixels);
void vision_reset(void);
void motion_reset(void);
void air_reset(void);
#endif
