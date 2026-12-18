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
 *  \author Christian Gagne
 *
 *  Declares Beagle::Island::CommunicationsMPI, the MPI transport of the
 *  island model (library Beagle::IslandMPI). The header does not include
 *  mpi.h.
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
 *  Built with the CMake option `BEAGLE_MPI` (library `Beagle::IslandMPI`,
 *  header Beagle/IslandMPI.hpp). Each MPI process runs one island, with its
 *  own System and Evolver; Beagle::Island::PackageMPI adds this component to
 *  the System under the name "Island-Communications".
 *
 *  \par Addresses
 *  An address maps an island name to a rank of MPI_COMM_WORLD. The
 *  addresses are read from the component's section of the configuration
 *  file (see XML below) or given by the program with addAddress(). Every
 *  rank must be in [0, size of MPI_COMM_WORLD), a name has one rank and a
 *  rank one name. init() sets the address of this island to the name whose
 *  rank is this process's rank. The sender of a received message is the name
 *  of its source rank ("rank <n>" for a rank with no name). Usually every
 *  process reads the same configuration, so every island knows the whole
 *  address list, and the address lists must be symmetric (each island lists
 *  the islands that list it), because close() waits for every island of the
 *  list.
 *
 *  \par Message format
 *  One MPI message per Beagle message, an array of MPI_BYTE with tag
 *  CommunicationsMPI::cTag (1) on MPI_COMM_WORLD: four bytes giving the
 *  length \e r of the recipient name, most significant byte first, then the
 *  \e r bytes of the recipient name, then the body. The sender is not in
 *  the message: it is the MPI source rank. A message of 3 bytes of body to
 *  "Island-TransportReceiveOp" (25 characters) is 32 bytes long:
 *  \verbatim
    offset  0  1  2  3     4 ... 28                       29 30 31
    bytes   00 00 00 19    "Island-TransportReceiveOp"    "bod"
            length = 25    recipient (25 bytes)           body (the rest)
    \endverbatim
 *  (0x19 is 25). A message is at most INT_MAX bytes.
 *  The program must not receive messages with tag 1 on MPI_COMM_WORLD
 *  itself; a private communicator, which needs a collective call at start,
 *  is later work.
 *
 *  \par Sending and receiving
 *  Sends are non-blocking (MPI_Isend), so that islands that send to each
 *  other before receiving do not deadlock; each send's buffer is kept
 *  (mSends) until MPI_Test reports it complete, which is checked at each
 *  send and receive. Receiving takes every message that has arrived
 *  (MPI_Iprobe, then MPI_Recv from the probed source) into the list mArrived,
 *  in arrival order; getMessageQueue() hands over the whole list, and
 *  waitForMessage() takes the oldest message of a (sender, recipient) pair and
 *  leaves the others. MPI keeps the order of the messages from one rank with
 *  one tag, so the order per (sender, recipient) holds. waitForMessage()
 *  polls, sleeping 50 microseconds at first and doubling up to 10
 *  milliseconds, until its message arrives or `ec.transport.timeout` seconds
 *  have passed since the call; it returns false (the island has stopped)
 *  once the sending island has said goodbye and none of its messages is left.
 *
 *  \par Shutdown
 *  close(), called by the destructor if the program has not called it,
 *  sends a goodbye message (reserved recipient CommunicationsMPI::cGoodbye,
 *  empty body) to every other island of the address list, then receives and
 *  drops every incoming message until it has a goodbye from every other
 *  island of the list and its own sends have completed. A goodbye comes
 *  after all the messages of its sender, so an island that stops early (on
 *  a fitness criterion, for example) still takes the emigrants its
 *  neighbours send until they stop too, and their sends complete. close()
 *  gives up after `ec.transport.timeout` seconds with nothing happening (no
 *  send completed, nothing received), with a warning on std::cerr. Unlike in
 *  waitForMessage(), the timeout counts time with nothing arriving, and
 *  close() waits for every island of the list, including islands that send
 *  nothing to this one; so the timeout must exceed the longest silence of
 *  any of them while it finishes. In a synchronous cycle of N islands, the
 *  last island to stop can lag the first by up to N-1 migration intervals
 *  (in a three-island ring island1 to island2 to island3 where island1
 *  stops at once, island2, which stops next, hears nothing from island3
 *  until island3's goodbye). The messages dropped are those of this
 *  process's island, which is why one island per process is expected.
 *
 *  \par Failures
 *  An island that fails with an exception and whose System is then
 *  destroyed normally closes like an island that has finished: the
 *  destructor's close() sends the same goodbye. In synchronous migration its
 *  neighbours, whose waitForMessage() then returns false, record it as
 *  stopped (TransportReceiveOp) and stop as if the run had ended normally
 *  (TermReceiveOp). The transport has no abort message. A program
 *  that must not end that way calls MPI_Abort when an island fails, as the
 *  island_maxfct example does; MPI then ends every process.
 *
 *  \par Register parameters
 *  None of its own; uses `ec.transport.sync` and `ec.transport.timeout`
 *  (see Beagle::Island::Communications). With this transport,
 *  `ec.transport.timeout` must be greater than 0 even in asynchronous
 *  migration, since close() waits too; init() throws otherwise.
 *
 *  \par XML
 *  Each `Address` child gives an island's name and its rank:
 *  \code{.xml}
 *  <Island-Communications>
 *    <Address name="island1"><Rank>0</Rank></Address>
 *    <Address name="island2"><Rank>1</Rank></Address>
 *    <Address name="island3"><Rank>2</Rank></Address>
 *  </Island-Communications>
 *  \endcode
 *  Reading the component replaces every address, including those given
 *  before with addAddress(); writing it writes the addresses in name order.
 *
 *  \par Threading and life cycle
 *  The program calls MPI_Init before initializing the island's evolver and
 *  MPI_Finalize after the island's System is destroyed or close() has been
 *  called; init() throws if MPI is not initialized. The component calls MPI
 *  only from the thread that calls its methods (there is no receiver
 *  thread), so MPI_Init is enough when that thread is the main thread; a
 *  program that runs the island on another thread needs MPI_Init_thread with
 *  at least MPI_THREAD_SERIALIZED. Sending after close() throws.
 *
 *  \par Copies
 *  A copy (copy constructor) takes the addresses and the
 *  members of Beagle::Island::Communications (local queue and its valid
 *  flag, address, stopped islands, TransportSendOp islands, parameter
 *  handles, do-not-purge list); the MPI state (messages
 *  received in mArrived, pending sends, goodbyes, rank, closed flag) is not
 *  copied. A copy is not initialized (it sends no goodbye) until its init().
 *  Assignment is deleted (since 4.0; it kept the transport's own rank and
 *  closed flag but took the other's addresses, and nothing called it).
 *
 *  \sa PackageMPI, Communications
 */
class CommunicationsMPI : public Communications
{

public:

	/*!
	 *  \brief Allocator of CommunicationsMPI: allocate() and clone() as Beagle::AllocatorT,
	 *    copy() refused, since a transport is not assigned.
	 *
	 *  Beagle::AllocatorT implements copy() with the assignment operator, which
	 *  CommunicationsMPI does not have (since 4.0).
	 */
	class Alloc : public Communications::Alloc
	{
	public:
		virtual Beagle::Object* allocate() const;
		virtual Beagle::Object* clone(const Beagle::Object& inOriginal) const;
		virtual void            copy(Beagle::Object& outCopy, const Beagle::Object& inOriginal) const;
	};
	//! CommunicationsMPI handle type.
	typedef PointerT<CommunicationsMPI, Communications::Handle> Handle;
	//! CommunicationsMPI bag type.
	typedef ContainerT<CommunicationsMPI, Communications::Bag> Bag;

	//! MPI tag of the messages of the transport, on MPI_COMM_WORLD; reserved for it.
	static const int cTag = 1;
	//! Recipient of the goodbye message sent by close(), "Island-CommunicationsMPI-Goodbye" (never delivered to an operator; sendMessage() refuses it).
	static const char* const cGoodbye;

	explicit CommunicationsMPI(const std::string& inName = "Island-Communications");
	CommunicationsMPI(const CommunicationsMPI& inOriginal);
	virtual ~CommunicationsMPI();
	//! Deleted: a transport is not assigned (it would keep its own rank and take another's addresses).
	CommunicationsMPI& operator=(const CommunicationsMPI&) = delete;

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

	/*!
	 *  \brief Returns the addresses.
	 *  \return Map from island name to rank.
	 */
	inline const std::map<std::string, int>& getAddresses() const
	{
		return mRanks;
	}

	/*!
	 *  \brief Returns the number of sends not known to be complete.
	 *  \return Size of the list of pending sends, as of the last MPI_Test of each.
	 */
	inline unsigned int getPendingSends() const
	{
		return (unsigned int)mSends.size();
	}

protected:

	//! A send in progress: its MPI request and its buffer (defined in the source file, so that this header needs no mpi.h).
	struct PendingSend;

	void        checkMPI(const std::string& inWhat) const;
	void        completeSends();
	void        post(const std::string& inAddress, const std::string& inRecipient, const std::string& inMessage);
	std::string getSenderName(int inRank) const;
	void        receiveArrived();

	std::map<std::string, int> mRanks;     //!< Island name to rank.
	MessageQueue               mArrived;   //!< Messages received from MPI and not handed over yet, oldest first.
	std::vector<PendingSend*>  mSends;     //!< Sends in progress, owned: deleted when complete, left allocated if close() gives up.
	std::set<std::string>      mGoodbyes;  //!< Islands whose goodbye was received.
	int                        mRank;      //!< Rank of this process (-1 before init()).
	bool                       mClosed;    //!< True once close() was called.
};

} // End of namespace Beagle::Island
} // End of namespace Beagle

#endif // Beagle_Island_CommunicationsMPI_hpp
