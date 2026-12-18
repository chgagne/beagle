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
 *  \file   Beagle/Island/Communications.hpp
 *  \brief  Definition of the class Island::Communications.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *
 *  Declares Beagle::Island::Communications, the base class of the island-model
 *  transports, with its message type and local message queue.
 */

#ifndef Beagle_Island_Communications_hpp
#define Beagle_Island_Communications_hpp

#include <set>
#include <string>
#include <vector>

#include "Beagle/Core.hpp"


namespace Beagle
{
namespace Island
{

/*!
 *  \class Communications Beagle/Island/Communications.hpp "Beagle/Island/Communications.hpp"
 *  \brief Base class of the island-model transports (a System component).
 *  \ingroup Island
 *
 *  A Communications component sends messages to other islands and receives
 *  theirs. A message (Communications::Message) has a sender (the address of
 *  the island that sent it), a recipient (the name of the operator that
 *  reads it on the receiving island, for example "Island-TransportReceiveOp")
 *  and a body. The island operators find the component by its name
 *  (find(); "Island-Communications" by default, attribute `comms` of each
 *  operator), so a transport derived from this class keeps that name.
 *
 *  An address is an island name. The address of this island is
 *  getAddress(); a transport sets it (setAddress()) and stamps it as the
 *  sender of each message it sends. The addresses of the other islands are
 *  read from the configuration, one `Address` child per island (see
 *  readAddress()), or known otherwise by the transport (haveAddress()).
 *
 *  \par What a transport implements
 *  - readAddress(): read one `Address` element;
 *  - haveAddress(): whether an island address is known;
 *  - sendMessage(): send one message, without waiting for the receiver;
 *  - getMessageQueue(): append every message received since the last call,
 *    in arrival order, to the given queue, without removing anything from it;
 *  - waitForMessage(): block until a message from a given island to a given
 *    recipient arrives, and return the oldest such message; throw a
 *    Beagle::RunTimeException if none arrives within getTimeout() seconds;
 *    return false only if the transport knows that the island can send no
 *    more messages (for example it left the network), and the caller then
 *    treats that island as stopped.
 *  A transport that overrides registerParams() or init() calls this class's
 *  version.
 *
 *  \par Receiving: the local queue
 *  The component keeps a local queue of messages (mMessageQueue), oldest
 *  first, separate from what the transport still holds. Messages are taken
 *  in two ways:
 *  - asynchronously: CommunicationsOp calls getMessages() once per
 *    generation and deme, which purges the local queue and appends to it the
 *    messages the transport received since the last call; operators then
 *    take their messages with getNextMessage() (oldest first, matched on the
 *    recipient only). The purge deletes the messages left in the queue,
 *    except those of the recipients put on the do-not-purge list with
 *    doNotPurge() (TransportReceiveOp and TermReceiveOp put themselves on it
 *    at init), which stay until taken. Before the first getMessages(), the
 *    queue is not valid: getNextMessage() logs a warning and finds nothing;
 *  - synchronously: receiveFrom() returns the oldest message from a given
 *    island to a given recipient, from the local queue if one is there (it
 *    is older than anything the transport holds), else from
 *    waitForMessage().
 *
 *  \par Stopped islands
 *  An island that stops sends the body "Terminate". The operator that gets
 *  it records the sender with setStopped() (TransportReceiveOp in
 *  synchronous mode, also when waitForMessage() returns false;
 *  TransportReceiveOp or TermReceiveOp in asynchronous mode); TermReceiveOp
 *  then ends this island's evolution, and receiveFrom() is no longer called
 *  for that island.
 *
 *  \par Stamps of synchronous messages
 *  In synchronous migration, TransportSendOp and TermSendOp put a stamp
 *  before each body: the sender's generation and deme index on one line,
 *  made by stampMessage(). For the migration message of deme 0 at
 *  generation 12:
 *  \verbatim
    12/0
    <IndividualBag><Individual>...</Individual>...</IndividualBag>
    \endverbatim
 *  TransportReceiveOp removes the stamp (unstampMessage()) and throws if it
 *  is not the generation and deme it expects, so that islands out of step
 *  (different numbers of demes or migration intervals) stop with an error
 *  instead of exchanging the wrong messages. Asynchronous messages carry no
 *  stamp.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.transport.sync` | Bool | 1 | Synchronous migration (see the Island group page). |
 *  | `ec.transport.timeout` | Double | 60 | Longest wait of waitForMessage(), in seconds, counted from its start; must be greater than 0 in synchronous migration (init() throws). |
 *  Both are registered by registerSyncParam() and registerTimeoutParam().
 *  The island operators also call registerSyncParam(), so that whichever
 *  runs first registers `ec.transport.sync` and the others share the entry;
 *  `ec.transport.timeout` is registered by the component only. In a synchronous cycle of N islands, an
 *  island can lag its successor by up to N-1 migration intervals, so the
 *  timeout must exceed that time.
 *
 *  \par XML
 *  The component is written in the System section of milestones and can be
 *  read from a configuration file; readWithSystem() calls readAddress() for
 *  each `Address` child, whose content depends on the transport:
 *  \code{.xml}
 *  <Island-Communications>
 *    <Address name="island2"/>
 *  </Island-Communications>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  The program constructs the transport and adds it to the island's System
 *  (System::addComponent()) before the evolver is initialized; the
 *  component's registerParams() and init() run with the System's, before
 *  the operators' init(), which check their addresses with haveAddress().
 *  An island uses its component from its own thread only; whether two
 *  islands' components can run in parallel depends on the transport.
 *
 *  \sa CommunicationsOp, CommunicationsLocal, CommunicationsMPI
 */
class Communications : public Beagle::Component
{

public:

