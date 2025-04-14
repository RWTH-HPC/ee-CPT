# EE-CPT

Critical path approach on the energy efficiency

More on the documentation: https://osstools.hpc.rwth-aachen.de/hedgedoc/YUdbnwGxSMmVF5hnGGF4iA?both

## CLAIX18 Run

### Preparing the environment

- gompi setup needs to use Clang attached
	```
		module purge
		module load gompi/2022a
		module load Clang
		module load likwid/5.2.2
	```
	
- before running the `Makefile`: 
	```
		export MPICH_CC=clang; export MPICH_CXX=clang++;
		export OMPI_CC=clang; export OMPI_CXX=clang++;
	```

- export the needed libraries: 
	```
		export LD_PRELOAD=/work/rwth1403/rwth-hpc-repo/ee-cpt/libEECPT.openmpi.so
		export OMP_TOOL_LIBRARIES=/work/rwth1403/rwth-hpc-repo/ee-cpt/libEECPT.openmpi.so
	```

## CLAIX23 Run

Since it works with Intel MPI, only uses Intel compilers

```
module purge
module load iimpi
module load likwid
```
	
## TODO

- create imbalanced openmp code for testing the energy read

- measure the cost of performing power_read in CLAIX (time spent, ideal frequency of checking power info) - maybe a comparison with `perf`

- Helper for: 
	- handling Likwid, 
	- handling libusermetric 
			- send any data format to the monitoring systems 
			- reference: https://docs.influxdata.com/influxdb/cloud/reference/syntax/line-protocol/
			- LMS: https://github.com/RRZE-HPC/LMS/tree/master/nodes/libusermetric
	- handling communication with cluster cockpit (NATS/libcurl) 
			- to receive data from the library: https://github.com/ClusterCockpit/cc-metric-collector/tree/main/receivers
			- to do the power capping: 
					- https://github.com/ClusterCockpit/cc-node-controller 
					- https://github.com/ClusterCockpit/cc-energy-manager - golden ratio algorithm
	- [most viable] sending via NATS to be received by cluster cockpit - https://github.com/nats-io/nats.c 
	
- Receiving data: 
	- handler to receive information from CC/other node info and act upon it 
	- to think about: strategy to react on the data - instantly/at certain safe points

- [Good to have] benchmarking overhead from libusermetric & NATS
- Handle cases with long parallel regions (PowerDomain->maxTimeWindow)

## References 

- ExaHype energy module: https://www5.in.tum.de/exahype/source/ExaHyPE/html/de/d25/LikwidPowerAndEnergyMonitoringModule_8cpp_source.html
- Likwid User Metric: https://github.com/RRZE-HPC/LMS/tree/master/nodes/libusermetric 
- Implementation with PAPI: https://git-ce.rwth-aachen.de/hpc-research/openmp/llvm-project/-/blob/profiler_rebased2/openmp/tools/profiler/ompt-profiler.h?ref_type=heads
