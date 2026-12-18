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
 *  \file   Beagle/Island/TermReceiveOp.hpp
 *  \brief  Definition of the class Island::TermReceiveOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *
 *  Declares Beagle::Island::TermReceiveOp, the termination operator that
 *  stops an island when another island has stopped.
 */

#ifndef Beagle_Island_TermReceiveOp_hpp
#define Beagle_Island_TermReceiveOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC/TerminationOp.hpp"


namespace Beagle
{
namespace Island
{

/*!
 *  \class TermReceiveOp Beagle/Island/TermReceiveOp.hpp "Beagle/Island/TermReceiveOp.hpp"
 *  \brief Termination operator: stops the evolution when another island has stopped.
 *  \ingroup Island
 *  \ingroup Op
 *
 *  A Beagle::EC::TerminationOp whose criterion is "an island is known to
 *  have stopped": terminate() returns true as soon as the Communications
 *  component has a stopped island (Communications::setStopped()). Place it
 *  among the termination operators of the main loop, after
 *  TransportReceiveOp and before TermSendOp, so that the stop is passed on
 *  in the same generation. The termination is not marked successful.
 *
 *  \par Algorithm
 *  - In synchronous migration (`ec.transport.sync`), the stopped islands are
 *    recorded by TransportReceiveOp, when the "Terminate" of a neighbour
 *    takes the place of its migration message (or the transport reports
 *    that the neighbour can send no more). The operator decides from those
 *    records only, so that the generation where an island stops does not
 *    depend on when messages arrive. Messages addressed to the operator
 *    itself, if the local queue is valid, are taken and dropped; a
 *    "Terminate" among them is dropped with a warning, since it means that
 *    the sender's TermSendOp names this operator as recipient, so the
 *    sender's migration message that it replaces never comes and this
 *    island will time out.
 *  - In asynchronous migration, the operator also takes its own messages
 *    from the local queue (filled by CommunicationsOp) and records the
 *    sender of each "Terminate" as stopped; other bodies are dropped.
 *
 *  \par Register parameters
 *  Uses `ec.transport.sync`, registered with
 *  Communications::registerSyncParam() (see Beagle::Island::Communications).
 *
 *  \par XML
 *  The attribute `comms`, optional, names the Communications component
 *  (default "Island-Communications"); it is always written:
 *  \code{.xml}
 *  <Island-TermReceiveOp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  init() puts the operator's name on the do-not-purge list of the
 *  Communications component, so that its messages stay in the local queue
 *  until it takes them.
 *
 *  \sa TermSendOp, TransportReceiveOp, Communications
 */
class TermReceiveOp : public EC::TerminationOp
{

public:

	//! TermReceiveOp allocator type.
	typedef AllocatorT<TermReceiveOp, EC::TerminationOp::Alloc>
		Alloc;
	//! TermReceiveOp handle type.
	typedef PointerT<TermReceiveOp, EC::TerminationOp::Handle>
		Handle;
	//! TermReceiveOp bag type.
	typedef ContainerT<TermReceiveOp, EC::TerminationOp::Bag>
		Bag;

	explicit TermReceiveOp(const std::string& inCommsName = "Island-Communications",
	                       const std::string& inName = "Island-TermReceiveOp");
	//! Destructor.
	virtual ~TermReceiveOp()
	{ }

	virtual void init(System& ioSystem);
	virtual void registerParams(System& ioSystem);
	virtual bool terminate(const Deme& inDeme, Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the name of the Communications component.
	 *  \return The name given to the constructor or read from `comms`.
	 */
	inline const std::string& getCommsName() const
	{
		return mCommsName;
	}

protected:

	std::string  mCommsName; //!< Name of the Communications component (attribute `comms`).
	Bool::Handle mSync;      //!< Synchronous migration flag (`ec.transport.sync`).
};

} // End of namespace Beagle::Island
} // End of namespace Beagle


#endif // Beagle_Island_TermReceiveOp_hpp
