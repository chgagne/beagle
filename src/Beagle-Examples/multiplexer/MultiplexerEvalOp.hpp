/*
 *  Boolean 11-multiplexer (multiplexer)
 *  Copyright (C) 2006-2026 by Christian Gagne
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
 *  \file   Beagle-Examples/multiplexer/MultiplexerEvalOp.hpp
 *  \brief  Definition of the class MultiplexerEvalOp.
 *  \author Christian Gagne
 *
 *  Declares MultiplexerEvalOp, the fitness function of the multiplexer example,
 *  and holds the description of the example (group Multiplexer).
 */

/*!
 *  \defgroup Multiplexer Boolean 11-multiplexer (multiplexer)
 *  \brief Tree-based GP on a Boolean problem: evolve the 11-multiplexer from AND,
 *    OR, NOT and IF.
 *
 *  The example shows the parts of a GP program: a primitive set, built in the
 *  main routine from the library's primitives (Beagle::GP::And, Beagle::GP::Or,
 *  Beagle::GP::Not), one primitive of the example (IfBoolean) and one
 *  Beagle::GP::TokenT terminal per input; the GP package that uses it; and an
 *  evaluation operator that sets the terminals' values and runs the program on
 *  every fitness case.
 *
 *  \par Objective
 *  Find a program that computes the Boolean 11-multiplexer: three address inputs
 *  A0, A1, A2 select one of the eight data inputs D0 to D7, whose value is the
 *  output. The address is \f$a = A_0 + 2A_1 + 4A_2\f$ and the output is
 *  \f$D_a\f$.
 *
 *  \par Terminal set
 *  - D0, D1, D2, D3, D4, D5, D6, D7: the data inputs (Bool).
 *  - A0, A1, A2: the address inputs (Bool).
 *
 *  \par Function set
 *  - AND, OR (2 arguments), NOT (1 argument): Beagle::GP::And, Beagle::GP::Or,
 *    Beagle::GP::Not;
 *  - IF (3 arguments): IfBoolean, the Boolean if-then-else.
 *
 *  \par Fitness cases
 *  All the \f$2^{11} = 2048\f$ combinations of the eleven inputs.
 *
 *  \par Fitness
 *  The fraction of the 2048 cases for which the program's output is right, in a
 *  Beagle::EC::FitnessSimple (maximized, 1 for a correct program).
 *
 *  \par Stopping criteria
 *  With the example's `beagle.conf`: after 50 generations (`ec.term.maxgen`) or
 *  when an individual gets every case right (`TermMaxFitnessOp` with
 *  `ec.term.maxfitness` 1).
 *
 *  \par How the program is built
 *  MultiplexerMain.cpp builds a Beagle::GP::PrimitiveSet of the 15 primitives
 *  above, gives it to Beagle::GP::PackageBase (which wraps it in the system's
 *  Beagle::GP::PrimitiveSuperSet and brings the GP operators and the EC package),
 *  and registers MultiplexerEvalOp under the name `MultiplexerEvalOp`. The
 *  terminals are named tokens: their values are not part of the tree but set by
 *  the evaluation operator before each run (Beagle::GP::EvaluationOp::setValue()).
 *  The example uses the plain GP operators, which do not check types: IfBoolean
 *  declares no argument or return types.
 *
 *  \par Batch evaluation: multiplexer-batch
 *  The program multiplexer-batch (\ref MultiplexerBatch) is the same example on
 *  Beagle::GP::BitBatch values: each program runs once on the 2048 cases, 64 per
 *  word operation, with the same `beagle.conf` and exactly the same fitness.
 *
 *  \par Configuration files
 *  The directory has one file, `beagle.conf`, read automatically when the program
 *  starts from that directory: a population of 4000, tournaments of 7,
 *  ramped half-and-half initialization (`GP-InitHalfOp`), then each generation
 *  tournament selection, crossover (`gp.cx.indpb` 0.8) and the shrink, swap and
 *  insert mutations (0.05 each), applied in turn to the whole deme.
 *
 *  \par Reference
 *  John R. Koza, "Genetic Programming: On the Programming of Computers by Means
 *  of Natural Selection", MIT Press, 1992, pages 170-187.
 */


#ifndef MultiplexerEvalOp_hpp
#define MultiplexerEvalOp_hpp

#include "Beagle/GP.hpp"
#include <string>
#include <vector>


/*!
 *  \class MultiplexerEvalOp MultiplexerEvalOp.hpp "MultiplexerEvalOp.hpp"
 *  \brief Evaluation operator of the 11-multiplexer: runs the program on the 2048
 *    fitness cases and counts the right outputs.
 *  \ingroup Multiplexer
 *
 *  A GP evaluation operator derives from Beagle::GP::EvaluationOp, which hands
 *  evaluate() a Beagle::GP::Individual and a Beagle::GP::Context and provides
 *  setValue() to set the value of a named terminal. For each fitness case, the
 *  operator sets the eleven input tokens, runs the individual
 *  (Beagle::GP::Individual::run(), which executes tree 0) and compares the Bool
 *  result with the expected output.
 *
 *  \par Data layout
 *  init() builds the truth table once: case \e i (0 to 2047) is the binary
 *  representation of \e i on eleven bits, most significant first, in the input
 *  order A0, A1, A2, D0, ..., D7. `mInputs[i][j]` is input \e j of case \e i,
 *  and `mOutputs[i]` is \f$D_a\f$ with \f$a = A_0 + 2A_1 + 4A_2\f$, that is
 *  `mInputs[i][3 + a]`. For example:
 *  \verbatim
      i     A0 A1 A2  D0 D1 D2 D3 D4 D5 D6 D7   a   output
      0      0  0  0   0  0  0  0  0  0  0  0   0   D0 = 0
   1088      1  0  0   0  1  0  0  0  0  0  0   1   D1 = 1
   2047      1  1  1   1  1  1  1  1  1  1  1   7   D7 = 1
    \endverbatim
 *  A0 is the most significant bit of \e i but the least significant bit of the
 *  address; the table still holds every combination once.
 *
 *  \par Threading and life cycle
 *  init() runs once, when the evolver initializes its operators. The tables are
 *  only read afterwards, and the token values set by setValue() are kept per
 *  thread (Beagle::GP::TokenT), so evaluate() may run in several OpenMP threads
 *  at once.
 */
class MultiplexerEvalOp : public Beagle::GP::EvaluationOp
{

public:

	//! MultiplexerEvalOp allocator type.
	typedef Beagle::AllocatorT<MultiplexerEvalOp, Beagle::GP::EvaluationOp::Alloc>
		Alloc;
	//! MultiplexerEvalOp handle type.
	typedef Beagle::PointerT<MultiplexerEvalOp, Beagle::GP::EvaluationOp::Handle>
		Handle;
	//! MultiplexerEvalOp bag type.
	typedef Beagle::ContainerT<MultiplexerEvalOp, Beagle::GP::EvaluationOp::Bag>
		Bag;

	explicit MultiplexerEvalOp();

	virtual void                    init(Beagle::System& ioSystem);
	virtual Beagle::Fitness::Handle evaluate(Beagle::GP::Individual& inIndividual,
	                                         Beagle::GP::Context&    ioContext);

protected:

	std::vector<std::vector<Beagle::Bool>> mInputs;   //!< Inputs of the 2048 fitness cases, 11 per case (see the class description).
	std::vector<Beagle::Bool>              mOutputs;  //!< Expected output of each fitness case.
};

#endif // MultiplexerEvalOp_hpp
