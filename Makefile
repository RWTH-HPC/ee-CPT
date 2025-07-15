LIKWID_ROOT=/cvmfs/software.hpc.rwth.de/Linux/RH8/x86_64/intel/sapphirerapids/software/likwid/5.4.0-GCCcore-11.3.0

#CXXFLAGS=-gdwarf-4 -qopenmp -O3 -std=c++17 -I$(LIKWID_ROOT)/include -DUSE_MPI -DEE_CPT -fPIC -I$(PWD) -g
CXXFLAGS=-gdwarf-4 -qopenmp -O3 -std=c++17 -I$(LIKWID_ROOT)/include -DUSE_MPI -DDEBUG_CLOCKS -DEE_CPT_DEBUG -DEE_CPT -fPIC -I$(PWD) -g
#CXXFLAGS=-gdwarf-4 -qopenmp -O3 -std=c++17 -I$(LIKWID_ROOT)/include -DUSE_MPI -DDEBUG_CLOCKS -fPIC -I$(PWD)
#CXXFLAGS=-gdwarf-4 -qopenmp -O3 -std=c++17 -I$(LIKWID_ROOT)/include -DUSE_MPI -fPIC -I$(PWD)
LDFLAGS= -L$(LIKWID_ROOT)/lib -llikwid -lm
MPI?=impi
CXX=time mpiicpc
WRAP?=external/wrap/wrap.py
MPICXX=mpiicpc
MPICC=mpiicc
MPIRUN?=mpirun.$(MPI)

ifeq ($(MPI), mpich)
CXXFLAGS+= -DHAVE_COUNT -DHAVE_SESSION -DHAVE_PCOLL
endif

lib: libEECPT.$(MPI).so

TOOL-OBJS = parse_flags.$(MPI).o tracking.$(MPI).o completion-wrappers.$(MPI).o gen-nb-wrappers.$(MPI).$(MPI).o gen-wrappers.$(MPI).$(MPI).o man-wrappers.$(MPI).o critical-core.$(MPI).o mpi-critical.$(MPI).o ompt-critical.$(MPI).o likwidHandler.$(MPI).o

%.$(MPI).cpp: %.w
	$(WRAP) -s -n -c $(MPICC) $< -o $@
	sed -i -e '/ = PMPI_[^(]*_init_\?c\?(/{n;s/postRequest/postRequestInit/}' -e 's/^_EXTERN_C_ //' $@
	if (which clang-format > /dev/null 2>&1); then clang-format -i $@; fi

%.$(MPI).o : %.cpp containers.h errorhandler.h parse_flags.h tracking.h handle-data.h timing.h criticalPath.h mpi-critical.h likwidHandler.h Makefile
	$(MPICXX) -c $(CXXFLAGS) $(CPPFLAGS) $< -o $@
	
%.$(MPI).$(MPI).o : %.$(MPI).cpp containers.h errorhandler.h parse_flags.cpp tracking.h handle-data.h timing.h criticalPath.h mpi-critical.h likwidHandler.h Makefile
	$(MPICXX) -c $(CXXFLAGS) $(CPPFLAGS) $< -o $@

libEECPT.$(MPI).so : $(TOOL-OBJS)
	$(MPICXX) -shared -fPIC $^ $(CXXFLAGS) $(LDFLAGS) $(CPPFLAGS) -o $@

clean:
	rm -f *.o *~ tests/*.o
mrproper: clean
	rm -f *.mpich *.openmpi *.intelmpi *.so
