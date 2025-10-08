#ifndef CRITICALPATH_H
#define CRITICALPATH_H 1

#ifndef __STDC_FORMAT_MACROS
#define __STDC_FORMAT_MACROS
#endif

#include <atomic>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <inttypes.h>
#include <mutex>
#include <sys/resource.h>
#include <unistd.h>

#include "containers.h"
#include "parse_flags.h"

#if (defined __APPLE__ && defined __MACH__)
#include <dlfcn.h>
#endif

using namespace __otfcpt;

#include <stdio.h>
#include <stdlib.h>

#include <omp-tools.h>

#include "ipc-data.h"

#ifdef EE_CPT
#include "likwid.h"
#include "likwidHandler.h"
#endif

//#define DEBUG_CLOCKS 1
#ifdef DEBUG_CLOCKS
#define BUILD_DEBUG_CLOCKS(c) c
#else
#define BUILD_DEBUG_CLOCKS(c)
#endif

extern int myProcId;
extern bool useMpi;
extern double localTimeOffset;

double getTime();

#define analysis_flags get_otfcpt_flags()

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
  double refValue{0};   // time?
  double depValue{0}; // energy?
  std::mutex dmMutex{};
  bool stopped{true};
#ifdef EE_CPT
  uint32_t energy_before{0};
  bool energy_measured{false};
#endif

public:
  void maxUpdate(const DependentMetric &other) {
    std::unique_lock<std::mutex> lock(dmMutex);
    if (refValue < other.refValue) {
      refValue = other.refValue;
      depValue = other.depValue;
    }
  }

