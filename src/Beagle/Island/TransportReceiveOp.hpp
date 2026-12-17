/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2007 by Christian Gagne and Marc Parizeau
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
 *  \file   Beagle/Island/TransportReceiveOp.hpp
 *  \brief  Definition of the class Island::TransportReceiveOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 */

#ifndef Beagle_Island_TransportReceiveOp_hpp
#define Beagle_Island_TransportReceiveOp_hpp

#include <string>
#include <vector>

#include "Beagle/Core.hpp"
#include "Beagle/EC/SelectionOp.hpp"
#include "Beagle/Island/Communications.hpp"


namespace Beagle
{
namespace Island
{

/*!
 *  \class TransportReceiveOp Beagle/Island/TransportReceiveOp.hpp "Beagle/Island/TransportReceiveOp.hpp"
 *  \brief Operator that puts immigrants from other islands into the deme.
 *  \ingroup Island
 *
 *  Every \c ec.transport.recvinterval generations (never at generation 0):
 *  - receives the bags of individuals sent to it (recipient: its own name).
 *    In synchronous mode (\c ec.transport.sync), it takes exactly one message
 *    from each \c <ReceiveFrom address="..."/> island, in the ReceiveFrom
 *    order, waiting for it if needed (Communications::receiveFrom(), bounded
 *    by \c ec.transport.timeout). In asynchronous mode it takes every message
 *    that has arrived (in arrival order), from any island. A "Terminate"
 *    body marks its sender as stopped (Communications::setStopped());
 *    a stopped island is no longer waited for, and TermReceiveOp ends the
 *    evolution. In synchronous mode each message carries the generation and
 *    deme of its sender (Communications::stampMessage()): a migration
 *    message must be from this generation and deme, and a "Terminate" must
 *    be from this generation and deme (TermSendOp before TransportSendOp in
 *    the sender's main loop) or take the place of the next message after
 *    the sender's last one (the usual order);
 *    otherwise (islands with different numbers of demes or intervals) the
 *    receive throws, naming both islands and both stamps;
 *  - sorts the immigrants best first (stable sort, so that ties keep the
 *    receive order);
 *  - replaces n = min(number received, max(1, round(ec.transport.maxreplace *
 *    deme size))) individuals: first the slots of the emigrants sent by
 *    TransportSendOp (oldest first, if \c ec.transport.replacesent), then
 *    individuals chosen by the replacement operator (attribute \c replace,
 *    default SelectRandomOp; if \c ec.transport.replaceop) for the rest. The
 *    best immigrant goes into the first slot, and so on; the replaced
 *    individuals get an invalid fitness. Each slot is used once: a slot
 *    recorded twice in the TransportComponent counts once, and a pick of
 *    the replacement operator that is already taken is dropped (not
 *    re-selected), so fewer than n may be replaced. Immigrants without a
 *    slot are discarded.
 *  If \c ec.transport.maxreplace is 0, nothing is replaced, but the messages
 *  are still taken and discarded: in synchronous mode so that later steps
 *  stay paired, in asynchronous mode so that they do not pile up.
 *  Synchronous mode requires \c ec.transport.sendinterval equal to
 *  \c ec.transport.recvinterval; init() checks it. Place TransportSendOp
 *  before TransportReceiveOp in the main loop: in a synchronous ring, an
 *  island that receives before it sends waits for its predecessor's send of
 *  the same generation, which never comes if every island does the same.
 */
class TransportReceiveOp : public Operator
{

public:

	//! TransportReceiveOp allocator type.
	typedef AllocatorT<TransportReceiveOp, Operator::Alloc>
		Alloc;
	//! TransportReceiveOp handle type.
	typedef PointerT<TransportReceiveOp, Operator::Handle>
		Handle;
	//! TransportReceiveOp bag type.
	typedef ContainerT<TransportReceiveOp, Operator::Bag>
		Bag;

	explicit TransportReceiveOp(const std::string& inCommsName = "Island-Communications",
	                            const std::string& inTransCompName = "Island-TransportComponent",
	                            const std::string& inName = "Island-TransportReceiveOp");
	explicit TransportReceiveOp(EC::SelectionOp::Handle inReplacementOp,
	                            const std::string&      inCommsName = "Island-Communications",
	                            const std::string&      inTransCompName = "Island-TransportComponent",
	                            const std::string&      inName = "Island-TransportReceiveOp");
	virtual ~TransportReceiveOp();

	void addReceiveFrom(const std::string& inAddress);
	//! Return the addresses of the ReceiveFrom islands, in order.
	inline const std::vector<std::string>& getReceiveFrom() const
	{
		return mReceiveFrom;
	}

	virtual void init(System& ioSystem);
	virtual void registerParams(System& ioSystem);
	virtual void operate(Deme& ioDeme, Context& ioContext);
	virtual void receive(Individual::Bag& outIndividuals, Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	void checkStamp(const std::string&    inMessage,
	                const std::string&    inSender,
	                const Communications& inComms,
	                std::string&          outBody,
	                Context&              ioContext) const;
	void readBag(const std::string& inMessage,
	             const std::string& inSender,
	             Individual::Bag&   ioIndividuals,
	             Context&           ioContext) const;

	//! Replacement selection operator
	EC::SelectionOp::Handle mReplacementOp;
	//! Maximum proportion of the population to replace.
	Double::Handle mMaxReplace;
	//! Name of Communications component.
	std::string mCommsName;
	//! Generations between transportations
	UInt::Handle mTransportInterval;
	//! Name of transport component
	std::string mTransCompName;
	//! Flag for use of replacement selection operator.
	Bool::Handle mUseReplaceOp;
	//! Flag to indicate if sent individuals should be replaced first.
	Bool::Handle mReplaceSent;
	//! Synchronous migration flag (ec.transport.sync)
	Bool::Handle mSync;
	//! Islands to receive from in synchronous mode, in order.
	std::vector<std::string> mReceiveFrom;
};

} // End of namespace Beagle::Island
} // End of namespace Beagle


#endif // Beagle_Island_TransportReceiveOp_hpp
