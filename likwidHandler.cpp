#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include "likwidHandler.h"

#ifdef LIKWID
#include "likwid.h"
#define MSR_PKG_ENERGY_STATUS           0x611
#define MSR_PP0_ENERGY_STATUS           0x639
#define MSR_PP1_ENERGY_STATUS           0x641
#define MSR_DRAM_ENERGY_STATUS          0x619
#define MSR_PLATFORM_ENERGY_STATUS      0x64D
#endif

int is_rapl_available = 0;

void likwidPowerInit() {
    int cpuid = 0;
    int topo_initialized = topology_init();
    if (topo_initialized < 0) {
        printf("topology_init error");
        return;
    }
    is_rapl_available = power_init(cpuid);
//    HPMaddThread(cpuid);
}

void likwidPowerFinalize() {
    power_finalize();
}

uint32_t likwidPowerRead(int cpuId) {
    uint64_t tmpPKG = 0x0ULL;
    uint64_t tmpPP0 = 0x0ULL;
    uint64_t tmpPP1 = 0x0ULL;
    uint64_t tmpDRAM = 0x0ULL;

    printf("\n\n--------LIKWID Power Read:--------\n");
    power = power_read(cpuid, MSR_PKG_ENERGY_STATUS, (uint32_t*)&tmpPKG);
    printf("MSR_PKG_ENERGY_STATUS   :%x\n", tmpPKG);
    power = power_read(cpuid, MSR_PP0_ENERGY_STATUS, (uint32_t*)&tmpPP0);
    printf("MSR_PP0_ENERGY_STATUS   :%x\n", tmpPP0);
    power = power_read(cpuid, MSR_PP1_ENERGY_STATUS, (uint32_t*)&tmpPP1);
    printf("MSR_PP1_ENERGY_STATUS   :%x\n", tmpPP1);
    power = power_read(cpuid, MSR_DRAM_ENERGY_STATUS, (uint32_t*)&tmpDRAM);
    printf("MSR_DRAM_ENERGY_STATUS  :%x\n", tmpDRAM);
    printf("\n\n----------------------------------\n");

    return data;
}

uint32_t likwidPowerStart(int cpuId, PowerType domain) {
    PowerData powerdata;
    powerdata.before = 0;
    powerdata.domain = domain;
    power_start(&powerdata, cpuId, domain);
    return powerdata.before;
}

uint32_t likwidPowerStop(int cpuId, PowerType domain) {
    PowerData powerdata;
    powerdata.after = 0;
    powerdata.domain = domain;
    power_stop(&powerdata, cpuId, domain);
    return powerdata.after;
}

void likwidPowerPrint(uint32_t before, uint32_t after, PowerType domain) {
    PowerData powerdata;
    powerdata.before = before;
    powerdata.after = after;
    powerdata.domain = domain;
    double energy = power_printEnergy(&powerdata);
    printf("Energy: %f\n", energy);
}

void likwidPowerInfo() {
    printf("\n\n-------------LIKWID Info--------------\n");

    printf("CPU Family: %x\n", get_cpuInfo()->family);
    printf("CPU Model: %x\n", get_cpuInfo()->model);
    PowerInfo* power_info = get_powerInfo();
    printf("Has RAPL: %d\n\n", power_info->hasRAPL);

    for(int i = 0; i < NUM_POWER_DOMAINS; i++) {
        printf("Name: %s (%x)\n", power_names[power_info->domains[i].type], power_info->domains[i].type);
        printf("Energy Unit: %f\n", power_info->domains[i].energyUnit);
        printf("Support Status: %d\n", power_info->domains[i].supportFlags & POWER_DOMAIN_SUPPORT_STATUS);
        printf("Support Perf: %d\n", power_info->domains[i].supportFlags & POWER_DOMAIN_SUPPORT_PERF);
        printf("Support Policy: %d\n", power_info->domains[i].supportFlags & POWER_DOMAIN_SUPPORT_POLICY);
        printf("Support Limit: %d\n", power_info->domains[i].supportFlags & POWER_DOMAIN_SUPPORT_LIMIT);
        printf("Support Info: %d\n", power_info->domains[i].supportFlags & POWER_DOMAIN_SUPPORT_INFO);
        printf("TDP: %f\n", power_info->domains[i].tdp);
        printf("Min Power: %f\n", power_info->domains[i].minPower);
        printf("Max Power: %f\n", power_info->domains[i].maxPower);
        printf("Max Time Window: %f\n\n", power_info->domains[i].maxTimeWindow);
    }

    printf("--------------------------------------\n");
}
