#include <assert.h>
#include <stdio.h>
#include "../USER/garden.h"
int main(void) {
    Garden p={0},d;
    unsigned i;
    garden_reset(&p);
    for(i=0;i<100;i++)garden_tick(&p,0);
    assert(p.growth==20 && p.water==70 && garden_climate(&p)==NO_DATA);
    garden_preset(&p,0);
    d=p;
    for(i=0;i<22;i++)garden_tick(&d,1);
    assert(d.growth==86 && p.growth==20);
    garden_preset(&d,1);
    for(i=0;i<24;i++)garden_tick(&d,1);
    assert(!d.growth && !d.water);
    garden_preset(&d,0);assert(garden_climate(&d)==THIRSTY);
    garden_water(&d);assert(garden_climate(&d)==MILD);
    for(i=0;i<10;i++)garden_water(&d);
    assert(d.water==100);garden_preset(&d,2);assert(garden_climate(&d)==CHILLY);
    garden_preset(&d,3);assert(garden_climate(&d)==DAMP);
    for(i=0;i<10;i++)garden_tick(&p,0);
    assert(p.growth==23 && p.water==69);
    puts("Passed: offline freeze, live/demo separation, growth, wilt, watering and weather.");
    return 0;
}
