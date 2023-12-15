# EE-CPT

Critical path approach on the energy efficiency

## CLAIX18 Run

### Preparing the environment

- gompi setup needs to use Clang attached
	```
		module purge
		module load gompi
		module load Clang
		module load likwid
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
	
## TODO

- confirm with Joachim if there's a bug here - YES
```
hello: ompt-critical.cpp:558: void ompt_tsan_implicit_task(ompt_scope_endpoint_t, ompt_data_t *, ompt_data_t *, unsigned int, unsigned int, int): Assertion `thread_local_clock->stopped_clock == true' failed.
```

- random segmentation fault by the end of the run, because of the MPI wrapper? - FIXED

- create imbalanced openmp code for testing the energy read

- measure the cost of performing power_read in CLAIX (time spent, ideal frequency of checking power info) - maybe a comparison with `perf`

- Helper for: handling Likwid, handling libusermetric, handling communication with cluster cockpit

- [Good to have] benchmarking overhead from libusermetric

## References 

- ExaHype energy module: https://www5.in.tum.de/exahype/source/ExaHyPE/html/de/d25/LikwidPowerAndEnergyMonitoringModule_8cpp_source.html
- Likwid User Metric: https://github.com/RRZE-HPC/LMS/tree/master/nodes/libusermetric 
