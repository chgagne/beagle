+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+

Co-evolutionary Symbolic Regression (coev_symbreg):
Mixed real-valued GA - GP co-evolution example with Open BEAGLE

Copyright (C) 2003
by Jiachuan Wang <jiacwang@ecs.umass.edu>
and Christian Gagne <cgagne@gmail.com>

+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+


Getting started
===============

  Example is compiled in binary 'coev_symbreg'. Configuration file for
  real-valued GA population (the evolving training set) is in file
  'trainset-thread.conf', while configuration file for GP symbolic
  regression population is in file 'symgp-thread.conf'.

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

  Each configuration file sets its own random seed (1 for the GP population,
  2 for the training sets), its milestone prefix and its log file, so that
  the two populations never write the same file, and two runs give the
  same results. Do not give an '-OBec.rand.seed=...', '-OBms.write.prefix=...'
  or '-OBlg.file.name=...' on the command line: it would reach both
  populations, which would then have the same seed (and, for the other two,
  write the same file). Three options are for this program only:

    -prefix=<name>            milestone prefix and log file of the populations:
                              <name>-symgp and <name>-trainset
    -restart-symgp=<file>     restart the GP population from a milestone
    -restart-trainset=<file>  restart the training sets from a milestone

  To restart, give both milestones before the other arguments, as the
  milestone also restores the register (including the prefix and the maximum
  number of generations):

    ./coev_symbreg -restart-symgp=symgp-thread.obm.gz \
      -restart-trainset=trainset-thread.obm.gz -OBec.term.maxgen=100

  The best individual of the previous generation, against which the other
  population is evaluated, is not in the milestones: after a restart, each
  population offers a random individual of its own deme for its first
  generation, so a restarted run does not continue exactly as an
  uninterrupted one.

Objective
=========

  Two populations competitive co-evolution for symbolic regression.
  First population is made of standard GP mathematical expressions.
  Second population is made of individual representing 20 $(x_i,y_i)$
  samples in the domain $[-1,1]$ of the equation $x^4+x^3+x^2+x$.
  The global objective is to a find symbolic expressions that
  "generalizes" well over the domain sampled.

Terminal set of GP expressions
==============================

  X (the independent variable)
  Ephemeral constants randomly generated in $[-1,1]$

Function set of GP expressions
==============================

  +
  -
  *
  /     (protected division)
  
Representation of training sets
===============================

Vector of 20 real-valued numbers in $[-1,1]$.

Fitness
=======

  Root Mean Square (RMS) error of the GP expressions on the 20 samples
  of the training set. GP expression minimizes the RMS error, while
  training set maximizes it. Individuals of one population are
  evaluated against last generation other population best performing
  individual.
  
Reference
=========

Liviu Panait and Sean Luke, Methods for Evolving Robust Programs,
Proceedings of Genetic and Evolutionary Computation -- GECCO-2003,
LNCS, Vol. 2724, pp. 1740-1751, Springer-Verlag, 12-16 July 2003.