#ifdef EE_CPT
  void Start(const DependentMetric &ref, uint32_t energy_before_local) {
#else
  void Start(const DependentMetric &ref) {
#endif
    assert(stopped);
    assert(refValue >= 0 && refValue < 1000000);
    stopped = false;
    refValue -= ref.refValue;
#ifdef EE_CPT
    energy_before = energy_before_local;
    energy_measured = true;
#else
    depValue -= ref.depValue;
#endif
  }
#ifdef EE_CPT
  void Stop(const DependentMetric &ref, uint32_t energy_after, bool save_energy_measurement = true) {
#else
  void Stop(const DependentMetric &ref) {
#endif
    assert(!stopped);
    assert(refValue < 0);
    stopped = true;
    refValue += ref.refValue;
#ifdef EE_CPT
    if (save_energy_measurement) {
      if (energy_measured)
        depValue += likwidPowerPrint(energy_before, energy_after, PKG);
      energy_measured = false;
    }
#else
    depValue += ref.depValue;
#endif
  }
#ifdef EE_CPT
  void StopEnergy(uint32_t energy_after) {
    if (energy_measured)
      depValue += likwidPowerPrint(energy_before, energy_after, PKG);
     energy_measured = false;
  }
#endif
#ifdef EE_CPT
  void Reset(double t = 0, double e = 0) {
#else
  void Reset(double t = 0) {
#endif
    refValue = t;
#ifdef EE_CPT
    depValue = e;
#else
    depValue = 0;
#endif
    stopped = true;
  }
  DependentMetric(double t) : refValue(t), stopped(t >= 0) {}
  DependentMetric() {}
  DependentMetric(const depMetric &values)
      : refValue(values.fvalues[0]), depValue(values.ivalues[0]) {}
  void loadValues(depMetric &values) {
    values.fvalues[0] = refValue;
    values.ivalues[0] = depValue;
  }
  double getTime() { return refValue; }
#ifdef EE_CPT
  double getEnergy() { return depValue; }
#endif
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
#ifdef DEBUG_CLOCKS
    if (std::strstr(prefix2, "MPI") != nullptr)
      return;
    printf("%s %s: ucp=%lf, uct=%lf, ucc=%lf, omp=%lf, omt=%lf, omc=%lf, "
#ifdef EE_CPT_DEBUG
           "oop=%lf, oot=%lf, ooc=%lf\n"
           "         ucp=%lf, uct=%lf, ucc=%lf, omp=%lf, omt=%lf, omc=%lf, oop=%lf, oot=%lf, ooc=%lf\n",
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
#else
           "oop=%lf, oot=%lf, ooc=%lf\n",
           prefix1, prefix2, useful_computation_proc.getTime(),
           useful_computation_thread.getTime(),
           useful_computation_critical.getTime(), outsidempi_proc.getTime(),
           outsidempi_thread.getTime(), outsidempi_critical.getTime(),
           outsideomp_proc.getTime(), outsideomp_thread.getTime(),
           outsideomp_critical.getTime());
#endif
#endif
  }

  void *operator new(size_t size) { return malloc(size); }

  void operator delete(void *p) { free(p); }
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
      pers{0}, probe{0};
  void add(const MPI_COUNTS& o) {
    send += o.send;
    recv += o.recv;
    isend += o.isend;
    irecv += o.irecv;
    coll += o.coll;
    icoll += o.icoll;
    test += o.test;
    wait += o.wait;
    pers += o.pers;
    probe += o.probe;
  }

  void *operator new(size_t size) { return malloc(size); }

  void operator delete(void *p) { free(p); }
};

struct omptCounts {
  int taskCreate{0};
  int taskSchedule{0};
  int implTaskBegin{0};
  int implTaskEnd{0};
  int syncRegionBegin{0};
  int syncRegionEnd{0};
  int mutexAcquire{0};
  void add(const omptCounts& o){
    taskCreate += o.taskCreate;
    taskSchedule += o.taskSchedule;
    implTaskBegin += o.implTaskBegin;
    implTaskEnd += o.implTaskEnd;
    syncRegionBegin += o.syncRegionBegin;
    syncRegionEnd += o.syncRegionEnd;
    mutexAcquire += o.mutexAcquire;
  }

  void *operator new(size_t size) { return malloc(size); }

  void operator delete(void *p) { free(p); }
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

#ifdef EE_CPT
  void Stop(ClockContext cc = CLOCK_OMP, const char *loc = NULL, bool do_energy_measurement = true) {
#else
  void Stop(ClockContext cc = CLOCK_OMP, const char *loc = NULL) {
#endif
    if (cc != CLOCK_OMP_ONLY && !analysis_flags->running)
      return;
#ifdef EE_CPT
    Stop(getTime(), cc, loc, do_energy_measurement);
#else
    Stop(getTime(), cc, loc);
#endif
  }

#ifdef EE_CPT
  void Stop(double time, ClockContext cc = CLOCK_OMP, const char *loc = NULL, bool do_energy_measurement = true) {
#else
  void Stop(double time, ClockContext cc = CLOCK_OMP, const char *loc = NULL) {
#endif
    T ref{time};
#ifdef EE_CPT
    uint32_t energy_measurement = 0;
    if (do_energy_measurement)
      energy_measurement = likwidPowerStop(0, PKG);
#endif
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
#ifdef EE_CPT
        this->useful_computation_critical.Stop(ref, energy_measurement, do_energy_measurement);
        this->useful_computation_thread.Stop(ref, energy_measurement, do_energy_measurement);
        this->useful_computation_proc.Stop(ref, energy_measurement, do_energy_measurement);
#else
        this->useful_computation_critical.Stop(ref);
        this->useful_computation_thread.Stop(ref);
        this->useful_computation_proc.Stop(ref);
#endif
      }
      if (cc != CLOCK_OMP) {
        assertMpiStopped(false);
        stopped_mpi_clock = true;
#ifdef EE_CPT
        this->outsidempi_proc.Stop(ref, energy_measurement, do_energy_measurement);
        this->outsidempi_critical.Stop(ref, energy_measurement, do_energy_measurement);
        this->outsidempi_thread.Stop(ref, energy_measurement, do_energy_measurement);
#else
        this->outsidempi_proc.Stop(ref);
        this->outsidempi_critical.Stop(ref);
        this->outsidempi_thread.Stop(ref);
#endif
      }
    }
    if (cc != CLOCK_MPI && cc != CLOCK_MPI_ONLY) {
      if (openmp_thread)
        assertOmpStopped(false);
      stopped_omp_clock = true;
#ifdef EE_CPT
      this->outsideomp_thread.Stop(ref, energy_measurement, do_energy_measurement);
      this->outsideomp_critical.Stop(ref, energy_measurement, do_energy_measurement);
      this->outsideomp_proc.Stop(ref, energy_measurement, do_energy_measurement);
#else
      this->outsideomp_thread.Stop(ref);
      this->outsideomp_critical.Stop(ref);
      this->outsideomp_proc.Stop(ref);
#endif
    }
#if DEBUG_CLOCKS
    this->Print("Stopped at ", loc);
#endif
  }

#ifdef EE_CPT
  void StopEnergy(uint32_t energy_after) {
    this->useful_computation_critical.StopEnergy(energy_after);
    this->useful_computation_thread.StopEnergy(energy_after);
    this->useful_computation_proc.StopEnergy(energy_after);
    this->outsideomp_thread.StopEnergy(energy_after);
    this->outsideomp_critical.StopEnergy(energy_after);
    this->outsideomp_proc.StopEnergy(energy_after);
  }
#endif

  void Start(ClockContext cc = CLOCK_OMP, const char *loc = NULL) {
    if (!analysis_flags->running)
      return;
    Start(getTime(), cc, loc);
  }

  void Start(double time, ClockContext cc = CLOCK_OMP, const char *loc = NULL) {
    T ref{time};
#ifdef EE_CPT
    uint32_t energy_measurement = likwidPowerStart(0, PKG);
#endif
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
#ifdef EE_CPT
        this->useful_computation_critical.Start(ref, energy_measurement);
        this->useful_computation_thread.Start(ref, energy_measurement);
        this->useful_computation_proc.Start(ref, energy_measurement);
#else
        this->useful_computation_critical.Start(ref);
        this->useful_computation_thread.Start(ref);
        this->useful_computation_proc.Start(ref);
#endif
      }
      if (cc != CLOCK_OMP) {
        assertMpiStopped(true);
        stopped_mpi_clock = false;
#ifdef EE_CPT
        this->outsidempi_proc.Start(ref, energy_measurement);
        this->outsidempi_critical.Start(ref, energy_measurement);
        this->outsidempi_thread.Start(ref, energy_measurement);
#else
        this->outsidempi_proc.Start(ref);
        this->outsidempi_critical.Start(ref);
        this->outsidempi_thread.Start(ref);
#endif
      }
    }
    if (cc != CLOCK_MPI && cc != CLOCK_MPI_ONLY) {
      if (openmp_thread)
        assertOmpStopped(true);
      stopped_omp_clock = false;
#ifdef EE_CPT
      this->outsideomp_thread.Start(ref, energy_measurement);
      this->outsideomp_critical.Start(ref, energy_measurement);
      this->outsideomp_proc.Start(ref, energy_measurement);
#else
      this->outsideomp_thread.Start(ref);
      this->outsideomp_critical.Start(ref);
      this->outsideomp_proc.Start(ref);
#endif
    }
#if DEBUG_CLOCKS
    this->Print("Started at ", loc);
#endif
  }

  void *operator new(size_t size) { return malloc(size); }

  void operator delete(void *p) { free(p); }
};

typedef SYNC_CLOCK ompt_tsan_clockid;
extern thread_local THREAD_CLOCK *thread_local_clock;
extern Vector<THREAD_CLOCK *> *thread_clocks;
extern Vector<omptCounts *> *thread_counts;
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