+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+

Island model (island_maxfct): the maxfct problem on three islands

+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+

Objective
=========

  Same problem and representation as the maxfct example (maximize a 5D
  function, 125-bit strings), solved by three populations that exchange
  individuals.

How it works
============

  The program starts one std::thread per island (island1, island2, island3).
  Each island has its own System and its own configuration file
  (island_maxfct-island1.conf to -island3.conf, with seeds 1, 2 and 3). The
  islands send emigrants in a ring, island1 to island2 to island3 to island1,
  through an Island::LocalNetwork shared by the program; each island's
  Island::CommunicationsLocal component is added to its System before any
  thread starts.

  In a build with OpenMP (BEAGLE_OMP_MODE=STATIC), each island thread opens
  its own team of OpenMP threads. When OMP_NUM_THREADS is not set, each
  island's ec.omp.threads defaults to the number of processors divided by
  the number of islands attached to the network (at least 1), so that the
  three islands share the cores; OMP_NUM_THREADS or -OBec.omp.threads=<n>
  gives every island n threads instead.

  Migration is synchronous by default (register entry ec.transport.sync): at
  each generation an island sends, then waits for the message of its
  predecessor, so that two runs with the same seeds give identical files.
  An island that stops sends "Terminate" to its successor. The option -async
  switches to asynchronous migration (an island takes whatever has arrived).

  With the option -mpi (only in a build with the CMake option BEAGLE_MPI),
  the three islands are three MPI processes instead of threads: island1 runs
  on rank 0, island2 on rank 1 and island3 on rank 2, with the same
  configuration files, through an Island::CommunicationsMPI component. A
  seeded MPI run writes the same files as a threaded one, except the
  Island-Communications element of the milestones, which lists the MPI
  addresses. If an island fails, MPI_Abort stops the three processes.

Usage
=====

  island_maxfct [-OB<key>=<value>...] [-prefix=<name>] [-async]
                [-restart-island1=<milestone> ...] [-only-island1=<argument> ...]
  mpiexec -n 3 island_maxfct -mpi [same options]

  The arguments go to the three islands. -prefix=<name> gives them the
  milestone prefix and log file <name>-island1, <name>-island2 and
  <name>-island3 (an -OBms.write.prefix would give the same one to all).
  -only-island1=<argument> (and island2, island3) gives an argument to one
  island only, e.g. -only-island1=-OBec.term.maxgen=2. Do
  not pass -OBec.rand.seed, which would give the three islands the same seed.
  Only island1 writes to the console. The program exits with a non-zero status
  if an island ends on an exception; the other islands then stop.

