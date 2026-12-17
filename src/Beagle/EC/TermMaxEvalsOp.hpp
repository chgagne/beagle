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
 *  \file   Beagle/EC/TermMaxEvalsOp.hpp
 *  \brief  Definition of the class TermMaxEvalsOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::TermMaxEvalsOp, the termination criterion on the number of
 *  fitness evaluations.
 */

#ifndef Beagle_EC_TermMaxEvalsOp_hpp
#define Beagle_EC_TermMaxEvalsOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class TermMaxEvalsOp Beagle/EC/TermMaxEvalsOp.hpp "Beagle/EC/TermMaxEvalsOp.hpp"
 *  \brief Stops the run once a number of fitness evaluations has been made.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  \par Algorithm
 *  terminate() compares the total number of evaluations made in the whole
 *  vivarium since the start of the run (Beagle::Context::getTotalProcessedVivarium(),
 *  counted by the evaluation operators, Beagle::EvaluationOp) with
 *  `ec.term.maxevals`, and returns true as soon as the total reaches the limit, on
 *  any deme. The test runs where the operator is placed, so the run usually makes
 *  somewhat more evaluations than the limit: those of the deme, or the
 *  generation, during which it was reached. A limit of 0 disables the criterion.
 *  The run is not marked successful. In a run restarted from a milestone, the
 *  total is rebuilt from the milestone's statistics (by Beagle::Evolver::evolve()
 *  for a milestone written within a generation, by Beagle::EvaluationOp
 *  otherwise).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.term.maxevals` | UInt | 5000 | Number of fitness evaluations after which the run stops; 0 disables the criterion. |
 *
 *  \par XML
 *  \code{.xml}
 *  <TermMaxEvalsOp/>
 *  \endcode
 *
 *  \sa Beagle::EC::TerminationOp, Beagle::EC::TermMaxGenOp
 */
class TermMaxEvalsOp : public Beagle::EC::TerminationOp
{

public:

	//! TermMaxEvalsOp allocator type
	typedef Beagle::AllocatorT<TermMaxEvalsOp, Beagle::EC::TerminationOp::Alloc> Alloc;
	//! TermMaxEvalsOp handle type.
	typedef Beagle::PointerT<TermMaxEvalsOp, Beagle::EC::TerminationOp::Handle> Handle;
	//! TermMaxEvalsOp bag type.
	typedef Beagle::ContainerT<TermMaxEvalsOp, Beagle::EC::TerminationOp::Bag> Bag;

	explicit TermMaxEvalsOp(std::string inName = "TermMaxEvalsOp");
	//! Destructor.
	virtual ~TermMaxEvalsOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual bool terminate(const Beagle::Deme& inDeme, Beagle::Context& ioContext);

protected:

	Beagle::UInt::Handle mMaxEvaluations;   //!< Maximum number of fitness evaluations of the evolution.
};

}

}

#endif // Beagle_EC_TerminationCheckOp_hpp
