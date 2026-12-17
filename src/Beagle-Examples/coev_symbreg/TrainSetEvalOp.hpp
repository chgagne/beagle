/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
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
