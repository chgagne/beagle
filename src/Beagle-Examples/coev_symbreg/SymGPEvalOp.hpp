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
 *  \file   coev_symbreg/SymGPEvalOp.hpp
 *  \brief  Definition of the class SymGPEvalOp.
 *  \author Jiachuan Wang <jiacwang@ecs.umass.edu>
 *  \author Christian Gagne <cgagne@gmail.com>
 *
 *  Declares SymGPEvalOp, the evaluation operator of the GP population of coev_symbreg.
 */


#ifndef SymGPEvalOp_hpp
#define SymGPEvalOp_hpp

#include "Beagle/Coev.hpp"
#include "CoSymEvalOp.hpp"
#include <vector>


/*!
 *  \class SymGPEvalOp SymGPEvalOp.hpp "SymGPEvalOp.hpp"
 *  \brief Evaluation operator of the expression population: offers its deme and its last best expression.
 *  \ingroup CoSym
 *
 *  Registered by the main routine as the evaluation operator of the GP
 *  population. Its makeSets() adds the sets with IDs 0 and 1 to the exchange
 *  (see the CoSym group) and keeps a copy of the best expression for the next
 *  round. The fitness is computed by CoSymEvalOp::evaluateSets().
 *
 *  \par Threading and life cycle
 *  The copy of the best expression is not written in milestones: after a
 *  restart, as at generation 0, the first round uses a random expression of
 *  the deme, so a restarted run does not continue exactly as an uninterrupted
 *  one.
 */
class SymGPEvalOp : public CoSymEvalOp
{

public:

	//! SymGPEvalOp allocator type.
	typedef Beagle::AllocatorT<SymGPEvalOp, CoSymEvalOp::Alloc>
		Alloc;
	//! SymGPEvalOp handle type.
	typedef Beagle::PointerT<SymGPEvalOp, CoSymEvalOp::Handle>
		Handle;
	//! SymGPEvalOp bag type.
	typedef Beagle::ContainerT<SymGPEvalOp, CoSymEvalOp::Bag>
		Bag;

	explicit SymGPEvalOp();

	virtual void makeSets(Beagle::Individual::Bag& ioIndivBag,
	                      Beagle::Context::Handle  ioContext);

protected:
	Beagle::GP::Individual::Handle mLastGenBestIndividual;   //!< Copy of the best expression of the previous round (lowest RMS error); NULL before the first round.
};

#endif // SymGPEvalOp_hpp
