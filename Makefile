CXXFLAGS=-gdwarf-4 -fopenmp -O3 -std=c++17 -DUSE_MPI -fPIC -I$(PWD)
LDFLAGS=
MPI?=openmpi
CXX=time clang++
WRAP?=external/wrap/wrap.py
MPICXX=time clang++
MPICC?=clang
MPIRUN?=mpiexec

lib: libEECPT.$(MPI).so

TOOL-OBJS = tracking.$(MPI).o

%.$(MPI).o : %.cpp tracking.h handle-data.h timing.h criticalPath.h Makefile
	$(MPICXX) -c $(CXXFLAGS) $(CPPFLAGS) $< -o $@
	
%.$(MPI).$(MPI).o : %.$(MPI).cpp tracking.h handle-data.h timing.h Makefile
	$(MPICXX) -c $(CXXFLAGS) $(CPPFLAGS) $< -o $@

libEECPT.$(MPI).so : $(TOOL-OBJS)
	$(MPICXX) -shared -fPIC $^ $(CXXFLAGS) $(LDFLAGS) $(CPPFLAGS) -o $@
	
clean:
	rm -f *.o *~ tests/*.o
mrproper: clean
	rm -f *.mpich *.openmpi *.intelmpi *.so
