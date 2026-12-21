/*
 *  Symbolic regression (symbreg):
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
 *  \file   Beagle-Examples/symbreg/SymbRegBatchEvalOp.hpp
 *  \brief  Definition of the class SymbRegBatchEvalOp.
 *  \author Christian Gagne
 *
 *  Declares SymbRegBatchEvalOp, the batch evaluation of the symbreg-batch example,
 *  and holds the description of the example (group SymbRegBatch).
 */

/*!
 *  \defgroup SymbRegBatch Symbolic regression, batch evaluation (symbreg-batch)
 *  \brief The symbreg example (see \ref SymbReg) on Beagle::GP::BatchDouble values:
 *    each tree runs once per chunk of 32 samples.
 *
 *  The problem, the primitives (by name), the data set, the fitness formula and
 *  the configuration files are those of symbreg. The program builds the
 *  primitives on Beagle::GP::BatchDouble (see the group BatchGP) and evaluates
 *  with SymbRegBatchEvalOp. It draws the same trees as symbreg for a given seed;
 *  its fitness equals symbreg's up to the last bits of the error sum, so long
 *  runs may drift apart. The ADF and module configurations work because the main
 *  routine calls Beagle::GP::PrimitiveSuperSet::addBatchPrimitives().
 */

#ifndef SymbRegBatchEvalOp_hpp
#define SymbRegBatchEvalOp_hpp

#include "Beagle/GP.hpp"
#include "SymbRegEvalOp.hpp"


/*!
 *  \class SymbRegBatchEvalOp SymbRegBatchEvalOp.hpp "SymbRegBatchEvalOp.hpp"
 *  \brief Evaluation operator of the symbreg-batch example: the fitness of
 *    SymbRegEvalOp, computed by running each tree once per chunk of 32 samples on
 *    Beagle::GP::BatchDouble values.
 *  \ingroup SymbRegBatch
 *
 *  The program symbreg-batch (SymbRegBatchMain.cpp) evolves the same expressions
 *  as symbreg, with the primitives of the set on Beagle::GP::BatchDouble (see
 *  the group BatchGP): each node computes its value on up to 32 samples at once.
 *  This operator derives from SymbRegEvalOp for the data set (the same samples,
 *  drawn the same way, kept in the same component) and the fitness formula.
 *
 *  \par Algorithm
 *  init() calls SymbRegEvalOp::init(), then cuts the samples into a
 *  Beagle::GP::BatchDataT: the column of the inputs \f$x_i\f$, named `X`, and the
 *  column of the targets \f$y_i\f$, unnamed. evaluate() runs the individual once
 *  per chunk with Beagle::GP::EvaluationOp::runChunks() and sums the squared
 *  errors of the valid lanes with Beagle::GP::sumSquaredErrors(); the fitness is
 *  \f$1/(1+\mathrm{RMSE})\f$, as in SymbRegEvalOp. With the 20 samples of the
 *  example, there is one chunk, whose last 12 lanes are padding.
 *
 *  \par Equivalence
 *  Each lane of the result is the value symbreg computes for that sample; the
 *  sum of the squared errors may differ from symbreg's in its last bits, since
 *  the compiler may vectorize or contract the two sums differently (see the
 *  group BatchGP). The two programs are equivalent, not bit-identical.
 *
 *  \par Threading and life cycle
 *  As SymbRegEvalOp. The chunks are built in init(), after the data set is
 *  filled or read from a milestone, and are only read during evolution.
 */
class SymbRegBatchEvalOp : public SymbRegEvalOp
{

public:

	//! SymbRegBatchEvalOp allocator type.
	typedef Beagle::AllocatorT<SymbRegBatchEvalOp, SymbRegEvalOp::Alloc> Alloc;
	//! SymbRegBatchEvalOp handle type.
	typedef Beagle::PointerT<SymbRegBatchEvalOp, SymbRegEvalOp::Handle> Handle;
	//! SymbRegBatchEvalOp bag type.
	typedef Beagle::ContainerT<SymbRegBatchEvalOp, SymbRegEvalOp::Bag> Bag;

	SymbRegBatchEvalOp();

	virtual Beagle::Fitness::Handle evaluate(Beagle::GP::Individual& inIndividual,
	                                         Beagle::GP::Context&    ioContext);
	virtual void                    init(Beagle::System& ioSystem);

protected:

	Beagle::GP::BatchDataT<Beagle::GP::BatchDouble> mData;     //!< Samples cut into chunks: inputs (column `X`) and targets.
	unsigned int                                    mTargets;  //!< Index of the column of the targets in mData.
};

#endif // SymbRegBatchEvalOp_hpp
