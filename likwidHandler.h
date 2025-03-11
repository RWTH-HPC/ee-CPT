#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>

#ifdef LIKWID
#include "likwid.h"
#define MSR_PKG_ENERGY_STATUS           0x611
#define MSR_PP0_ENERGY_STATUS           0x639
#define MSR_PP1_ENERGY_STATUS           0x641
#define MSR_DRAM_ENERGY_STATUS          0x619
#define MSR_PLATFORM_ENERGY_STATUS      0x64D

#endif

// /dev/shm/easybuild/eb-session.2025-01-09T10-20-18/easybuild.2025_01_09-10_30_55/likwid/5.4.0/GCCcore-11.3.0/likwid-5.4.0

void likwidPowerRead() {
	printf("\n\n----------------LIKWID----------------\n\n");
	int cpuid = 0;
	int likwid_init = topology_init();
	if (likwid_init < 0) {
		printf("topology_init error");
        return;
	}
    printf("HW threads in the system: %x\n", get_cpuTopology()->activeHWThreads);
    for (int i = 0; i < get_cpuTopology()->activeHWThreads; i++) {
        printf("%d  apicId %d  coreId %d  inCpuSet %d  packageId %d  threadId %d\n", i,
               (get_cpuTopology()->threadPool[i]).apicId,
               (get_cpuTopology()->threadPool[i]).coreId,
               (get_cpuTopology()->threadPool[i]).inCpuSet,
               (get_cpuTopology()->threadPool[i]).packageId,
               (get_cpuTopology()->threadPool[i]).threadId
        );
    }
    printf("CPU Family: %x\n", get_cpuInfo()->family);
    printf("CPU Model: %x\n", get_cpuInfo()->model);

    int rapl_available = power_init(cpuid);
    printf("power_init: %d\n", rapl_available);

//	if (rapl_available) {
		uint64_t tmpPKG = 0x0ULL;
		uint64_t tmpPP0 = 0x0ULL;
		uint64_t tmpPP1 = 0x0ULL;
		uint64_t tmpDRAM = 0x0ULL;
		PowerInfo* power_info = get_powerInfo();
        printf("Has RAPL: %d\n", power_info->hasRAPL);
        printf("RAPL: %d\n", power_info->hasRAPL);
		int power = 0;
		printf("\n\n--------LIKWID Power Read:--------\n");
		power = power_read(cpuid, MSR_PKG_ENERGY_STATUS, (uint32_t*)&tmpPKG);
		printf("MSR_PKG_ENERGY_STATUS   :%x\n", tmpPKG);
		power = power_read(cpuid, MSR_PP0_ENERGY_STATUS, (uint32_t*)&tmpPP0);
		printf("MSR_PP0_ENERGY_STATUS   :%x\n", tmpPP0);
		power = power_read(cpuid, MSR_PP1_ENERGY_STATUS, (uint32_t*)&tmpPP1);
		printf("MSR_PP1_ENERGY_STATUS   :%x\n", tmpPP1);
		power = power_read(cpuid, MSR_DRAM_ENERGY_STATUS, (uint32_t*)&tmpDRAM);
		printf("MSR_DRAM_ENERGY_STATUS  :%x\n", tmpDRAM);
		printf("--------------------------------------\n");
//	} else {
//		printf("RAPL is not available\n");
//	}
}
