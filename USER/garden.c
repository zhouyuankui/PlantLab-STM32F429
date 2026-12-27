#include "garden.h"
void garden_reset(Garden *g)
{
    g->growth=20; g->water=70; g->elapsed=0; g->rain=0; g->feed=0;
}
void garden_water(Garden *g)
{
    g->water=g->water>75 ? 100 : g->water+25;
    g->rain=3;
}
Climate garden_climate(const Garden *g)
{
    static const int low[]={18,15,12},high[]={30,38,26};
    static const int dry[]={40,15,45},wet[]={75,65,80};
    unsigned s=g->species%3;
    if (!g->valid) return NO_DATA;
    if (g->temp<low[s]) return CHILLY;
    if (g->temp>high[s]) return HOT;
    if (g->humidity<dry[s]) return DRY;
    if (g->humidity>wet[s]) return DAMP;
    if (g->water<20) return THIRSTY;
    return MILD;
}
const char *garden_label(Climate c)
{
    static const char * const label[]={"DHT11?","COMFY","COLD","HOT","DRY","WET","WATER!"};
    return label[c];
}
const char *garden_stage(const Garden *g)
{
    return g->growth<18 ? "Wilted" : g->growth<42 ? "Seedling" :
           g->growth<68 ? "Leaves" : g->growth<85 ? "Budding" : "Bloom";
}
/* One call per second. Water is a simulated reserve, not measured soil moisture. */
void garden_tick(Garden *g, unsigned demo)
{
    unsigned loss;
    Climate c=garden_climate(g);
    if (g->rain) --g->rain;
    if (c==NO_DATA) return;
    if (++g->elapsed<(demo?1U:10U)) return;
    g->elapsed=0;
    loss=(c==HOT || c==DRY) ? 2U : 1U;
    g->water=g->water>loss ? g->water-loss:0U;
    if (c==MILD) {
        g->growth+=g->feed?5U:3U;
        if(g->growth>100)g->growth=100;
        if(g->feed)g->feed--;
    }
    else g->growth=g->growth<4 ? 0 : g->growth-4;
}
void garden_preset(Garden *g,unsigned scenario)
{
    static const int levels[4][2]={{24,60},{40,25},{10,55},{25,92}};
    g->temp=levels[scenario%4][0]; g->humidity=levels[scenario%4][1];g->valid=1;
}
