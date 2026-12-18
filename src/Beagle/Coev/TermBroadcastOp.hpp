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
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle/Coev/TermBroadcastOp.hpp
 *  \brief  Definition of the class Coev::TermBroadcastOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Coev::TermBroadcastOp, the termination operator that
 *  makes the populations of a co-evolution stop together.
 */

#ifndef Beagle_TermBroadcastOp_hpp
#define Beagle_TermBroadcastOp_hpp

#include "Beagle/Core.hpp"
#include "Beagle/EC/TerminationOp.hpp"


namespace Beagle
{
namespace Coev
{

class Exchange;

/*!
 *  \class TermBroadcastOp Beagle/Coev/TermBroadcastOp.hpp "Beagle/Coev/TermBroadcastOp.hpp"
 *  \brief Termination operator that stops every population of a co-evolution when one stops.
 *  \ingroup COEVF
 *  \ingroup Op
 *
 *  The populations of a co-evolution must stop at the same generation: a
 *  population that stopped alone would leave the others waiting for its
 *  evaluation sets. TermBroadcastOp is a termination rendezvous. Put it in
 *  each population's bootstrap and main-loop sets, after the population's own
 *  termination operators (for example TermMaxGenOp):
 *  \code{.xml}
 *  <TermMaxGenOp/>
 *  <Coev-TermBroadcastOp/>
 *  \endcode
 *
 *  \par Algorithm
 *  init() registers the population's System with the
 *  Beagle::Coev::Exchange of the System (see Coev::Exchange::find), after
 *  checking that the population has one deme. Each call of terminate() passes
 *  to Coev::Exchange::broadcastTermination whether this population has
 *  already reached its own criterion, that is whether an earlier termination
 *  operator of the generation cleared the context's continue flag. The call
 *  waits until every registered population has made its call of the
 *  generation, and returns true in all of them if any passed true; operate()
 *  (Beagle::EC::TerminationOp) then clears the continue flag, and the evolver
 *  stops after the remaining operators of the generation.
 *
 *  \par Threading and life cycle
 *  terminate() blocks the population's thread until the other populations
 *  reach the same point, and throws Beagle::RunTimeException if the exchange
 *  is aborted. Every population must use it, once per generation. A
 *  population without it is not registered: the rendezvous of the others
 *  completes without it, and when it stops on its own criterion the others wait
 *  for its evaluation sets until it calls Coev::Exchange::abort() (the examples
 *  call it when a population ends).
 *
 *  \sa Beagle::Coev::Exchange, Beagle::EC::TerminationOp
 */
class TermBroadcastOp : public EC::TerminationOp
{

public:

	//! TermBroadcastOp allocator type.
	typedef AllocatorT<TermBroadcastOp, EC::TerminationOp::Alloc>
		Alloc;
	//! TermBroadcastOp handle type.
	typedef PointerT<TermBroadcastOp, EC::TerminationOp::Handle>
		Handle;
	//! TermBroadcastOp bag type.
	typedef ContainerT<TermBroadcastOp, EC::TerminationOp::Bag>
		Bag;

	explicit TermBroadcastOp(std::string inName = "Coev-TermBroadcastOp");
	//! Destructor.
	virtual ~TermBroadcastOp()
	{ }

	virtual void init(System& ioSystem);
	virtual bool terminate(const Deme& inDeme, Context& ioContext);

protected:

	//! Coev::Exchange of the System, set by init.
	PointerT<Exchange, Beagle::Component::Handle> mExchange;
};

}
}

#endif // Beagle_TerminationCheckOp_hpp
