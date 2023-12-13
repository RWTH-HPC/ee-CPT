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
