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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/EC/TerminationOp.hpp
 *  \brief  Definition of the class TerminationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::TerminationOp, the abstract base class of the termination
 *  criteria.
 */

#ifndef Beagle_EC_TerminationOp_hpp
#define Beagle_EC_TerminationOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class TerminationOp Beagle/EC/TerminationOp.hpp "Beagle/EC/TerminationOp.hpp"
 *  \brief Abstract base class of the termination criteria.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  A termination operator is placed in the bootstrap and main-loop sets, usually
 *  after the statistics operator. A subclass implements terminate(), the test of
 *  its criterion; operate() calls it and, when it returns true, clears the
 *  context's continue flag (Beagle::Context::setContinueFlag()). Several
 *  termination operators can be put in the same set: the first one that is met
 *  stops the run. The default concept `TerminationOp` of the EC package is
 *  Beagle::EC::TermMaxGenOp.
 *
 *  \par Threading and life cycle
 *  The evolver (Beagle::Evolver::evolve()) checks the continue flag after each deme
 *  has gone through the whole operator set: the operators that follow the
 *  termination operator in the set still run on that deme, and the run then stops
 *  without processing the next demes. A criterion that may be met in any deme
 *  therefore stops the run in the middle of a generation; Beagle::EC::TermMaxGenOp
 *  waits for the last deme. A subclass that reached a target (rather than a limit)
 *  also calls Beagle::Context::setTerminationSuccessful(), so that the run ends
 *  with "End of (successful) evolution". operate() runs in the evolver's thread.
 *
 *  \sa Beagle::EC::TermMaxGenOp, Beagle::EC::TermMaxEvalsOp,
 *      Beagle::EC::TermMaxFitnessOp, Beagle::EC::TermMinFitnessOp
 */
class TerminationOp : public Beagle::Operator
{

public:

	//! TerminationOp allocator type
	typedef Beagle::AbstractAllocT<TerminationOp, Beagle::Operator::Alloc> Alloc;
	//! TerminationOp handle type.
	typedef Beagle::PointerT<TerminationOp, Beagle::Operator::Handle> Handle;
	//! TerminationOp bag type.
	typedef Beagle::ContainerT<TerminationOp, Beagle::Operator::Bag> Bag;

	explicit TerminationOp(std::string inName = "TerminationOp");
	//! Destructor.
	virtual ~TerminationOp()
	{ }

	/*!
	 *  \brief Tests the termination criterion.
	 *  \param inDeme Deme being processed.
	 *  \param ioContext Evolution context; a subclass may set its termination
	 *    success flag.
	 *  \return True if the run must stop, false if not.
	 */
	virtual bool terminate(const Beagle::Deme& inDeme, Beagle::Context& ioContext) = 0;

	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);
};

}

}

#endif // Beagle_EC_TerminationOp_hpp
