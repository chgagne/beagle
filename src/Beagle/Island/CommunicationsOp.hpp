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
 *  \file   Beagle/Island/CommunicationsOp.hpp
 *  \brief  Definition of the class Island::CommunicationsOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *
 *  Declares Beagle::Island::CommunicationsOp, the operator that fills the
 *  transport's local message queue for the asynchronous receive.
 */

#ifndef Beagle_Island_CommunicationsOp_hpp
#define Beagle_Island_CommunicationsOp_hpp

#include <string>

#include "Beagle/Core.hpp"


namespace Beagle
{
namespace Island
{

/*!
 *  \class CommunicationsOp Beagle/Island/CommunicationsOp.hpp "Beagle/Island/CommunicationsOp.hpp"
 *  \brief Operator that moves the messages received by the transport into its local queue.
 *  \ingroup Island
 *  \ingroup Op
 *
 *  Each time it runs (once per deme and generation), it calls
 *  Communications::getMessages() on the island's transport: the messages
 *  left in the local queue are purged, except those of the do-not-purge
 *  recipients, and the messages the transport has received since the last
 *  call are appended. In asynchronous migration (`ec.transport.sync` false),
 *  TransportReceiveOp and TermReceiveOp take their messages from that queue
 *  only, so a CommunicationsOp must run before them in the same set; without
 *  it they find nothing and log a warning. In synchronous migration it is
 *  not needed (TransportReceiveOp waits for its messages and TermReceiveOp
 *  reads only the stopped islands), but harmless: Communications::receiveFrom()
 *  searches the local queue first.
 *
 *  \par XML
 *  The attribute `comms`, optional, names the Communications component
 *  (default "Island-Communications"); it is always written:
 *  \code{.xml}
 *  <Island-CommunicationsOp/>
 *  <Island-CommunicationsOp comms="Island-Communications"/>
 *  \endcode
 *
 *  \sa Communications, TransportReceiveOp, TermReceiveOp
 */
class CommunicationsOp : public Beagle::Operator
{

public:

	//! CommunicationsOp allocator type.
	typedef AllocatorT<CommunicationsOp, Operator::Alloc> Alloc;
	//! CommunicationsOp handle type.
	typedef PointerT<CommunicationsOp, Operator::Handle> Handle;
	//! CommunicationsOp bag type.
	typedef ContainerT<CommunicationsOp, Operator::Bag> Bag;

	explicit CommunicationsOp(const std::string& inCommsName = "Island-Communications",
	                          const std::string& inName = "Island-CommunicationsOp");
	//! Destructor.
	virtual ~CommunicationsOp()
	{ }

	virtual void operate(Deme& ioDeme, Context& ioContext);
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

	//! Name of the Communications component (attribute `comms`).
	std::string mCommsName;
};

} // End of namespace Beagle::Island
} // End of namespace Beagle


#endif // Beagle_Island_CommunicationsOp_hpp
