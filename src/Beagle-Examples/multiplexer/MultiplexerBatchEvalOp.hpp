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
 *  \file   Beagle-Examples/multiplexer/MultiplexerBatchEvalOp.hpp
 *  \brief  Definition of the class MultiplexerBatchEvalOp.
 *  \author Christian Gagne
 *
 *  Declares MultiplexerBatchEvalOp, the batch evaluation of the multiplexer-batch
 *  example, and holds the description of the example (group MultiplexerBatch).
 */

/*!
 *  \defgroup MultiplexerBatch Boolean 11-multiplexer, batch evaluation (multiplexer-batch)
 *  \brief The multiplexer example (see \ref Multiplexer) on Beagle::GP::BitBatch
 *    values: each program runs once on the 2048 cases.
 *
 *  The problem, the primitives (by name), the fitness and `beagle.conf` are
 *  those of multiplexer. The program builds the primitives on
 *  Beagle::GP::BitBatch (see the group BatchGP): the library's batch AND, OR and
 *  NOT, and IfBitBatch, the batch form of the example's IfBoolean, which shows
 *  what a user primitive changes. MultiplexerBatchEvalOp evaluates. The program
 *  draws the same programs as multiplexer for a given seed and gives exactly the
 *  same fitness (a count).
 */

#ifndef MultiplexerBatchEvalOp_hpp
#define MultiplexerBatchEvalOp_hpp

#include "Beagle/GP.hpp"


/*!
 *  \class MultiplexerBatchEvalOp MultiplexerBatchEvalOp.hpp "MultiplexerBatchEvalOp.hpp"
 *  \brief Evaluation operator of the multiplexer-batch example: the fitness of
 *    MultiplexerEvalOp, computed by running each program once on the 2048 cases
 *    packed in a Beagle::GP::BitBatch.
 *  \ingroup MultiplexerBatch
 *
 *  The program multiplexer-batch (MultiplexerBatchMain.cpp) evolves the same
 *  programs as multiplexer, with the primitives on Beagle::GP::BitBatch values
 *  (see the group BatchGP): each node computes its value on the 2048 cases at
 *  once, 64 cases per word operation.
 *
 *  \par Data layout
 *  init() builds the truth table of MultiplexerEvalOp (case \e i is \e i on eleven
 *  bits, most significant first, in the order A0, A1, A2, D0, ..., D7) as eleven
 *  input columns, named after the tokens, and one column of expected outputs, in
 *  a Beagle::GP::BatchDataT: case \e i is lane \e i of the one chunk.
 *
 *  \par Fitness
 *  evaluate() runs the program once (Beagle::GP::EvaluationOp::runChunks()) and
 *  counts the lanes where it gives the expected output
 *  (Beagle::GP::countEqual()); the fitness is that count divided by 2048, exactly
 *  the fitness of MultiplexerEvalOp.
 *
 *  \par Threading and life cycle
 *  As MultiplexerEvalOp: init() runs once, and the columns are only read
 *  afterwards.
 */
class MultiplexerBatchEvalOp : public Beagle::GP::EvaluationOp
{

public:

	//! MultiplexerBatchEvalOp allocator type.
	typedef Beagle::AllocatorT<MultiplexerBatchEvalOp, Beagle::GP::EvaluationOp::Alloc>
		Alloc;
	//! MultiplexerBatchEvalOp handle type.
	typedef Beagle::PointerT<MultiplexerBatchEvalOp, Beagle::GP::EvaluationOp::Handle>
		Handle;
	//! MultiplexerBatchEvalOp bag type.
	typedef Beagle::ContainerT<MultiplexerBatchEvalOp, Beagle::GP::EvaluationOp::Bag>
		Bag;

	MultiplexerBatchEvalOp();
	//! Destructs the operator.
	virtual ~MultiplexerBatchEvalOp()
	{ }

	virtual void                    init(Beagle::System& ioSystem);
	virtual Beagle::Fitness::Handle evaluate(Beagle::GP::Individual& inIndividual,
	                                         Beagle::GP::Context&    ioContext);

protected:

	Beagle::GP::BatchDataT<Beagle::GP::BitBatch> mData;     //!< Truth table: the eleven inputs and the outputs, in one chunk.
	unsigned int                                 mOutputs;  //!< Index of the column of the expected outputs in mData.
};

#endif // MultiplexerBatchEvalOp_hpp
