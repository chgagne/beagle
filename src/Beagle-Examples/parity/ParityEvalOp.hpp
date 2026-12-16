/*
 *  Even-4 parity (parity):
 *  A GP example using ADFs with Open BEAGLE
 *  Copyright (C) 2001-2007 by Christian Gagne and Marc Parizeau
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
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
 *  \file   ParityEvalOp.hpp
 *  \brief  Definition of the type ParityEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

/*!
 *  \defgroup Parity Even-4 Parity Example
 *  \brief Even-4 parity (parity): A GP example using ADFs with Open BEAGLE.
 *
 *  \par Objective
 *  Find a program that produces the value of the Boolean parity problem given
 *  four independent Boolean inputs.
 *
 *  \par Terminal set
 *  - IN0, IN1, IN2, and IN3, the inputs of the function.
 *
 *  \par Function set
 *  - AND
 *  - OR
 *  - NAND
 *  - NOR
 *
 *  \par Automatically defined functions
 *  None with the default configuration (beagle.conf: one tree per
 *  individual). With parity-adfs.conf, an individual has 1 to 4 trees: the
 *  main tree and up to three ADFs of 2 to 4 arguments.
 *
 *  \par Fitness cases
 *  All the \f$2^4 = 16\f$ combinations of the four input Booleans.
 *
 *  \par Fitness
 *  Rate of correct outputs obtained over all the 16 fitness cases.
 *
 *  \par Stopping criteria
 *  When the evolution reaches the maximum number of generations, or when an
 *  individual gets all the fitness cases right (fitness 1).
 *
 *  \par Reference
 *  John R. Koza, "Genetic Programming II: Automatic Discovery of Reusable
 *  Programs", MIT Press, 1994, pages 157-199.
 *
 */


#ifndef ParityEvalOp_hpp
#define ParityEvalOp_hpp

#include "Beagle/GP.hpp"
#include <string>
#include <vector>

#define ParitySizeM 16  //<! Number of rows in the truth-table
#define ParityFanInM 4   //<! Size of parity problem


/*!
 *  \class ParityEvalOp ParityEvalOp.hpp "ParityEvalOp.hpp"
 *  \brief The individual evaluation class operator for the even-4 parity problem.
 *  \ingroup Parity
 */
class ParityEvalOp : public Beagle::GP::EvaluationOp
{

public:

	//! ParityEvalOp allocator type.
	typedef Beagle::AllocatorT<ParityEvalOp, Beagle::GP::EvaluationOp::Alloc>
		Alloc;
	//!< ParityEvalOp handle type.
	typedef Beagle::PointerT<ParityEvalOp, Beagle::GP::EvaluationOp::Handle>
		Handle;
	//!< ParityEvalOp bag type.
	typedef Beagle::ContainerT<ParityEvalOp, Beagle::GP::EvaluationOp::Bag>
		Bag;

	explicit ParityEvalOp();

	virtual void                    init(Beagle::System& ioSystem);
	virtual Beagle::Fitness::Handle evaluate(Beagle::GP::Individual& inIndividual,
	                                         Beagle::GP::Context&    ioContext);

protected:
	std::vector<std::vector<Beagle::Bool>> mInputs;
	std::vector<Beagle::Bool>              mOutputs;
};

#endif // ParityEvalOp_hpp
