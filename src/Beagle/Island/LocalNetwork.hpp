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
 *  \file   Beagle/Island/LocalNetwork.hpp
 *  \brief  Definition of the class Island::LocalNetwork.
 *  \author Christian Gagne
 *
 *  Declares Beagle::Island::LocalNetwork, the mailboxes shared by the islands
 *  of the in-process transport.
 */

#ifndef Beagle_Island_LocalNetwork_hpp
#define Beagle_Island_LocalNetwork_hpp

#include <chrono>
#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>

#include "Beagle/Core.hpp"
#include "Beagle/Island/Communications.hpp"


namespace Beagle
{
namespace Island
{

/*!
 *  \class LocalNetwork Beagle/Island/LocalNetwork.hpp "Beagle/Island/LocalNetwork.hpp"
 *  \brief Mailboxes of the islands of an in-process island model.
 *  \ingroup Island
 *
 *  In the in-process transport, the islands are threads of one program and
 *  their messages stay in memory. The program creates one LocalNetwork and
 *  gives it to the Beagle::Island::CommunicationsLocal component of each
 *  island; the network is the only object the island threads share.
 *
 *  \par Mailboxes
 *  Each island name has a mailbox: a queue of messages sent to that island,
 *  oldest first, an attached flag, and a condition variable that wakes the
 *  island's waiting thread. The mailbox is created by attach() (the
 *  CommunicationsLocal constructor calls it) and kept after detach(), so that
 *  the name stays known (isKnown()) and the island can be attached again.
 *  - post() appends a message to a mailbox and never blocks. A message to a
 *    detached island is dropped; a message to a name never attached throws.
 *  - drain() takes every message of a mailbox, in arrival order (the
 *    asynchronous receive).
 *  - waitFor() takes the oldest message of a mailbox from a given island to a
 *    given recipient, waiting for it if needed; the other messages stay in
 *    the mailbox in their order (the synchronous receive). It throws a
 *    Beagle::RunTimeException after the timeout, and returns false if the
 *    sending island has detached and no message from it is left.
 *  - detach() removes an island (the CommunicationsLocal destructor calls
 *    it): its mailbox is emptied, later messages to it are dropped, and
 *    islands waiting for it are released once its last messages are taken.
 *  - abort() ends the run: every thread waiting in waitFor(), and every later
 *    call to post(), drain() or waitFor(), throws a Beagle::RunTimeException.
 *    A program whose island thread fails calls it so that the other islands
 *    stop instead of waiting for that island until the timeout. There is no
 *    way back from an abort.
 *  - getNumberAttached() counts the islands attached now; the
 *    CommunicationsLocal of each island gives it as its number of
 *    concurrent Systems (Beagle::ConcurrentSystemsHint), which sets the
 *    default thread count of an OpenMP build.
 *  - checkMigration() records the migration mode (`ec.transport.sync`),
 *    interval and number of demes of an island and throws if they differ
 *    from those of an island already recorded (CommunicationsLocal::init()
 *    calls it). A detach forgets the island's record.
 *
 *  \par Threading and life cycle
 *  Every method can be called from any thread: one mutex protects every
 *  member, and waitFor() releases it while it waits. All the islands must be
 *  attached before any of them is initialized (the operators check their
 *  `SendTo` and `ReceiveFrom` islands at init, and post() and waitFor() throw
 *  for a name never attached), so a program constructs every
 *  CommunicationsLocal before starting the island threads. The network must
 *  outlive the islands' Systems; each CommunicationsLocal holds a handle to
 *  it, which keeps it alive. The network is not copyable.
 *
 *  \sa CommunicationsLocal
 */
class LocalNetwork : public Beagle::Object
{

public:

	//! LocalNetwork handle type.
	typedef PointerT<LocalNetwork, Beagle::Object::Handle> Handle;

	LocalNetwork();
	LocalNetwork(const LocalNetwork&) = delete;
	LocalNetwork& operator=(const LocalNetwork&) = delete;
	//! Destructor.
	virtual ~LocalNetwork()
	{ }

	void         abort();
	void         attach(const std::string& inIsland);
	void         checkMigration(const std::string& inIsland, bool inSync, unsigned int inInterval,
	                            unsigned int inDemes = 0);
	void         detach(const std::string& inIsland);
	void         drain(const std::string& inIsland, Communications::MessageQueue& ioQueue);
	unsigned int getNumberAttached() const;
	bool         isAborted() const;
	bool         isAttached(const std::string& inIsland) const;
	bool         isKnown(const std::string& inIsland) const;
	void         post(const std::string& inFrom,
	                  const std::string& inTo,
	                  const std::string& inRecipient,
	                  std::string        inBody);
	bool         waitFor(const std::string&        inIsland,
	                     const std::string&        inFrom,
	                     const std::string&        inRecipient,
	                     std::chrono::milliseconds inTimeout,
	                     std::string&              outBody);

protected:

	//! Mailbox of one island.
	struct Mailbox
	{
		Communications::MessageQueue mQueue;     //!< Messages received, oldest first.
		std::condition_variable      mCondition; //!< Signals a new message, a detach or an abort.
		bool                         mAttached;  //!< Whether the island is attached.
		//! Default constructor.
		Mailbox() :
			mAttached(true)
		{ }
	};
	//! Mailbox of each island name; the mailboxes are held by pointer so that a reference to one stays valid while the map grows.
	typedef std::map<std::string, std::unique_ptr<Mailbox>> MailboxMap;
	//! Migration mode of an island.
	struct Migration
	{
		bool         mSync;      //!< Synchronous migration.
		unsigned int mInterval;  //!< Migration interval, in generations.
		unsigned int mDemes;     //!< Number of demes (0: unknown).
	};

	Mailbox& getAttachedMailbox(const std::string& inIsland, const char* inAction);
	void     notifyAll();

	mutable std::mutex               mMutex;      //!< Protects every member below.
	MailboxMap                       mMailboxes;  //!< Mailbox of each island ever attached.
	std::map<std::string, Migration> mMigrations; //!< Migration mode recorded for each island.
	bool                             mAborted;    //!< Whether the network was aborted.
};

} // End of namespace Beagle::Island
} // End of namespace Beagle

#endif // Beagle_Island_LocalNetwork_hpp
