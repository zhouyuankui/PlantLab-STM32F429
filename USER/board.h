#ifndef BOARD_H
#define BOARD_H
#include "garden.h"
void board_start(void);
void board_read(Garden *g);
unsigned board_touch(void);
void board_time(unsigned *hour, unsigned *minute);
unsigned board_restore(Garden *g);
unsigned board_save(const Garden *g);
#endif
