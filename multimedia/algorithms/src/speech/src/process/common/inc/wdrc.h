#ifndef WDRC_H
#define WDRC_H

#include "plat_types.h"

typedef struct
{
    float CT;
    float CS;
    float WT;
    float WS;
    float ET;
    float ES;
    float G;
} wdrc_config;

static POSSIBLY_UNUSED float wdrc_process(float XdB, const wdrc_config *cfg)
{
    float G = 0.f;

    if (XdB > cfg->CT) {
        G = cfg->CS * (cfg->CT - XdB);
    } else if (XdB > cfg->WT) {
        G = 0.f;
    } else if (XdB > cfg->ET) {
        G = cfg->WS * (cfg->WT - XdB);
    } else {
        G = cfg->ES * (cfg->ET - XdB) + cfg->WS * (cfg->WT - cfg->ET);
    }

    return G + cfg->G;
}

#endif