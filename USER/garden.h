#ifndef GARDEN_H
#define GARDEN_H
#include <stdint.h>

typedef enum { NO_DATA, MILD, CHILLY, HOT, DRY, DAMP, THIRSTY } Climate;
typedef struct {
    int temp, humidity;
    unsigned growth, water, elapsed, rain, valid;
    unsigned species,feed;
} Garden;
void garden_reset(Garden *g);
void garden_water(Garden *g);
void garden_tick(Garden *g, unsigned demo);
Climate garden_climate(const Garden *g);
const char *garden_stage(const Garden *g);
const char *garden_label(Climate c);
void garden_preset(Garden *g, unsigned scenario);
#endif
