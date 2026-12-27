#ifndef PLANT_REMOTE_H
#define PLANT_REMOTE_H
#include <stdint.h>
enum { IR_LOGO=226, IR_ONE=104, IR_TWO=152, IR_THREE=176, IR_FOUR=48, IR_FIVE=24, IR_SIX=122, IR_SEVEN=16, IR_EIGHT=56, IR_NINE=90, IR_ZERO=66, IR_UP=98, IR_DOWN=168 };
/* Falling edges from the active-low NEC receiver. Only arrows auto-repeat. */
typedef struct {
    uint32_t bits, last_ms;
    uint8_t remaining, last_key;
} NecState;
static inline uint8_t nec_interval(NecState *d, uint16_t us, uint32_t now)
{
    uint8_t command;
    if (us >= 12500 && us <= 14500) {
        d->remaining=32; d->bits=0; d->last_key=0; return 0;
    }
    if (us >= 10500 && us <= 12000) {
        d->remaining=0;
        if (now-d->last_ms > 175U) d->last_key=0;
        d->last_ms=now;
        return (d->last_key==IR_UP || d->last_key==IR_DOWN) ? d->last_key : 0;
    }
    if (!d->remaining) return 0;
    if (us >= 850 && us <= 1450) d->bits <<= 1;
    else if (us >= 1850 && us <= 2700) d->bits=(d->bits<<1)|1U;
    else { d->remaining=0; return 0; }
    if (--d->remaining) return 0;
    command=(uint8_t)(d->bits >> 8);
    if ((d->bits >> 16) != 0x00ffU || (uint8_t)(command ^ d->bits) != 0xffU) return 0;
    d->last_key=command; d->last_ms=now;
    return command;
}
/* Convert a valid wire code into the corresponding number on the handset. */
static inline uint8_t ir_number(uint8_t code)
{
    switch (code) {
    case IR_ONE: return 1;
    case IR_TWO: return 2;
    case IR_THREE: return 3;
    default: return 0;
    }
}
void Remote_Init(void);
uint8_t Remote_Scan(void);
#endif
