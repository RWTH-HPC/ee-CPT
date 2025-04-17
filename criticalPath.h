#ifndef CRITICALPATH_H
#define CRITICALPATH_H 1

#ifndef __STDC_FORMAT_MACROS
#define __STDC_FORMAT_MACROS
#endif

#include <algorithm>
#include <atomic>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <inttypes.h>
#include <iostream>
#include <list>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <sys/resource.h>
#include <unistd.h>
#include <unordered_map>
#include <vector>

#if (defined __APPLE__ && defined __MACH__)
#include <dlfcn.h>
#endif

#include <stdio.h>
#include <stdlib.h>

#include <omp-tools.h>

#include "ipc-data.h"

//Likwid
#ifdef LIKWID
#include "likwid.h"
#include "likwidHandler.h"
#endif

//#define DEBUG_CLOCKS 1
#ifdef DEBUG_CLOCKS
#define BUILD_DEBUG_CLOCKS(c) c
#else
#define BUILD_DEBUG_CLOCKS(c)
#endif

#define ANALYSIS_FLAGS "OTFCPT_OPTIONS"

extern int myProcId;
extern bool useMpi;
extern double localTimeOffset;

double getTime();

class AnalysisFlags {
public:
  int print_max_rss{0};
  int verbose{0};
  int enabled{1};
  int stopped{0};
  bool running{false};
  int report_data_leak{0};
  int ignore_serial{0};
  int analyze_pattern{1};
  int colorize{1};

  AnalysisFlags(const char *env) {
    if (env) {
      std::vector<std::string> tokens;
      std::string token;
      std::string str(env);
      std::istringstream iss(str);
      while (std::getline(iss, token, ' '))
        tokens.push_back(token);

      for (std::vector<std::string>::iterator it = tokens.begin();
           it != tokens.end(); ++it) {
        if (sscanf(it->c_str(), "print_max_rss=%d", &print_max_rss))
          continue;
        if (sscanf(it->c_str(), "verbose=%d", &verbose))
          continue;
        if (sscanf(it->c_str(), "start_stopped=%d", &stopped))
          continue;
        if (sscanf(it->c_str(), "report_data_leak=%d", &report_data_leak))
          continue;
        if (sscanf(it->c_str(), "enable=%d", &enabled))
          continue;
        if (sscanf(it->c_str(), "colorize=%d", &colorize))
          continue;
        if (sscanf(it->c_str(), "ignore_serial=%d", &ignore_serial))
          continue;
        std::cerr << "Illegal values for " ANALYSIS_FLAGS " variable: " << token
                  << std::endl;
      }
    }
  }
};

extern AnalysisFlags *analysis_flags;

template <typename T>
static void update_maximum(std::atomic<T> &maximum_value,
                           T const &value) noexcept {
  T prev_value = maximum_value;
  while (prev_value < value &&
         !maximum_value.compare_exchange_weak(prev_value, value)) {
  }
}

template <typename value_type>
value_type atomic_add(std::atomic<value_type> &operand,
                      value_type value_to_add);

template <>
double atomic_add<double>(std::atomic<double> &operand, double value_to_add);

template <typename value_type>
value_type atomic_add(std::atomic<value_type> &operand,
                      value_type value_to_add) {
  return operand += value_to_add;
}

class TimeMetric {
protected:
  std::atomic<double> value{0};
  bool stopped{true};

public:
  void maxUpdate(const TimeMetric &other) {
    update_maximum(value, other.value.load());
  }
  void Start(const TimeMetric &ref) {
    assert(stopped);
    assert(value >= 0 && value < 1000000);
    stopped = false;
    atomic_add(value, -ref.value.load());
  }
  void Stop(const TimeMetric &ref) {
    assert(!stopped);
    assert(value < 0);
    stopped = true;
    atomic_add(value, ref.value.load());
  }
  void Reset(double t = 0) {
    value = t;
    stopped = true;
  }
  TimeMetric(double t) : value(t), stopped(t >= 0) {}
  TimeMetric() {}
  TimeMetric(int index, const double *values) : value(values[index]) {}
  TimeMetric(int index, const depMetric *values)
      : value(values[index].fvalues[0]) {}
  void loadValues(double &values) { values = value; }
  void loadValues(depMetric &values) { values.fvalues[0] = value; }
  double getTime() { return value.load(); }
  bool isStopped() { return stopped; }
};