	//! Communications allocator type.
	typedef AbstractAllocT<Communications, Component::Alloc> Alloc;
	//! Communications handle type.
	typedef PointerT<Communications, Component::Handle> Handle;
	//! Communications bag type.
	typedef ContainerT<Communications, Component::Bag> Bag;

	//! A message: its sender's address, its recipient and its body.
	struct Message
	{
		std::string mSender;     //!< Address of the island that sent the message.
		std::string mRecipient;  //!< Name of the receiving operator.
		std::string mBody;       //!< Body of the message.
	};
	//! Queue of messages, oldest first.
	typedef std::vector<Message> MessageQueue;

	explicit Communications(const std::string& inName = "Island-Communications");
	//! Destructor.
	virtual ~Communications()
	{ }

	/*!
	 *  \brief Reads the address of one island from an `Address` element.
	 *  \param inIter The `Address` element.
	 *  \param ioSystem Evolutionary system.
	 *
	 *  Called by readWithSystem() for each `Address` child; its attributes and
	 *  content depend on the transport.
	 */
	virtual void readAddress(Beagle::XML::ConstIterator inIter,
	                         Beagle::System&            ioSystem) = 0;

	/*!
	 *  \brief Tells whether the transport can reach an island.
	 *  \param inAddress Address (island name) to check.
	 *  \return True if messages can be sent to and received from \p inAddress.
	 *
	 *  The island operators call it at init for their `SendTo` and
	 *  `ReceiveFrom` islands, so that a misspelled name fails at once.
	 */
	virtual bool haveAddress(const std::string& inAddress) = 0;

	/*!
	 *  \brief Sends a message to an island, without waiting for the receiver.
	 *  \param inAddress Address of the receiving island.
	 *  \param inRecipient Name of the recipient (an operator) on the receiving island.
	 *  \param inMessage Body of the message.
	 *  \param ioContext Evolutionary context.
	 *
	 *  The transport gives the message this island's address as sender.
	 */
	virtual void sendMessage(const std::string& inAddress,
	                         const std::string& inRecipient,
	                         const std::string& inMessage,
	                         Beagle::Context&   ioContext) = 0;

	/*!
	 *  \brief Appends the messages received since the last call to a queue.
	 *  \param ioQueue Queue the messages are appended to, in arrival order;
	 *    nothing in it is removed.
	 *
	 *  The messages appended are no longer held by the transport.
	 */
	virtual void getMessageQueue(MessageQueue& ioQueue) = 0;

	/*!
	 *  \brief Waits for the oldest message from one island to one recipient.
	 *  \param inFrom Address of the sending island.
	 *  \param inRecipient Name of the recipient.
	 *  \param outBody Body of the message received.
	 *  \param ioContext Evolutionary context.
	 *  \return True if a message was received; false if the transport knows
	 *    that \p inFrom can send no more messages.
	 *  \throw Beagle::RunTimeException If no message arrives within getTimeout() seconds.
	 *
	 *  The other messages that arrive meanwhile stay with the transport, in
	 *  arrival order, for later calls and getMessageQueue().
	 */
	virtual bool waitForMessage(const std::string& inFrom,
	                            const std::string& inRecipient,
	                            std::string&       outBody,
	                            Beagle::Context&   ioContext) = 0;

