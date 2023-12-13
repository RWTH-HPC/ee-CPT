#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>

#ifdef LIKWID
#include "likwid.h"
#endif 

void likwidPowerRead() {
	printf("\n\n--------LIKWID--------\n\n");
	int cpuid = 0; 
	int likwid_init = topology_init();
	if (likwid_init > 0) {
		printf("topology_init error");
	}
	int rapl_available = power_init(cpuid);
	if (rapl_available) {
		uint64_t tmpPKG = 0x0ULL;
		uint64_t tmpPP0 = 0x0ULL;
		uint64_t tmpPP1 = 0x0ULL;
		uint64_t tmpDRAM = 0x0ULL;
		PowerInfo* power_info = get_powerInfo();
		int power = 0;
		printf("\n\n--------LIKWID Power Read:--------\n");
		power = power_read(cpuid, 0x611, (uint32_t*)&tmpPKG);
		printf("MSR_PKG_ENERGY_STATUS   :%" PRIu64 "\n", &tmpPKG);
		power = power_read(cpuid, 0x639, (uint32_t*)&tmpPP0);
		printf("MSR_PP0_ENERGY_STATUS   :%" PRIu64 "\n", &tmpPP0);
		power = power_read(cpuid, 0x641, (uint32_t*)&tmpPP1);
		printf("MSR_PP1_ENERGY_STATUS   :%" PRIu64 "\n", &tmpPP1);
		power = power_read(cpuid, 0x619, (uint32_t*)&tmpDRAM);
		printf("MSR_DRAM_ENERGY_STATUS  :%" PRIu64 "\n", &tmpDRAM);
		printf("----------------------------------\n");
	} else {
		printf("RAPL is not available\n");
	}
	
}