class DependentMetric {
protected:
  double refValue{0}; // time?
  double depValue{0}; // energy!
  std::mutex dmMutex{};
  bool stopped{true};
  uint32_t energy_before{0};

public:
  void maxUpdate(const DependentMetric &other) {
    std::unique_lock<std::mutex> lock(dmMutex);
    if (refValue < other.refValue) {
      refValue = other.refValue;
      depValue = other.depValue;
    }
  }
  void Start(const DependentMetric &ref, uint32_t energy_before_local) {
    assert(stopped);
    assert(refValue >= 0 && refValue < 1000000);
    stopped = false;
    refValue -= ref.refValue;
    energy_before = energy_before_local;
  }
  void Stop(const DependentMetric &ref, uint32_t energy_after, bool save_energy_measurement = true) {
    assert(!stopped);
    assert(refValue < 0);
    stopped = true;
    refValue += ref.refValue;
    if (save_energy_measurement) {
      if (energy_before != 0)
        depValue += likwidPowerPrint(energy_before, energy_after, PKG);
      energy_before = 0;
    }
  }
  void StopEnergy(uint32_t energy_after) {
    if (energy_before != 0)
      depValue += likwidPowerPrint(energy_before, energy_after, PKG);
    energy_before = 0;
  }
  void Reset(double t = 0, double e = 0) {
    refValue = t;
    depValue = e;
    stopped = true;
  }
  DependentMetric(double t) : refValue(t), stopped(t >= 0) {}
  DependentMetric() {}
  // TODO: change depValue(0) if using MPI
  DependentMetric(const depMetric &values)
      : refValue(values.fvalues[0]), depValue(0) {}
  void loadValues(depMetric &values) {
    values.fvalues[0] = refValue;
//    values.fvalues[0] = depValue;
  }
  double getTime() { return refValue; }
  double getEnergy() { return depValue; }
  bool isStopped() { return stopped; }
};

#if NUM_UC_INT64 > 0
using BaseMetric = DependentMetric;
#else
using BaseMetric = TimeMetric;
#endif

template <class T> struct syncClock;
using SYNC_CLOCK = syncClock<BaseMetric>;

template <class T> struct threadClock;
using THREAD_CLOCK = threadClock<BaseMetric>;

extern thread_local THREAD_CLOCK *thread_local_clock;
extern ompt_finalize_tool_t critical_ompt_finalize_tool;

template <class T> struct syncClock {
  T useful_computation_thread{};
  T useful_computation_proc{};
  T useful_computation_critical{};
  T outsidempi_proc{-1e50};
  T outsidempi_thread{-1e50};
  T outsidempi_critical{-1e50};
  T outsideomp_thread{};
  T outsideomp_proc{};
  T outsideomp_critical{};
  syncClock(double _useful_computation)
      : useful_computation_critical(_useful_computation),
        useful_computation_proc(_useful_computation),
        useful_computation_thread(_useful_computation) {}
  syncClock(double _useful_computation, double _mpi_start_time)
      : useful_computation_critical(_useful_computation),
        useful_computation_proc(_useful_computation),
        useful_computation_thread(_useful_computation),
        outsidempi_proc(_mpi_start_time), outsidempi_thread(_mpi_start_time),
        outsidempi_critical(_mpi_start_time) {}
  syncClock() {}
  void OmpHBefore();
  void OmpHAfter();
  void Print(const char *prefix1, const char *prefix2 = "") {
    printf("%s %s: ucp=%lf, uct=%lf, ucc=%lf, omp=%lf, omt=%lf, omc=%lf, "
           "oop=%lf, oot=%lf, ooc=%lf\n"
           "          ucp=%lf, uct=%lf, ucc=%lf, omp=%lf, omt=%lf, omc=%lf, oop=%lf, oot=%lf, ooc=%lf\n",
           prefix1, prefix2, useful_computation_proc.getTime(),
           useful_computation_thread.getTime(),
           useful_computation_critical.getTime(), outsidempi_proc.getTime(),
           outsidempi_thread.getTime(), outsidempi_critical.getTime(),
           outsideomp_proc.getTime(), outsideomp_thread.getTime(),
           outsideomp_critical.getTime(),
           useful_computation_proc.getEnergy(),
           useful_computation_thread.getEnergy(),
           useful_computation_critical.getEnergy(), outsidempi_proc.getEnergy(),
           outsidempi_thread.getEnergy(), outsidempi_critical.getEnergy(),
           outsideomp_proc.getEnergy(), outsideomp_thread.getEnergy(),
           outsideomp_critical.getEnergy());
  }
};

enum ClockContext {
  CLOCK_OMP,
  CLOCK_OMP_ONLY,
  CLOCK_MPI,
  CLOCK_MPI_ONLY,
  CLOCK_ALL
};

