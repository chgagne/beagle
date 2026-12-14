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

  Migration is synchronous by default (register entry ec.transport.sync): at
  each generation an island sends, then waits for the message of its
  predecessor, so that two runs with the same seeds give identical files.
  An island that stops sends "Terminate" to its successor. The option -async
  switches to asynchronous migration (an island takes whatever has arrived).

Usage
=====

  island_maxfct [-OB<key>=<value>...] [-prefix=<name>] [-async]
                [-restart-island1=<milestone> ...]

  The arguments go to the three islands. -prefix=<name> gives them the
  milestone prefix and log file <name>-island1, <name>-island2 and
  <name>-island3 (an -OBms.write.prefix would give the same one to all). Do
  not pass -OBec.rand.seed, which would give the three islands the same seed.
  Only island1 writes to the console. The program exits with a non-zero status
  if an island ends on an exception; the other islands then stop.

