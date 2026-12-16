/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2010 by Christian Gagne and Marc Parizeau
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
 *  \file   Beagle/Island/CommunicationsLocal.hpp
 *  \brief  Definition of the class Island::CommunicationsLocal.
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
 *  The program creates one LocalNetwork, then one CommunicationsLocal per
 *  island, each with the network and the island's name, and adds it to the
 *  island's System (System::addComponent) before Evolver::initialize. Every
 *  island must be constructed before any island thread starts: the
 *  constructor attaches the island to the network, and the operators check
 *  at init that their SendTo and ReceiveFrom islands are attached. The
 *  destructor detaches the island, so that islands waiting for it are
 *  released (see LocalNetwork::detach()).
 *
 *  Addresses are island names. The \c <Address name="..."/> children of the
 *  component in a configuration file are optional: an island is known if it
 *  is attached to the network. They are kept and written back.
 *
 *  At init, the island's migration mode (ec.transport.sync), interval
 *  (ec.transport.recvinterval, else ec.transport.sendinterval, if one is
 *  registered) and number of demes (size of ec.pop.size) are checked against
 *  those of the islands initialized before (LocalNetwork::checkMigration()):
 *  synchronous islands with different intervals or numbers of demes fail at
 *  init.
 *
 *  The component is not in the Factory (it needs the network): the program
 *  constructs it.
 */
class CommunicationsLocal : public Communications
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

	virtual void init(Beagle::System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	//! Return the network of the island.
	inline LocalNetwork::Handle getNetwork() const
	{
		return mNetwork;
	}

	//! Return the addresses read from \c <Address> elements.
	inline const std::vector<std::string>& getAddresses() const
	{
		return mAddresses;
	}

protected:

	LocalNetwork::Handle     mNetwork;    //!< Network of the island.
	std::vector<std::string> mAddresses;  //!< Addresses read from \c <Address> elements.
};

} // End of namespace Beagle::Island
} // End of namespace Beagle

#endif // Beagle_Island_CommunicationsLocal_hpp
