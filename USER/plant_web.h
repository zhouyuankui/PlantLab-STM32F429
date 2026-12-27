#ifndef PLANT_WEB_H
#define PLANT_WEB_H
#include "garden.h"
unsigned web_start(void);
void web_poll(void);
Garden *app_plant(void);
extern volatile uint8_t demo,scenario;
extern unsigned sample_missed;
enum {WEB_WATER=1,WEB_FEED,WEB_CAL,WEB_LIVE,WEB_DEMO,WEB_SEED,WEB_FLIP,
      WEB_SPECIES=10,WEB_LIGHT=20,WEB_WEATHER=30,WEB_INPUT=40,WEB_SCREEN=50};
void app_control(unsigned cmd);
#endif
