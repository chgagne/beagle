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
 *  \file   Beagle/Island/CommunicationsLocal.hpp
 *  \brief  Definition of the class Island::CommunicationsLocal.
 *  \author Christian Gagne
 *
 *  Declares Beagle::Island::CommunicationsLocal, the in-process transport of
 *  the island model.
 */

#ifndef Beagle_Island_CommunicationsLocal_hpp
#define Beagle_Island_CommunicationsLocal_hpp

#include <string>
#include <vector>

#include "Beagle/Core.hpp"
#include "Beagle/Island/Communications.hpp"
#include "Beagle/Island/LocalNetwork.hpp"


namespace Beagle
{
namespace Island
{

/*!
 *  \class CommunicationsLocal Beagle/Island/CommunicationsLocal.hpp "Beagle/Island/CommunicationsLocal.hpp"
 *  \brief In-process transport: the islands are threads of one program.
 *  \ingroup Island
 *
 *  Each island has one CommunicationsLocal, constructed with the
 *  Beagle::Island::LocalNetwork shared by all the islands and the island's
 *  name, which is its address. The transport maps the operations of
 *  Beagle::Island::Communications onto the island's mailbox in the network:
 *  sendMessage() posts to the receiving island's mailbox
 *  (LocalNetwork::post()), getMessageQueue() drains this island's mailbox
 *  (LocalNetwork::drain()), and waitForMessage() waits on it
 *  (LocalNetwork::waitFor(), with `ec.transport.timeout`). An island is
 *  known (haveAddress()) if it has been attached to the network, so no
 *  address needs to be configured.
 *
 *  \par Register parameters
 *  None of its own; uses `ec.transport.sync` and `ec.transport.timeout`,
 *  see Beagle::Island::Communications. At init(), it reads the island's
 *  migration interval (`ec.transport.recvinterval`, else
 *  `ec.transport.sendinterval`, whichever is registered first in that order)
 *  and number of demes (the size of `ec.pop.size`) and passes them, with the
 *  mode, to LocalNetwork::checkMigration(): synchronous islands with
 *  different intervals or numbers of demes, or islands with different modes,
 *  fail at the init of the second one. Nothing is checked if neither
 *  interval is registered (an island without migration operators).
 *
 *  \par XML
 *  The `Address` children of the component are optional; they are read,
 *  kept (getAddresses()) and written back, but not used to find islands:
 *  \code{.xml}
 *  <Island-Communications>
 *    <Address name="island2"/>
 *    <Address name="island3"/>
 *  </Island-Communications>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  The program creates the LocalNetwork, then one CommunicationsLocal per
 *  island, and adds each to its island's System (System::addComponent())
 *  before any island thread starts: the constructor attaches the island to
 *  the network, and the operators of each island check at init that their
 *  `SendTo` and `ReceiveFrom` islands are attached. Each island thread then
 *  initializes its evolver and runs it; the component is used from that
 *  thread only. The destructor detaches the island, which releases the
 *  islands waiting for it (see LocalNetwork::detach()), so the program keeps
 *  every System alive until every island thread has ended. The component is
 *  not in the Factory, since it needs the network: the program constructs
 *  it.
 *
 *  \par Thread count
 *  The component is a Beagle::ConcurrentSystemsHint: getConcurrentSystems()
 *  returns the number of islands attached to the network
 *  (LocalNetwork::getNumberAttached()). In an OpenMP STATIC build with \c
 *  OMP_NUM_THREADS not set, the default of `ec.omp.threads` of each island is
 *  then max(1, omp_get_max_threads() / islands), so that the islands share
 *  the cores (see Beagle::OpenMP). The count is read when the island's
 *  parameters are registered, so it is the number of islands only if every
 *  CommunicationsLocal is constructed before the island threads start, as
 *  required above.
 *  Each System sharing it must be initialized in the thread that evolves it
 *  (see Beagle::ConcurrentSystemsHint).
 *
 *  \sa LocalNetwork, Communications
 */
class CommunicationsLocal : public Communications, public Beagle::ConcurrentSystemsHint
{

public:

	//! CommunicationsLocal allocator type.
	typedef AbstractAllocT<CommunicationsLocal, Communications::Alloc> Alloc;
	//! CommunicationsLocal handle type.
	typedef PointerT<CommunicationsLocal, Communications::Handle> Handle;
	//! CommunicationsLocal bag type.
	typedef ContainerT<CommunicationsLocal, Communications::Bag> Bag;

	CommunicationsLocal(LocalNetwork::Handle inNetwork,
	                    const std::string&   inIslandName,
	                    const std::string&   inName = "Island-Communications");
	virtual ~CommunicationsLocal();

	virtual void readAddress(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	virtual bool haveAddress(const std::string& inAddress);
	virtual void sendMessage(const std::string& inAddress,
	                         const std::string& inRecipient,
	                         const std::string& inMessage,
	                         Beagle::Context&   ioContext);
	virtual void getMessageQueue(MessageQueue& ioQueue);
	virtual bool waitForMessage(const std::string& inFrom,
	                            const std::string& inRecipient,
	                            std::string&       outBody,
	                            Beagle::Context&   ioContext);

	virtual unsigned int getConcurrentSystems() const;

	virtual void init(Beagle::System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the network the island is attached to.
	 *  \return Handle to the network; never NULL.
	 */
	inline LocalNetwork::Handle getNetwork() const
	{
		return mNetwork;
	}

	/*!
	 *  \brief Returns the names read from the `Address` children.
	 *  \return The names, in the order read; they are not used to find islands.
	 */
	inline const std::vector<std::string>& getAddresses() const
	{
		return mAddresses;
	}

protected:

	LocalNetwork::Handle     mNetwork;    //!< Network of the island.
	std::vector<std::string> mAddresses;  //!< Names read from the `Address` children, in order.
};

} // End of namespace Beagle::Island
} // End of namespace Beagle

#endif // Beagle_Island_CommunicationsLocal_hpp
