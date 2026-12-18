+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+

Function maximization with real-valued vectors (MaxFctFloat):
CMA-ES, (1+1)-ES and real-valued GA examples with Open BEAGLE

Copyright (C) 2001-2006
by Christian Gagne <cgagne@gmail.com>
and Marc Parizeau <parizeau@gel.ulaval.ca>

+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+=+


Getting started
===============

  Example is compiled in binary 'maxfctfloat'. Usage options is described by
  executing it with command-line argument '-OBusage'. The detailed help can
  also be obtained with argument '-OBhelp'.

Objective
=========

  Find the maximum of the following 5D function (LaTeX syntax):
  $f(x) = \frac{161.8}{u_N^2 + \sum_{k=0}^{N-1}(x_k^2 + u_k^2)}$
  with $x = <x_0, x_1, ..., x_{N-1}>$, $u_{k+1} = x_k + u_k$, $x_k$
  in $[-200,200]$ for all $k$, $N = 5$ and $u_0 = 10$.

Representation
==============

  Vector of five floating-point numbers representing the function's five arguments
  $x_i$, limited in the interval $[-200,200]$.

Algorithms
==========

  The CMA-ES package is added last, so the default algorithm (no configuration
  file, or one without an <Evolver>) is CMA-ES. The configuration files
  maxfctfloat-cmaes*.conf run CMA-ES, maxfctfloat-1+1-es*.conf a (1+1)-ES with
  the one-fifth success rule, and maxfctfloat-generational.conf,
  -steadystate.conf, -sbx.conf and -qr.conf a real-valued GA. The GA
  configurations take their population size (100) from beagle.conf; run
  without it, they get the CMA-ES default population size.

Fitness
=======

  Value of $f(x_0,x_1,x_2,x_3,x_4)$.
