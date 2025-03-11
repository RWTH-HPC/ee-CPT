#include "tracking.h"

#ifdef USE_ERRHANDLER
#include <sys/types.h>
#include <unistd.h>
static MPI_Errhandler CommErrHandler{MPI_ERRHANDLER_NULL};

static void myMpiErrHandler(MPI_Comm* comm, int* errCode, ...){
  printf("Handling MPI Error %i at pid %i\n", *errCode, getpid());
  sleep(100);
  abort();
}
void createErrHandler(){ 
   MPI_Comm_create_errhandler(myMpiErrHandler, &CommErrHandler);
}
void registerErrHandler(MPI_Comm comm){
  MPI_Comm_set_errhandler(comm, CommErrHandler);
}
#endif

#ifdef HANDLE_OP
template <> MPI_Op OpData::nullHandle{MPI_OP_NULL};
OpFactory of;
MapListOpFactory mof;
#endif
#ifdef HANDLE_WIN
template <> MPI_Win WinData::nullHandle{MPI_WIN_NULL};
WinFactory wf;
MapListWinFactory mwf;
#endif
#ifdef HANDLE_TYPE
template <> MPI_Datatype TypeData::nullHandle{MPI_DATATYPE_NULL};
TypeFactory tf{};
MapListTypeFactory mtf{};
#endif
#ifdef HANDLE_FILE
template <> MPI_File FileData::nullHandle{MPI_FILE_NULL};
FileFactory ff;
MapListFileFactory mff;
#endif
#ifdef HANDLE_COMM
template <>
bool AbstractHandleFactory<MPI_Comm, CommData>::isPredefined(MPI_Comm handle) {
  return handle == MPI_COMM_NULL || handle == MPI_COMM_WORLD ||
         handle == MPI_COMM_SELF;
}
template <> void AbstractHandleFactory<MPI_Comm, CommData>::initPredefined() {
  predefHandles[MPI_COMM_NULL].init(MPI_COMM_NULL);
  predefHandles[MPI_COMM_WORLD].init(MPI_COMM_WORLD);
  predefHandles[MPI_COMM_SELF].init(MPI_COMM_SELF);
}
MPI_Comm CommData::nullHandle{MPI_COMM_NULL};
CommFactory cf;
MapListCommFactory mcf;
#endif
#ifdef HANDLE_GROUP
template <>
bool AbstractHandleFactory<MPI_Group, GroupData>::isPredefined(
    MPI_Group handle) {
  return handle == MPI_GROUP_NULL || handle == MPI_GROUP_EMPTY;
}
template <> void AbstractHandleFactory<MPI_Group, GroupData>::initPredefined() {
  predefHandles[MPI_GROUP_NULL].init(MPI_GROUP_NULL);
  predefHandles[MPI_GROUP_EMPTY].init(MPI_GROUP_EMPTY);
}
template <> MPI_Group GroupData::nullHandle{MPI_GROUP_NULL};
GroupFactory gf;
MapListGroupFactory mgf;
#endif
#ifdef HANDLE_REQUEST
MPI_Request RequestData::nullHandle{MPI_REQUEST_NULL};
RequestFactory rf;
MapListRequestFactory mrf;
#endif
#if defined(HAVE_SESSION) && defined(HANDLE_SESSION)
template <> MPI_Session SessionData::nullHandle{MPI_SESSION_NULL};
SessionFactory sf;
MapListSessionFactory msf;
#endif

int ipcData::num_uc_double{NUM_UC_DOUBLE};
int ipcData::num_uc_int64{NUM_UC_INT64};
MPI_Datatype ipcData::ipcMpiType{MPI_DATATYPE_NULL};
MPI_Op ipcData::ipcMpiOp{MPI_OP_NULL};

void maxloc(depMetric *, depMetric *, int *, MPI_Datatype *);

void maxloc(depMetric *invec, depMetric *inoutvec, int *len,
            MPI_Datatype *dtype) {
  assert(ipcData::ipcMpiType == *dtype);
  for (int i = 0; i < *len; i++) {
    if (inoutvec[i].fvalues[0] < invec[i].fvalues[0]) {
      for (int j = 0; j < ipcData::num_uc_double; j++)
        inoutvec[i].fvalues[j] = invec[i].fvalues[j];
      for (int j = 0; j < ipcData::num_uc_int64; j++)
        inoutvec[i].ivalues[j] = invec[i].ivalues[j];
    }
  }
}

void ipcData::initIpcData() {
  if (num_uc_int64 > 0) {
    depMetric tempData{};
    MPI_Aint displs[2];
    PMPI_Get_address(tempData.fvalues, displs);
    PMPI_Get_address(tempData.ivalues, displs + 1);
    MPI_Datatype struType = MPI_DATATYPE_NULL;
    displs[1] -= displs[0];
    displs[0] = 0;
    MPI_Datatype types[] = {MPI_DOUBLE, MPI_INT64_T};
    int blengths[] = {num_uc_double, num_uc_int64};
    PMPI_Type_create_struct(2, blengths, displs, types, &struType);
    PMPI_Type_create_resized(struType, 0, sizeof(depMetric), &ipcMpiType);
    PMPI_Type_commit(&ipcMpiType);
    PMPI_Type_free(&struType);
    PMPI_Op_create((MPI_User_function *)maxloc, 1, &ipcMpiOp);
  } else {
    ipcMpiType = MPI_DOUBLE;
    ipcMpiOp = MPI_MAX;
  }
}
void ipcData::finiIpcData() {
  if (ipcMpiType != MPI_DATATYPE_NULL && ipcMpiType != MPI_DOUBLE)
    PMPI_Type_free(&ipcMpiType);
  if (ipcMpiOp != MPI_MAX)
    PMPI_Op_free(&ipcMpiOp);
}
