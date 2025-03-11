# Random Stuff about EE-CPT

## Files

- completion-wrappers.cpp 
- critical-core.cpp --> this is where the critical path got calculated
- criticalPath.h --> where all of the clock calculation location
- gen-nb-wrappers.w --> template file
- gen-wrappers.w --> also template file
- mpi-critical.cpp 
- mpi-critical.h
- ompt-critical.cpp --> there's likwid library here
- timing.h 
- tracking.cpp
- tracking.h

## Necessary Documentation

- connecting to the ClusterCockpit https://pad.gwdg.de/ULLmLzUuQY6doq_-9xmojw#

## Plan

## TODO

- Meeting with Thomas
    - cluster-cockpit presentation from thomas grueber for Christian Wassermann and Thomas wagner
    - ee-cpt library communication with cluster-cockpit
        - can we use the FAU cluster to test library communication with cluster cockpit? 
        - or we need to have our own cluster cockpit installation

## Meetings

### 23.02.2024

- because using lua stuff in the library (belongs to the likwid)

- library --> using likwid --> using lua (that doesn't have interpreter) --> kaboom
	- the system using lua 5.2 instead of 5.3 
	- error caused by the different lua installation
	
- multiple threads are accessing register ????
	- maybe not a problem but double check
	- before the Power_init
	```
	perfmon_setVerbosity(3)
	<cmd>
	perfmon_setVerbosity(0)
	```
- handling to the monitoring daemon
	- testing with home (Thomas will send us the recipe)
	- need to build cc monitoring daemon
	- tomas will send us the instruction to setup the small cc daemon
	
	- all communication will be via nats
	- doc for cc-cockpit: https://github.com/ClusterCockpit/cc-energy-manager
	
- Friday 1 pm, once a month

### 20.03.2024 - 21.03.2024

- Reviewer is a consultant advising on how to proceed with the project
- long discussion about powersched
    - powersched sets the initial minimal budget
    - gradually powersched increase the power budget and observe if there's a performance increase
    - eventually there's a power limit that maximized the performance

Questions: 
- integration in the each partner's side
- open question with the metrics collection
	- who is doing it if likwid is also running in the runtime
	- RL: what's the impact for this? 