	/*!
	 *  \brief Returns the address (island name) of this island.
	 *  \return The address, empty until the transport has set it.
	 */
	inline const std::string& getAddress() const
	{
		return mAddress;
	}

	/*!
	 *  \brief Tells whether getMessages() has filled the local queue at least once.
	 *  \return True after the first getMessages() or purgeMessages(..., true).
	 */
	inline bool isMessageQueueValid() const
	{
		return mMessageQueueValid;
	}

	void doNotPurge(const std::string& inRecipient);
	void purgeMessages(Beagle::Context& ioContext,
	                   bool             inPurgeEverything = false);
	void getMessages(Beagle::Context& ioContext);
	bool getNextMessage(const std::string& inRecipient,
	                    std::string&       outMessage,
	                    Beagle::Context&   ioContext);
	bool getNextMessage(const std::string& inRecipient,
	                    Message&           outMessage,
	                    Beagle::Context&   ioContext);
	bool receiveFrom(const std::string& inFrom,
	                 const std::string& inRecipient,
	                 std::string&       outBody,
	                 Beagle::Context&   ioContext);
	void logAllMessages(Beagle::Context& ioContext);

	void setStopped(const std::string& inAddress);
	bool isStopped(const std::string& inAddress) const;
	/*!
	 *  \brief Returns the islands known to have stopped (see setStopped()).
	 *  \return The addresses, in alphabetical order.
	 */
	inline const std::set<std::string>& getStoppedAddresses() const
	{
		return mStopped;
	}

	bool   isSync() const;
	double getTimeout() const;

	static std::string stampMessage(unsigned int       inGeneration,
	                                unsigned int       inDeme,
	                                const std::string& inBody);
	static bool        unstampMessage(const std::string& inMessage,
	                                  unsigned int&      outGeneration,
	                                  unsigned int&      outDeme,
	                                  std::string&       outBody);

	void addTransportSendTo(const std::string& inAddress);
	/*!
	 *  \brief Returns the islands that the TransportSendOp operators of this island send to.
	 *  \return The addresses recorded by addTransportSendTo() at their init.
	 */
	inline const std::set<std::string>& getTransportSendTo() const
	{
		return mTransportSendTo;
	}

	static Handle                 find(Beagle::System&    ioSystem,
	                                   const std::string& inName,
	                                   const std::string& inUser);
	static Beagle::Bool::Handle   registerSyncParam(Beagle::System& ioSystem);
	static Beagle::Double::Handle registerTimeoutParam(Beagle::System& ioSystem);

	virtual void init(Beagle::System& ioSystem);
	virtual void registerParams(Beagle::System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter,
	                            Beagle::System&            ioSystem);

protected:

	//! List of the recipients whose messages are not purged.
	typedef std::vector<std::string> DoNotPurgeListType;

	void checkTimeout(const std::string& inWhy) const;

	/*!
	 *  \brief Sets the address (island name) of this island.
	 *  \param inAddress Island name; the transport stamps it as the sender of its messages.
	 */
	inline void setAddress(const std::string& inAddress)
	{
		mAddress = inAddress;
	}

	MessageQueue           mMessageQueue;       //!< Local queue of messages, oldest first.
	bool                   mMessageQueueValid;  //!< True once getMessages() was called.
	DoNotPurgeListType     mDoNotPurgeList;     //!< Recipients whose messages are not purged.
	std::string            mAddress;            //!< Address of this island.
	std::set<std::string>  mStopped;            //!< Islands known to have stopped.
	std::set<std::string>  mTransportSendTo;    //!< Islands a TransportSendOp sends to.
	Beagle::Bool::Handle   mSync;               //!< `ec.transport.sync` (NULL before registerParams()).
	Beagle::Double::Handle mTimeout;            //!< `ec.transport.timeout` (NULL before registerParams()).
};

} // End of namespace Beagle::Island
} // End of namespace Beagle


#endif // Beagle_Island_Communications_hpp