struct MPI_COUNTS {
  int send{0}, recv{0}, isend{0}, irecv{0}, coll{0}, icoll{0}, test{0}, wait{0},
      pers{0};
  void add(MPI_COUNTS o) {
    send += o.send;
    recv += o.recv;
    isend += o.isend;
    irecv += o.irecv;
    coll += o.coll;
    icoll += o.icoll;
    test += o.test;
    wait += o.wait;
    pers += o.pers;
  }
};

template <class T> struct threadClock : public syncClock<T>, MPI_COUNTS {
  int thread_id{-1};
  bool openmp_thread{false};
  bool stopped_clock{true};
  bool stopped_mpi_clock{true};
  bool stopped_omp_clock{true};

  void assertUCStopped(bool stopped = true) {
    assert(stopped_clock == stopped);
    assert(this->useful_computation_thread.isStopped() == stopped);
    assert(this->useful_computation_proc.isStopped() == stopped);
    assert(this->useful_computation_critical.isStopped() == stopped);
  }
  void assertMpiStopped(bool stopped = true) {
    assert(stopped_mpi_clock == stopped);
    assert(this->outsidempi_proc.isStopped() == stopped);
    assert(this->outsidempi_thread.isStopped() == stopped);
    assert(this->outsidempi_critical.isStopped() == stopped);
  }
  void assertOmpStopped(bool stopped = true) {
    assert(stopped_omp_clock == stopped);
    assert(this->outsideomp_thread.isStopped() == stopped);
    assert(this->outsideomp_proc.isStopped() == stopped);
    assert(this->outsideomp_critical.isStopped() == stopped);
  }

  threadClock(int threadid, double _useful_computation,
              bool _openmp_thread = false)
      : syncClock<T>(_useful_computation,
                     (!analysis_flags->running) ? 0 : -getTime()),
        thread_id(threadid), openmp_thread(_openmp_thread),
        stopped_mpi_clock(!analysis_flags->running) {}
  threadClock() {}

  void Stop(ClockContext cc = CLOCK_OMP, const char *loc = NULL, bool do_energy_measurement = true) {
    if (cc != CLOCK_OMP_ONLY && !analysis_flags->running)
      return;
    Stop(getTime(), cc, loc, do_energy_measurement);
  }

  void Stop(double time, ClockContext cc = CLOCK_OMP, const char *loc = NULL, bool do_energy_measurement = true) {
    T ref{time};
    uint32_t energy_measurement = 0;
    if (do_energy_measurement)
      energy_measurement = likwidPowerStop(0, PKG);
    assert(loc);
#if DEBUG_CLOCKS
    this->Print("Stopping at ", loc);
#endif
    if (cc != CLOCK_OMP_ONLY) {
      if (!analysis_flags->running)
        return;
      if (cc != CLOCK_MPI_ONLY) {
        if (openmp_thread)
          assertUCStopped(false);
        stopped_clock = true;
        this->useful_computation_critical.Stop(ref, energy_measurement, do_energy_measurement);
        this->useful_computation_thread.Stop(ref, energy_measurement, do_energy_measurement);
        this->useful_computation_proc.Stop(ref, energy_measurement, do_energy_measurement);
      }
      if (cc != CLOCK_OMP) {
        assertMpiStopped(false);
        stopped_mpi_clock = true;
        this->outsidempi_proc.Stop(ref, energy_measurement, do_energy_measurement);
        this->outsidempi_critical.Stop(ref, energy_measurement, do_energy_measurement);
        this->outsidempi_thread.Stop(ref, energy_measurement, do_energy_measurement);
      }
    }
    if (cc != CLOCK_MPI && cc != CLOCK_MPI_ONLY) {
      if (openmp_thread)
        assertOmpStopped(false);
      stopped_omp_clock = true;
      this->outsideomp_thread.Stop(ref, energy_measurement, do_energy_measurement);
      this->outsideomp_critical.Stop(ref, energy_measurement, do_energy_measurement);
      this->outsideomp_proc.Stop(ref, energy_measurement, do_energy_measurement);
    }
#if DEBUG_CLOCKS
    this->Print("Stopped at ", loc);
#endif
  }

  void StopEnergy(uint32_t energy_after) {
    this->useful_computation_critical.StopEnergy(energy_after);
    this->useful_computation_thread.StopEnergy(energy_after);
    this->useful_computation_proc.StopEnergy(energy_after);
    this->outsideomp_thread.StopEnergy(energy_after);
    this->outsideomp_critical.StopEnergy(energy_after);
    this->outsideomp_proc.StopEnergy(energy_after);
  }

  void Start(ClockContext cc = CLOCK_OMP, const char *loc = NULL) {
    if (!analysis_flags->running)
      return;
    Start(getTime(), cc, loc);
  }

  void Start(double time, ClockContext cc = CLOCK_OMP, const char *loc = NULL) {
    T ref{time};
    uint32_t energy_measurement = likwidPowerStart(0, PKG);

    assert(loc);
#if DEBUG_CLOCKS
    this->Print("Starting at ", loc);
#endif
    if (cc != CLOCK_OMP_ONLY) {
      if (!analysis_flags->running)
        return;
      if (cc != CLOCK_MPI_ONLY) {
        if (openmp_thread)
          assertUCStopped(true);
        stopped_clock = false;
        this->useful_computation_critical.Start(ref, energy_measurement);
        this->useful_computation_thread.Start(ref, energy_measurement);
        this->useful_computation_proc.Start(ref, energy_measurement);
      }
      if (cc != CLOCK_OMP) {
        assertMpiStopped(true);
        stopped_mpi_clock = false;
        this->outsidempi_proc.Start(ref, energy_measurement);
        this->outsidempi_critical.Start(ref, energy_measurement);
        this->outsidempi_thread.Start(ref, energy_measurement);
      }
    }
    if (cc != CLOCK_MPI && cc != CLOCK_MPI_ONLY) {
      if (openmp_thread)
        assertOmpStopped(true);
      stopped_omp_clock = false;
      this->outsideomp_thread.Start(ref, energy_measurement);
      this->outsideomp_critical.Start(ref, energy_measurement);
      this->outsideomp_proc.Start(ref, energy_measurement);
    }
#if DEBUG_CLOCKS
    this->Print("Started at ", loc);
#endif
  }
};

