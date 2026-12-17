+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+

Linear GP symbolic regression (lingp_symbreg): a linear GP example with
Open BEAGLE

Copyright (C) 2001-2026
by Christian Gagne <cgagne@gmail.com>
and Marc Parizeau <parizeau@gel.ulaval.ca>

+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+


Getting started
===============

  Example is compiled in binary 'lingp_symbreg'. Run it with
  '-OBconf=lingp_symbreg-generational.conf'. Usage options are described by
  executing it with command-line argument '-OBusage'. The detailed help can
  also be obtained with argument '-OBhelp'.

Objective
=========

  The problem of the symbreg example, solved with linear GP: find a program
  that fits a given sample of 20 $(x_i,y_i)$ data points, where the target
  function is the quartic polynomial $x^4 + x^3 + x^2 + x$.

Representation
==============

  An individual is one linear program, a sequence of 5 to 20 instructions at
  initialization (lingp.init.minsize, lingp.init.maxsize). The program runs
  on a machine of three registers: before each run, r0 = x, r1 = x and
  r2 = 1; the result is r0 after the last instruction.

Instruction set
===============

  rd <- rd op rs, for op in +, -, *, / (protected division: 1 when the
  divisor is below 0.001 in absolute value) and d, s in 0, 1, 2: 36
  instructions, named as Mul_R0_R1 (r0 <- r0 * r1).

  The program Add_R0_R2 Mul_R0_R1 Add_R0_R2 Mul_R0_R1 Add_R0_R2 Mul_R0_R1
  computes the target exactly, as x(1 + x(1 + x(1 + x))).

Fitness cases
=============

  The given sample of 20 data points $(x_i,y_i)$, randomly chosen within
  interval [-1,1].

Fitness
=======

  $\frac{1.}{1.+RMSE}$ where RMSE is the Root Mean Square Error on the
  fitness cases; 0 if the RMSE overflows.

Operators
=========

  One-point crossover (LinGP-CrossoverOnePointOp), instruction mutation
  (LinGP-MutationOp: each instruction redrawn with probability
  lingp.mut.instructpb), tournament selection, 500 individuals.

Stopping criteria
=================

  When the evolution reaches the maximum number of generations, or when a
  program fits the sample exactly (fitness 1).
