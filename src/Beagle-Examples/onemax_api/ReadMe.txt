+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+

OneMax through the API (onemax_api): Open BEAGLE used from code only

+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+


Getting started
===============

  Example is compiled in binary 'onemax_api'. It runs without any argument or
  configuration file and prints the best individual found. Parameters set in
  the code can still be changed on the command line, for example
  '-OBec.term.maxgen=10' or '-OBec.rand.seed=7'; '-OBhelp' lists them.

Objective
=========

  The OneMax problem of the onemax example (find a bit string of 50 ones),
  with the algorithm of onemax-generational.conf built in OneMaxApiMain.cpp:
  parameter values set in the Register, bootstrap and main-loop operator sets
  filled in code, and the best individual read from the hall of fame of the
  vivarium after the run.
