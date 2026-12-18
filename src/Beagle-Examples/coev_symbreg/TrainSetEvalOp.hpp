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
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   coev_symbreg/TrainSetEvalOp.hpp
 *  \brief  Definition of the class TrainSetEvalOp.
 *  \author Jiachuan Wang <jiacwang@ecs.umass.edu>
 *  \author Christian Gagne <cgagne@gmail.com>
 *
 *  Declares TrainSetEvalOp, the evaluation operator of the training set population of coev_symbreg.
 */

#ifndef TrainSetEvalOp_hpp
#define TrainSetEvalOp_hpp

#include "Beagle/Coev.hpp"
#include "CoSymEvalOp.hpp"
#include <vector>


/*!
 *  \class TrainSetEvalOp TrainSetEvalOp.hpp "TrainSetEvalOp.hpp"
 *  \brief Evaluation operator of the training set population: offers its deme and its last best training set.
 *  \ingroup CoSym
 *
 *  Registered by the main routine as the evaluation operator of the training
 *  set population. Its makeSets() adds the sets with IDs 2 and 3 to the
 *  exchange (see the CoSym group) and keeps a copy of the best training set,
 *  the one with the highest RMS error, for the next round. The fitness is
 *  computed by CoSymEvalOp::evaluateSets().
 *
 *  \par Threading and life cycle
 *  As for SymGPEvalOp, the copy of the best training set is not written in
 *  milestones: after a restart, the first round uses a random training set of
 *  the deme.
 */
class TrainSetEvalOp : public CoSymEvalOp
{

public:

	//! TrainSetEvalOp allocator type.
	typedef Beagle::AllocatorT<TrainSetEvalOp, CoSymEvalOp::Alloc>
		Alloc;
	//! TrainSetEvalOp handle type.
	typedef Beagle::PointerT<TrainSetEvalOp, CoSymEvalOp::Handle>
		Handle;
	//! TrainSetEvalOp bag type.
	typedef Beagle::ContainerT<TrainSetEvalOp, CoSymEvalOp::Bag>
		Bag;

	explicit TrainSetEvalOp();

	virtual void makeSets(Beagle::Individual::Bag& ioIndivBag,
	                      Beagle::Context::Handle  ioContext);

protected:

	Beagle::Individual::Handle mLastGenBestIndividual;   //!< Copy of the best training set of the previous round (highest RMS error); NULL before the first round.
};

#endif // TrainSetEvalOp_hpp
