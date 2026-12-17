/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Island/Communications.hpp
 *  \brief  Definition of the class Island::Communications.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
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
 *  theirs. A message has a sender (the address of the island that sent it),
 *  a recipient (the name of the operator that reads it on the receiving
 *  island, e.g. "Island-TransportReceiveOp") and a body.
 *
 *  Addresses of the other islands are read from the configuration (one
 *  \c <Address> child per island, see readAddress()). The address of this
 *  island is getAddress(); a transport sets it (setAddress()) and stamps it
 *  as the sender of each message it sends.
 *
 *  A transport (in-process, MPI, ...) derives from this class, keeps the
 *  component name "Island-Communications", and implements:
 *  - readAddress(): read one \c <Address> element;
 *  - haveAddress(): whether an island address is known;
 *  - sendMessage(): send one message (non-blocking for the caller);
 *  - getMessageQueue(): append every message received since the last call,
 *    in arrival order, to the given queue, without removing anything from it;
 *  - waitForMessage(): block until a message from a given island to a given
 *    recipient arrives, and return the oldest such message; throw a
 *    Beagle::RunTimeException if none arrives within getTimeout() seconds.
 *    Return false only if the transport knows that the island can send no
 *    more messages (e.g. it left the network); the caller then treats that
 *    island as stopped.
 *  A transport that overrides registerParams() must call
 *  Communications::registerParams().
 *
 *  Messages are received in two ways:
 *  - asynchronously: CommunicationsOp calls getMessages() once per
 *    generation, which fills the local queue; operators then take their
 *    messages with getNextMessage(). Before refilling, getMessages() purges
 *    the messages left in the queue, except those of the recipients
 *    registered with doNotPurge() (TransportReceiveOp and TermReceiveOp
 *    register themselves), which stay until taken;
 *  - synchronously: receiveFrom() returns the oldest message from a given
 *    island to a given recipient, from the local queue if one is there,
 *    else from waitForMessage().
 *
 *  An island that stops sends the body "Terminate". The operator that gets
 *  it records the sender with setStopped(); TermReceiveOp then ends the
 *  evolution, and a synchronous receive no longer waits for that island.
 *
 *  In synchronous migration, TransportSendOp and TermSendOp put a stamp
 *  before each body: the sender's generation and deme index on one line,
 *  "<generation>/<deme>\n" (stampMessage()). TransportReceiveOp removes it
 *  (unstampMessage()) and throws if it does not match its own generation and
 *  deme, so islands that are out of step (different numbers of demes or
 *  migration intervals) stop with an error instead of exchanging the wrong
 *  messages. Asynchronous messages carry no stamp.
 *
 *  Parameters (registered by this component and the operators that use
 *  them): \c ec.transport.sync (Bool, default 1, synchronous migration) and
 *  \c ec.transport.timeout (Double, seconds, default 60, the longest wait of
 *  waitForMessage(), counted from its start; in a synchronous cycle of N
 *  islands an island can lag its successor by up to N-1 migration intervals,
 *  so the timeout must exceed that time; init() throws in synchronous
 *  migration if it is not greater than 0).
 *
 *  \sa CommunicationsOp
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
	virtual ~Communications()
	{ }

	/*!
	 *  \brief Read the address of an island from an \c <Address> element.
	 *  \param inIter The \c <Address> element.
	 *  \param ioSystem Evolutionary system.
	 */
	virtual void readAddress(Beagle::XML::ConstIterator inIter,
	                         Beagle::System&            ioSystem) = 0;

	/*!
	 *  \brief Return true if the address \c inAddress is known.
	 *  \param inAddress Address (island name) to check.
	 */
	virtual bool haveAddress(const std::string& inAddress) = 0;

	/*!
	 *  \brief Send a message to an island.
	 *  \param inAddress Address of the receiving island.
	 *  \param inRecipient Name of the recipient on the receiving island.
	 *  \param inMessage Body of the message.
	 *  \param ioContext Evolutionary context.
	 */
	virtual void sendMessage(const std::string& inAddress,
	                         const std::string& inRecipient,
	                         const std::string& inMessage,
	                         Beagle::Context&   ioContext) = 0;

	/*!
	 *  \brief Append the messages received since the last call to \c ioQueue.
	 *  \param ioQueue Queue to append to (in arrival order); nothing in it is removed.
	 */
	virtual void getMessageQueue(MessageQueue& ioQueue) = 0;

	/*!
	 *  \brief Wait for the oldest message from \c inFrom to \c inRecipient.
	 *  \param inFrom Address of the sending island.
	 *  \param inRecipient Name of the recipient.
	 *  \param outBody Body of the message received.
	 *  \param ioContext Evolutionary context.
	 *  \return True if a message was received; false if the transport knows
	 *    that \c inFrom can send no more messages.
	 *  \throw Beagle::RunTimeException If no message arrives within getTimeout() seconds.
	 */
	virtual bool waitForMessage(const std::string& inFrom,
	                            const std::string& inRecipient,
	                            std::string&       outBody,
	                            Beagle::Context&   ioContext) = 0;

	//! Return the address (island name) of this island.
	inline const std::string& getAddress() const
	{
		return mAddress;
	}

	//! Return true once getMessages() has filled the local queue.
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
	//! Return the addresses of the islands known to have stopped.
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
	//! Return the islands that a TransportSendOp of this island sends to (recorded at its init).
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

	//! Typedef for list of recipients whose messages should not be purged
	typedef std::vector<std::string> DoNotPurgeListType;

	void checkTimeout(const std::string& inWhy) const;

	//! Set the address (island name) of this island.
	inline void setAddress(const std::string& inAddress)
	{
		mAddress = inAddress;
	}

	MessageQueue           mMessageQueue;       //!< The local queue of messages.
	bool                   mMessageQueueValid;  //!< True once getMessages() was called.
	DoNotPurgeListType     mDoNotPurgeList;     //!< Recipients whose messages are not purged.
	std::string            mAddress;            //!< Address of this island.
	std::set<std::string>  mStopped;            //!< Islands known to have stopped.
	std::set<std::string>  mTransportSendTo;    //!< Islands a TransportSendOp sends to.
	Beagle::Bool::Handle   mSync;               //!< ec.transport.sync
	Beagle::Double::Handle mTimeout;            //!< ec.transport.timeout
};

} // End of namespace Beagle::Island
} // End of namespace Beagle


#endif // Beagle_Island_Communications_hpp