typedef SYNC_CLOCK ompt_tsan_clockid;
extern thread_local THREAD_CLOCK *thread_local_clock;
extern std::vector<THREAD_CLOCK *> *thread_clocks;
extern double startProgrammTime;
extern double crit_path_useful_time;

uint64_t my_next_id();

#define stopClock(t) (t)->Stop(CLOCK_OMP, __func__)
#define startClock(t) (t)->Start(CLOCK_OMP, __func__)
#define stopMpiClock(t) (t)->Stop(CLOCK_MPI, __func__)
#define startMpiClock(t) (t)->Start(CLOCK_MPI, __func__)
#define stopOmpClock(t) (t)->Stop(CLOCK_OMP_ONLY, __func__)
void resetMpiClock(THREAD_CLOCK *thread_clock);

void startTool(bool toolControl = true, ClockContext cc = CLOCK_ALL);
void stopTool();

#define OmpHappensBefore(cv) (cv)->OmpHBefore();
#define OmpHappensAfter(cv) (cv)->OmpHAfter();
void OmpClockReset(THREAD_CLOCK *cv);
void OmpClockReset(SYNC_CLOCK *cv);

void startMeasurement(double time = getTime());
void stopMeasurement(double time = getTime());

void finishMeasurement();

template <class T> void syncClock<T>::OmpHBefore() {
  if (!analysis_flags->running)
    return;
  thread_local_clock->assertUCStopped(true);
  thread_local_clock->assertOmpStopped(true);
  thread_local_clock->assertMpiStopped(false);
  useful_computation_critical.maxUpdate(
      thread_local_clock->useful_computation_critical);
  useful_computation_proc.maxUpdate(
      thread_local_clock->useful_computation_proc);
  outsidempi_critical.maxUpdate(thread_local_clock->outsidempi_critical);
  outsideomp_critical.maxUpdate(thread_local_clock->outsideomp_critical);
  outsideomp_proc.maxUpdate(thread_local_clock->outsideomp_proc);
  outsidempi_proc.maxUpdate(thread_local_clock->outsidempi_proc);
}

template <class T> void syncClock<T>::OmpHAfter() {
  if (!analysis_flags->running)
    return;
  thread_local_clock->assertUCStopped(true);
  thread_local_clock->assertOmpStopped(true);
  thread_local_clock->assertMpiStopped(false);
  thread_local_clock->useful_computation_critical.maxUpdate(
      useful_computation_critical);
  thread_local_clock->useful_computation_proc.maxUpdate(
      useful_computation_proc);
  thread_local_clock->outsidempi_critical.maxUpdate(outsidempi_critical);
  thread_local_clock->outsideomp_critical.maxUpdate(outsideomp_critical);
  thread_local_clock->outsideomp_proc.maxUpdate(outsideomp_proc);
  thread_local_clock->outsidempi_proc.maxUpdate(outsidempi_proc);
}

#endif
