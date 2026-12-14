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

  Bit strings made of 3 bits. First bit is the action to take at the first turn
  (0=defect, 1=cooperate), the second bit is the action to make knowing that
  the companion has defected at the last turn, and the third bit is the action to
  do knowing that the companion has cooperate the last turn.

Fitness
=======

  For each turn, the individual receives points for its action. Each evaluation is done
  on a total of 8 turns (iterations). The points given for each turn are the following:
  - 0 points if the player cooperate and the companion defects.
  - 1 points if the player defects and the companion defects.
  - 3 points if the player defects and the companion cooperate.
  - 5 points if the player cooperate and the companion cooperate.
