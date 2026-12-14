# Tests of the MPI island transport (Beagle::IslandMPI). Included by
# tests/CMakeLists.txt only with BEAGLE_MPI.

add_executable(beagle_island_mpi_tests test_island_mpi.cpp)
target_link_libraries(beagle_island_mpi_tests PRIVATE Beagle::IslandMPI)
beagle_target_warnings(beagle_island_mpi_tests)
set_target_properties(beagle_island_mpi_tests PROPERTIES CXX_EXTENSIONS OFF)

# Three islands as three MPI processes: two send interleaved messages, some of
# 300 KB, to the third, which checks that none is mixed, lost or reordered per
# (sender, recipient); then the addresses, the timeout and close() (an island
# that closes first still takes the large messages sent to it afterwards).
if(MPIEXEC_EXECUTABLE)
  add_test(NAME unit_island_mpi
    COMMAND ${MPIEXEC_EXECUTABLE} ${MPIEXEC_NUMPROC_FLAG} 3 ${MPIEXEC_PREFLAGS}
            $<TARGET_FILE:beagle_island_mpi_tests> ${MPIEXEC_POSTFLAGS})
  set_tests_properties(unit_island_mpi PROPERTIES LABELS unit TIMEOUT 120)
else()
  message(WARNING "BEAGLE_MPI is ON but FindMPI found no mpiexec (MPIEXEC_EXECUTABLE): "
                  "test unit_island_mpi is not registered.")
endif()

# Without mpiexec and MPI_Init: the transport reports that MPI is not initialized.
add_test(NAME unit_island_mpi_noinit COMMAND beagle_island_mpi_tests --no-init)
set_tests_properties(unit_island_mpi_noinit PROPERTIES LABELS unit TIMEOUT 60)
