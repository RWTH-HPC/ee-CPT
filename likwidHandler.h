#ifndef LIKWIDHANDLER_H
#define LIKWIDHANDLER_H

#include "likwid.h"

void likwidPowerInit();

void likwidPowerFinalize();

uint32_t likwidPowerRead(int cpuId);

uint32_t likwidPowerStart(int cpuId, PowerType domain);

uint32_t likwidPowerStart(int cpuId, PowerType domain);

uint32_t likwidPowerStop(int cpuId, PowerType domain);

void likwidPowerPrint(uint32_t before, uint32_t after, PowerType domain);

void likwidPowerInfo();

#endif //LIKWIDHANDLER_H
