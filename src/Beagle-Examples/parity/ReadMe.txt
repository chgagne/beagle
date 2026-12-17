+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+

Even-4 parity (parity): A GP example using ADFs with Open BEAGLE

Copyright (C) 2001-2007
by Christian Gagne <cgagne@gmail.com>
and Marc Parizeau <parizeau@gel.ulaval.ca>

+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+


Getting started
===============

  Example is compiled in binary 'parity'. Usage options is described by
  executing it with command-line argument '-OBusage'. The detailed help can
  also be obtained with argument '-OBhelp'.

Objective
=========

  Find a program that produces the value of the Boolean even-4 parity given
  four independent Boolean inputs. The number of inputs is ParityFanInM in
  ParityEvalOp.hpp (ParitySizeM in ParityFastEvalOp.hpp for parity-fast,
  built from the same directory).

Terminal set
============

  IN0, IN1, IN2, and IN3, the inputs of the function.

Function set
============

  AND
  OR
  NAND
  NOR

Automatically defined functions
===============================

  None with the default configuration (beagle.conf: one tree per
  individual). With parity-adfs.conf, an individual has 1 to 4 trees: the
  main tree and up to three ADFs of 2 to 4 arguments. The program also adds an
  ADF pair ADFP/ARGP to the primitive super set; no shipped configuration uses
  it (they list ADFB and ARGB).

Fitness cases
=============

  All the $2^4 = 16$ combinations of the four input Booleans.

Fitness
=======

  Rate of correct outputs obtained over all the 16 fitness cases.

Stopping criteria
=================

  When the evolution reaches the maximum number of generations, or when an
  individual gets all the fitness cases right (fitness 1).

Reference
=========

  John R. Koza, "Genetic Programming II: Automatic Discovery of Reusable
  Programs", MIT Press, 1994, pages 157-199.
