#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include "likwidHandler.h"
#include <iostream>

#include "likwid.h"
#define MSR_PKG_ENERGY_STATUS           0x611
#define MSR_PP0_ENERGY_STATUS           0x639
#define MSR_PP1_ENERGY_STATUS           0x641
#define MSR_DRAM_ENERGY_STATUS          0x619
#define MSR_PLATFORM_ENERGY_STATUS      0x64D

int is_rapl_available = 0;
double energy_unit = 0.000061;

void likwidPowerInit() {
  int cpuid = 0;
//#ifdef EE_CPT_DEBUG
//  perfmon_setVerbosity(3);
//#endif
  int topo_initialized = topology_init();
  if (topo_initialized < 0) {
      printf("topology_init error");
      return;
  }
  is_rapl_available = power_init(cpuid);
}

void likwidPowerFinalize() {
  power_finalize();
  topology_finalize();
}

void likwidPowerRead(int cpuId, bool verbose) {
  uint32_t tmpPKG = 0x0UL;
  uint32_t tmpPP0 = 0x0UL;
  uint32_t tmpPP1 = 0x0UL;
  uint32_t tmpDRAM = 0x0UL;
  uint32_t tmpPLATFORM = 0x0UL;

  power_read(cpuId, MSR_PKG_ENERGY_STATUS, &tmpPKG);
//  power_read(cpuId, MSR_PP0_ENERGY_STATUS, &tmpPP0);
//  power_read(cpuId, MSR_PP1_ENERGY_STATUS, &tmpPP1);
  power_read(cpuId, MSR_DRAM_ENERGY_STATUS, &tmpDRAM);
//  power_read(cpuId, MSR_PLATFORM_ENERGY_STATUS, &tmpPLATFORM);

  if (verbose) {
    std::cerr << ("\n--------LIKWID Power Read:--------\n");
    std::cerr << "MSR_PKG_ENERGY_STATUS  :" << tmpPKG * energy_unit << std::endl;
//    printf("MSR_PP0_ENERGY_STATUS  :%f\n", tmpPP0 * energy_unit);
//    printf("MSR_PP1_ENERGY_STATUS  :%f\n", tmpPP1 * energy_unit);
    std::cerr << "MSR_DRAM_ENERGY_STATUS :" << tmpDRAM * energy_unit << std::endl;
//    printf("MSR_PLATFORM_ENERGY_STATUS :%f\n", tmpPLATFORM * energy_unit);
    std::cerr << ("----------------------------------\n");
  }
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

double likwidPowerPrint(uint32_t before, uint32_t after, PowerType domain) {
  PowerData powerdata;
  powerdata.before = before;
  powerdata.after = after;
  powerdata.domain = domain;
  double val = power_printEnergy(&powerdata);
  return val;
}

double likwidRAPLWrapEnergy(PowerType domain) {
  PowerInfo_t info = get_powerInfo();
  return info->domains[domain].energyUnit * (double)(1ULL << 32);
}

double likwidRAPLMaxPower(PowerType domain) {
  PowerInfo_t info = get_powerInfo();
  return info->domains[domain].maxPower;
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
    printf("Support Status: %llu\n", power_info->domains[i].supportFlags & POWER_DOMAIN_SUPPORT_STATUS);
    printf("Support Perf: %llu\n", power_info->domains[i].supportFlags & POWER_DOMAIN_SUPPORT_PERF);
    printf("Support Policy: %llu\n", power_info->domains[i].supportFlags & POWER_DOMAIN_SUPPORT_POLICY);
    printf("Support Limit: %llu\n", power_info->domains[i].supportFlags & POWER_DOMAIN_SUPPORT_LIMIT);
    printf("Support Info: %llu\n", power_info->domains[i].supportFlags & POWER_DOMAIN_SUPPORT_INFO);
    printf("TDP: %f\n", power_info->domains[i].tdp);
    printf("Min Power: %f\n", power_info->domains[i].minPower);
    printf("Max Power: %f\n", power_info->domains[i].maxPower);
    printf("Max Time Window: %f\n\n", power_info->domains[i].maxTimeWindow);
  }

  printf("--------------------------------------\n");
}
