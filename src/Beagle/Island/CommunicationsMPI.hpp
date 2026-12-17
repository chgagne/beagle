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
 *  \file   Beagle/Island/CommunicationsMPI.hpp
 *  \brief  Definition of the class Island::CommunicationsMPI.
 */

#ifndef Beagle_Island_CommunicationsMPI_hpp
#define Beagle_Island_CommunicationsMPI_hpp

#include <map>
#include <set>
#include <string>
#include <vector>

#include "Beagle/Core.hpp"
#include "Beagle/Island/Communications.hpp"


namespace Beagle
{
namespace Island
{

/*!
 *  \class CommunicationsMPI Beagle/Island/CommunicationsMPI.hpp "Beagle/Island/CommunicationsMPI.hpp"
 *  \brief MPI transport: one island per MPI process (rank) of MPI_COMM_WORLD.
 *  \ingroup Island
 *
 *  Built with the CMake option BEAGLE_MPI (library Beagle::IslandMPI, header
 *  Beagle/IslandMPI.hpp). The program calls MPI_Init before initializing the
 *  island's evolver and MPI_Finalize after the island's System is destroyed;
 *  init() throws if MPI is not initialized. The component calls MPI only from
 *  the thread that runs the island (no receiver thread), so MPI_Init is
 *  enough when that thread is the main thread; a program that runs the
 *  island on another thread needs MPI_Init_thread with MPI_THREAD_SERIALIZED.
 *
 *  Addresses map island names to ranks: \c <Address name="island2"><Rank>1</Rank></Address>,
 *  read from the configuration file (a \c <Island-Communications> section)
 *  or given by the program with addAddress(). The address of this island is
 *  the name whose rank is this process's rank in MPI_COMM_WORLD (set by
 *  init()); every rank must be in [0, size of MPI_COMM_WORLD), and a rank
 *  may have one name only. The sender of a received message is the name of
 *  its source rank ("rank <n>" for a rank with no name).
 *
 *  Protocol: one MPI message per Beagle message, of MPI_BYTEs, tag
 *  CommunicationsMPI::cTag, on MPI_COMM_WORLD: four bytes giving the length
 *  of the recipient name (most significant byte first), the recipient name,
 *  then the body. Messages from different senders therefore never mix. The
 *  program must not receive messages with that tag on MPI_COMM_WORLD
 *  itself (a private communicator, which needs a collective call at start,
 *  is later work). Sends are non-blocking (MPI_Isend), so that islands that send to
 *  each other before receiving do not deadlock; their buffers are kept until
 *  the sends complete. getMessageQueue() and waitForMessage() receive every
 *  message that has arrived (MPI_Iprobe, MPI_Recv) and keep, in arrival
 *  order, those not asked for yet: messages from one rank arrive in the
 *  order sent (MPI's ordering rule), so the order per (sender, recipient)
 *  holds. waitForMessage() polls with a short sleep until its message
 *  arrives or ec.transport.timeout seconds have passed; it returns false
 *  (the island has stopped) once the sending island has said goodbye
 *  (close()) and none of its messages is left.
 *
 *  Shutdown: close(), called by the destructor if the program has not
 *  called it, sends a goodbye message (reserved recipient
 *  CommunicationsMPI::cGoodbye) to every other island of the address list,
 *  then receives and drops every incoming message of the transport until it
 *  has a goodbye from every other island of the list and its own sends have
 *  completed, or ec.transport.timeout seconds have passed with nothing
 *  happening (no send completed, nothing received; then it prints a warning
 *  to std::cerr). An island that stops early (e.g. on a fitness
 *  criterion) thus still takes the emigrants its neighbours send until they
 *  stop too, so that their sends complete; messages from one rank arrive in
 *  order, so a goodbye comes after all its sender's messages. Each island
 *  waits for every island of its list: the address lists must be symmetric
 *  (each island lists the islands that list it), and one island per
 *  process is expected (the dropped messages are for this process's
 *  island). With MPI, ec.transport.timeout must be positive (init() throws
 *  otherwise). In close(), unlike waitForMessage(), the timeout counts time
 *  with nothing arriving. close() waits for every island of the address
 *  list, including islands that send nothing to this one, so the timeout
 *  must exceed the longest silence of any of them while it finishes: in a
 *  synchronous cycle of N islands, the last island to stop can lag the
 *  first by up to N-1 migration intervals of generations (in a three-island
 *  ring where island1 stops at once, island2 hears nothing from island3
 *  until its goodbye). The program calls MPI_Finalize after close() or
 *  after destroying the System.
 *
 *  A copy (copy constructor, assignment) takes the configuration only (the
 *  addresses): received messages, pending sends and the rank stay with the
 *  original, and a copy is not initialized until its init().
 *
 *  The component is in the Factory (Island-CommunicationsMPI) and is added
 *  to the System, as "Island-Communications", by Island::PackageMPI.
 */
class CommunicationsMPI : public Communications
{

public:

	//! CommunicationsMPI allocator type.
	typedef AllocatorT<CommunicationsMPI, Communications::Alloc> Alloc;
	//! CommunicationsMPI handle type.
	typedef PointerT<CommunicationsMPI, Communications::Handle> Handle;
	//! CommunicationsMPI bag type.
	typedef ContainerT<CommunicationsMPI, Communications::Bag> Bag;

	//! MPI tag of the messages of the transport.
	static const int cTag = 1;
	//! Recipient of the goodbye message sent by close() (never delivered to an operator).
	static const char* const cGoodbye;

	explicit CommunicationsMPI(const std::string& inName = "Island-Communications");
	CommunicationsMPI(const CommunicationsMPI& inOriginal);
	virtual ~CommunicationsMPI();
	CommunicationsMPI& operator=(const CommunicationsMPI& inOriginal);

	void addAddress(const std::string& inName, int inRank);
	int  getRank(const std::string& inAddress) const;
	void close();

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

	//! Return the addresses: island name to rank.
	inline const std::map<std::string, int>& getAddresses() const
	{
		return mRanks;
	}

	//! Return the number of sends not completed yet.
	inline unsigned int getPendingSends() const
	{
		return (unsigned int)mSends.size();
	}

protected:

	//! A send in progress: its MPI request (an MPI_Request) and its buffer.
	struct PendingSend;

	void        checkMPI(const std::string& inWhat) const;
	void        completeSends();
	void        post(const std::string& inAddress, const std::string& inRecipient, const std::string& inMessage);
	std::string getSenderName(int inRank) const;
	void        receiveArrived();

	std::map<std::string, int> mRanks;     //!< Island name to rank.
	MessageQueue               mArrived;   //!< Messages received and not taken yet, oldest first.
	std::vector<PendingSend*>  mSends;     //!< Sends in progress.
	std::set<std::string>      mGoodbyes;  //!< Islands whose goodbye was received.
	int                        mRank;      //!< Rank of this process (-1 before init()).
	bool                       mClosed;    //!< True once close() was called.
};

} // End of namespace Beagle::Island
} // End of namespace Beagle

#endif // Beagle_Island_CommunicationsMPI_hpp
