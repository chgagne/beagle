/*
 *  Function maximization (maxfct):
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
 *  \file   maxfct/MaxFctEvalOp.hpp
 *  \brief  Definition of the class MaxFctEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares MaxFctEvalOp, the evaluation operator of the function maximization
 *  example, and defines the MaxFct group that documents the example as a whole.
 */

/*!
 *  \defgroup MaxFct Function Maximization Example
 *  \brief Function maximization (maxfct): a genetic algorithm on bit strings.
 *
 *  The smallest complete GA program of the distribution after onemax: a real
 *  function of five variables is maximized by a GA whose individuals are bit
 *  strings, decoded into real numbers by the evaluation operator. It shows the
 *  three things a GA application provides: a package for the representation,
 *  an evaluation operator, and a configuration file for the algorithm.
 *
 *  \par Objective
 *  Maximize
 *  \f[ f(x) = \frac{161.8}{u_N^2 + \sum_{k=0}^{N-1}(x_k^2 + u_k^2)} \f]
 *  with \f$x = (x_0, x_1, \ldots, x_{N-1})\f$, \f$u_0 = 10\f$,
 *  \f$u_{k+1} = u_k + x_k\f$, \f$x_k \in [-200, 200]\f$ and \f$N = 5\f$.
 *  The denominator is a convex quadratic whose minimum is \f$14400/89\f$, at
 *  \f$x \approx (-6.180, -2.360, -0.899, -0.337, -0.112)\f$, so \f$f\f$ has a
 *  single maximum, \f$161.8 \cdot 89 / 14400 \approx 1.0000139\f$. The
 *  configurations do not stop on it: the run lasts `ec.term.maxgen` generations.
 *
 *  \par Representation
 *  Each individual holds one Beagle::BitStr::BitString of 125 bits: five
 *  consecutive slices of 25 bits, one per variable, the first slice for
 *  \f$x_0\f$. Each slice is read as a Gray code, converted to the binary integer
 *  \f$g \in [0, 2^{25}-1]\f$ (most significant bit first) and mapped linearly onto
 *  the interval: \f$x_k = -200 + 400\, g / (2^{25}-1)\f$.
 *  \verbatim
 *    bit   0 ........ 24 | 25 ....... 49 | ... | 100 ...... 124
 *          x_0 (Gray)    | x_1 (Gray)    | ... | x_4 (Gray)
 *  \endverbatim
 *  With Gray coding, neighbouring integers differ by one bit, so a single bit
 *  flip can move a variable to the next representable value.
 *
 *  \par Fitness
 *  \f$f(x_0, \ldots, x_4)\f$, as a Beagle::EC::FitnessSimple, to maximize.
 *
 *  \par How the program is built
 *  The main routine (MaxFctMain.cpp) creates a Beagle::System, adds
 *  Beagle::BitStr::Package with a string length of 125 (which brings the bit
 *  string genotype, its initialization, crossover and mutation operators, and,
 *  through Beagle::EC::Package, the generic EC operators and default
 *  algorithm), registers MaxFctEvalOp as the evaluation operator, and lets a
 *  Beagle::Evolver read the configuration and run the evolution.
 *
 *  \par Configuration
 *  The two configuration files differ only by the replacement strategy of the
 *  main loop: `maxfct-generational.conf` uses Beagle::EC::GenerationalOp and
 *  `maxfct-steadystate.conf` Beagle::EC::SteadyStateOp. Both use the same
 *  breeder tree, whose three branches are chosen in proportion to their
 *  probabilities: one-point crossover of two tournament-selected parents
 *  (`bitstr.cx1p.prob` = 0.3), bit-flip mutation of one selected individual
 *  (`bitstr.mutflip.indpb` = 0.1, each bit flipped with probability
 *  `bitstr.mutflip.bitpb` = 0.1), and plain reproduction by tournament
 *  (`ec.repro.prob` = 0.6). The crossover and mutation branches sit under a
 *  MaxFctEvalOp, so that each offspring is evaluated as soon as it is bred. The
 *  population size and the number of generations keep their defaults
 *  (`ec.pop.size` 100, `ec.term.maxgen` 50). Without a configuration file, the
 *  default algorithm of Beagle::EC::Package is used.
 */

#ifndef MaxFctEvalOp_hpp
#define MaxFctEvalOp_hpp

#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"

#include <vector>


/*!
 *  \class MaxFctEvalOp MaxFctEvalOp.hpp "MaxFctEvalOp.hpp"
 *  \brief Evaluation operator of the function maximization example: decodes the bit string and computes f.
 *  \ingroup MaxFct
 *
 *  Derives directly from Beagle::EvaluationOp and overrides evaluate() only,
 *  the minimum for an evaluation operator: the base class decides which
 *  individuals to evaluate (those whose fitness is invalid), handles threads,
 *  statistics counters and the halls-of-fame, and can serve as a breeder in a
 *  breeder tree. The decoding keys are built once, in the constructor: five
 *  keys of 25 bits on [-200, 200]. The decoding, the formula and the meaning of
 *  the fitness are given in the MaxFct group description.
 *
 *  The operator registers no parameter of its own and keeps no state that
 *  evaluate() changes, so parallel evaluations need no per-thread copy.
 */
class MaxFctEvalOp : public Beagle::EvaluationOp
{

public:

	//! MaxFctEvalOp allocator type.
	typedef Beagle::AllocatorT<MaxFctEvalOp, Beagle::EvaluationOp::Alloc>
		Alloc;
	//! MaxFctEvalOp handle type.
	typedef Beagle::PointerT<MaxFctEvalOp, Beagle::EvaluationOp::Handle>
		Handle;
	//! MaxFctEvalOp bag type.
	typedef Beagle::ContainerT<MaxFctEvalOp, Beagle::EvaluationOp::Bag>
		Bag;

	MaxFctEvalOp();

	virtual Beagle::Fitness::Handle evaluate(Beagle::Individual& inIndividual,
	                                         Beagle::Context&    ioContext);

protected:

	Beagle::BitStr::BitString::DecodingKeyVector mDecodingKeys;   //!< Five keys of 25 bits on [-200, 200], one per variable.
};

#endif // MaxFctEvalOp_hpp
