/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Lesser General Public License as
 *  published by the Free Software Foundation, version 3 of the License.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU Lesser General Public License and GNU General Public License for
 *  more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License and GNU General Public License along with this library.
 *  If not, see <http://www.gnu.org/licenses/>.
 *
 *  Contact:
 *  Christian Gagne
 *  Laboratoire de vision et systemes numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec (Quebec), Canada  G1V 0A6
 *  https://christiangagne.net
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle/FltVec.hpp
 *  \brief  File to include to import the real-valued vector library.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Includes Beagle/Core.hpp, Beagle/EC.hpp and every header of the FltVec
 *  library (target `Beagle::FltVec`), that is every class of the namespace
 *  Beagle::FltVec.
 */

/*!
 *  \namespace Beagle::FltVec
 *  \brief     Classes of the real-valued vector library: the float vector genotype and its operators.
 *  \ingroup   FltVecF
 */

/*!
 *  \defgroup FltVecF Real-valued vector library
 *  \brief Real-valued genetic algorithms: individuals made of vectors of `double`.
 *
 *  The FltVec library (namespace Beagle::FltVec, header Beagle/FltVec.hpp, CMake
 *  target `Beagle::FltVec`) supplies Beagle::FltVec::FloatVector, a genotype
 *  that is a `std::vector<double>`, and the operators of a real-valued genetic
 *  algorithm. Selection, replacement strategies, statistics and termination come
 *  from the EC library, on which it depends. The ES, SAES and CMA libraries build
 *  evolution strategies on the same genotype or on their own.
 *
 *  \par Operators
 *  | Class | Factory name | Role |
 *  |---|---|---|
 *  | Beagle::FltVec::InitUniformOp | `FltVec-InitUniformOp` | Uniform values in [`fltvec.initunif.minvalue`, `fltvec.initunif.maxvalue`). |
 *  | Beagle::FltVec::InitUniformQROp | `FltVec-InitUniformQROp` | The same box, filled with a quasi-random (low-discrepancy) sequence. |
 *  | Beagle::FltVec::InitGaussianOp | `FltVec-InitGaussianOp` | Gaussian values of mean `fltvec.initgauss.mean` and deviation `fltvec.initgauss.stdev`. |
 *  | Beagle::FltVec::InitGaussianQROp | `FltVec-InitGaussianQROp` | The same distribution, from a quasi-random sequence. |
 *  | Beagle::FltVec::CrossoverBlendOp | `FltVec-CrossoverBlendOp` | BLX-\f$\alpha\f$ blend crossover. |
 *  | Beagle::FltVec::CrossoverSBXOp | `FltVec-CrossoverSBXOp` | Simulated binary crossover (SBX). |
 *  | Beagle::FltVec::CrossoverOnePointOp | `FltVec-CrossoverOnePointOp` | Exchanges the prefixes before one cut point. |
 *  | Beagle::FltVec::CrossoverTwoPointsOp | `FltVec-CrossoverTwoPointsOp` | Exchanges the section between two cut points. |
 *  | Beagle::FltVec::CrossoverUniformOp | `FltVec-CrossoverUniformOp` | Exchanges each position independently. |
 *  | Beagle::FltVec::MutationGaussianOp | `FltVec-MutationGaussianOp` | Adds Gaussian noise to some values. |
 *  | Beagle::FltVec::MutationGaussianQROp | `FltVec-MutationGaussianQROp` | The same, with quasi-random Gaussian noise. |
 *
 *  \par Per-position parameters
 *  Bounds, increments, means and deviations are `DoubleArray` register values,
 *  read position by position: element \e j applies to position \e j of the
 *  vector, and the last element applies to every position past the end of the
 *  array. A single value thus applies to the whole vector, and
 *  `-1.0,-1.0,0.0` on a vector of 5 values gives -1, -1, 0, 0, 0. The arrays must
 *  not be empty.
 *
 *  \par Bounds and the increment grid
 *  The variation operators keep each value \e v in
 *  [`fltvec.float.minvalue`, `fltvec.float.maxvalue`], and on a grid when
 *  `fltvec.float.inc` is not 0; the initialization operators do the same with
 *  their own bounds. Blend crossover, Gaussian mutation and Gaussian
 *  initialization apply these steps to each value they produce:
 *  -# clamp: \e v is set to the maximum if above it, to the minimum if below;
 *  -# if the increment \e d satisfies \f$|d| > 10^{-12}\f$, round to the
 *     nearest multiple of \e d, \f$v \leftarrow d \cdot \mathrm{round}(v/d)\f$
 *     (the grid is the multiples of \e d, anchored at 0, not at the minimum);
 *  -# if rounding moved \e v above the maximum, subtract \e d; if below the
 *     minimum, add \e d.
 *
 *  \par
 *  For example, with the bounds [-1, 1] and \e d = 0.4, a value of 1.3 is
 *  clamped to 1, rounded to 1.2 (round(2.5) = 3), and stepped back to 0.8, to
 *  within rounding error: the values used are -0.8, -0.4, 0, 0.4 and 0.8, and
 *  the bounds themselves are
 *  never reached because they are not on the grid. If the interval holds no
 *  multiple of \e d, the last step can leave the value outside it. The uniform
 *  initializations draw inside their bounds and skip the clamp; simulated binary
 *  crossover clamps but does not round; the one-point, two-point and uniform
 *  crossovers only exchange values and check nothing.
 *
 *  \par Quasi-random operators
 *  The operators whose names end in QR draw their numbers from a
 *  Beagle::QuasiRandom component of the System, a scrambled Halton sequence,
 *  instead of the pseudo-random Beagle::Randomizer. The points of such a
 *  sequence cover the space more evenly than independent draws. Each call takes
 *  the next point of the sequence, a vector whose dimension is fixed when the
 *  component is first set up, from `fltvec.init.vectorsize`. Beagle::FltVec::Package
 *  adds the component, and its state is saved in milestones with the System.
 *  All the QR operators of a System share this one sequence.
 *
 *  \par Using the library
 *  A program adds a Beagle::FltVec::Package to its System with the vector size,
 *  for example `new FltVec::Package(5)`; the package adds the EC package,
 *  registers the classes in the factory, makes the float vector the `Genotype`
 *  concept and sets the default of `fltvec.init.vectorsize`. The maxfctfloat
 *  example uses this library, in the configurations
 *  `maxfctfloat-generational.conf` (blend crossover and Gaussian mutation),
 *  `maxfctfloat-sbx.conf` and `maxfctfloat-qr.conf`; coev_symbreg uses its
 *  package and genotype.
 *
 *  \par Legacy names
 *  Up to Open BEAGLE 4.0.0-alpha2 these classes were in the GA library, with
 *  names such as `GA-FloatVector` and `GA-MutationGaussianFltVecOp`, and their
 *  keys started with `ga.`. The package declares the old names and keys as
 *  legacy aliases, so that configuration files of those versions still load,
 *  with a deprecation warning.
 */

#ifndef Beagle_FltVec_hpp
#define Beagle_FltVec_hpp

// Basic frameworks
#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"

// Float vector framework
#include "Beagle/FltVec/CrossoverBlendOp.hpp"
#include "Beagle/FltVec/CrossoverOnePointOp.hpp"
#include "Beagle/FltVec/CrossoverSBXOp.hpp"
#include "Beagle/FltVec/CrossoverTwoPointsOp.hpp"
#include "Beagle/FltVec/CrossoverUniformOp.hpp"
#include "Beagle/FltVec/FloatVector.hpp"
#include "Beagle/FltVec/InitGaussianOp.hpp"
#include "Beagle/FltVec/InitGaussianQROp.hpp"
#include "Beagle/FltVec/InitUniformOp.hpp"
#include "Beagle/FltVec/InitUniformQROp.hpp"
#include "Beagle/FltVec/MutationGaussianOp.hpp"
#include "Beagle/FltVec/MutationGaussianQROp.hpp"
#include "Beagle/FltVec/Package.hpp"

#endif // Beagle_FltVec_hpp
