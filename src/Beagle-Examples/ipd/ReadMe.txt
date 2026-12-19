+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+

Iterated Prisoner's Dilemma (ipd): Co-evolution GA example with Open BEAGLE

Copyright (C) 2003
by  Christian Gagne <cgagne@gmail.com>
and Marc Parizeau <parizeau@gel.ulaval.ca>

+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+


Getting started
===============

  Example is compiled in binary 'ipd'. Configuration file for first
  thread/population is in file 'ipd-thread1.conf', while configuration file
  for second thread/population is in file 'ipd-thread2.conf'.

  The program evolves the two populations at the same time, each in its own
  std::thread with its own System, and the populations exchange evaluation
  sets through a shared Coev::Exchange. The program reads the two
  configuration files from its own directory and gives each population
  '-OBconf=<its file>' before the arguments of the command line. The other
  arguments of the command line go to both populations, so
  '-OBec.term.maxgen=3' stops both after 3 generations.

  In a build with OpenMP (BEAGLE_OMP_MODE=STATIC), each population thread
  opens its own team of OpenMP threads. The program gives the Coev::Exchange
  the number of populations (2), so that, when OMP_NUM_THREADS is not set,
  each population's ec.omp.threads defaults to half the number of processors
  (at least 1) and the populations share the cores; OMP_NUM_THREADS or
  -OBec.omp.threads=<n> gives each population n threads instead.

  Each configuration file sets its own random seed (1 and 2), its milestone
  prefix and its log file, so that the two populations never write the same
  file, and two runs give the same results. Do not give an
  '-OBec.rand.seed=...', '-OBms.write.prefix=...' or '-OBlg.file.name=...'
  on the command line: it would reach both populations, which would then have
  the same seed (and, for the other two, write the same file). Three options
  are for this program only:

    -prefix=<name>            milestone prefix and log file of the populations:
                              <name>-thread1 and <name>-thread2
    -restart-thread1=<file>   restart the first population from a milestone
    -restart-thread2=<file>   restart the second population from a milestone

  To restart, give both milestones before the other arguments, as the
  milestone also restores the register (including the prefix and the maximum
  number of generations):

    ./ipd -restart-thread1=ipd-thread1.obm.gz \
      -restart-thread2=ipd-thread2.obm.gz -OBec.term.maxgen=100

Objective
=========

  Find solutions to the iterated prisoner's dilemma that get the highest reward for
  its actions.

Representation
==============

  Bit strings made of 3 bits, each an action (0=defect, 1=cooperate). The
  first bit is the action at the first turn, the second bit is the action to
  take when the companion cooperated at the last turn, and the third bit is the
  action to take when the companion defected at the last turn. For example,
  1-1-0 is tit for tat, 0-0-0 always defects and 1-1-1 always cooperates.

Fitness
=======

  Each evaluation is a game of 8 turns (iterations); the fitness is the sum of
  the points of the turns. The points of a turn are the standard prisoner's
  dilemma payoffs:
  - T = 5 points (temptation) if the player defects and the companion cooperates.
  - R = 3 points (reward) if the player and the companion cooperate.
  - P = 1 point (punishment) if the player and the companion defect.
  - S = 0 points (sucker) if the player cooperates and the companion defects.
  As T > R > P > S, defecting pays more in a single turn whatever the companion
  does, and as 2R > T + S, mutual cooperation pays more than taking turns at
  exploiting each other.
