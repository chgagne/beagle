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
 *  \file   Beagle/Island/TransportReceiveOp.hpp
 *  \brief  Definition of the class Island::TransportReceiveOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *
 *  Declares Beagle::Island::TransportReceiveOp, the operator that puts
 *  immigrants from other islands into the deme.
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
 *  \ingroup Op
 *
 *  At each migration step, takes the bags of individuals sent to it (its
 *  name is their recipient), keeps the best immigrants and copies them over
 *  some individuals of the deme: by default the emigrants that
 *  TransportSendOp sent (their slots are kept in the
 *  Beagle::Island::TransportComponent), else individuals chosen by a
 *  replacement operator. It also notices the islands that have stopped.
 *
 *  \par Algorithm
 *  At generation \e g, for deme \e d of \e n individuals:
 *  -# If `ec.transport.recvinterval` is 0, or \e g is 0, or \e g is not a
 *     multiple of the interval, does nothing.
 *  -# Receives (receive()):
 *     - in synchronous mode (`ec.transport.sync`), exactly one message from
 *       each `ReceiveFrom` island, in the `ReceiveFrom` order, waiting for it
 *       if needed (Communications::receiveFrom(), bounded by
 *       `ec.transport.timeout`). An island known to have stopped is skipped.
 *       The stamp of each message is checked (see below);
 *     - in asynchronous mode, every message for it in the local queue
 *       (filled by CommunicationsOp), from any island, in arrival order;
 *       the `ReceiveFrom` list is not used.
 *     A "Terminate" body, or in synchronous mode a transport reporting that
 *     the island can send no more, marks the sender as stopped
 *     (Communications::setStopped()); TermReceiveOp then ends the evolution.
 *     Each other message is parsed as a bag of individuals.
 *  -# Sorts all the immigrants best first, with a stable sort, so that ties
 *     keep the receive order and a seeded synchronous run does not depend on
 *     timing.
 *  -# If no immigrant arrived, stops here. If `ec.transport.maxreplace` is 0
 *     or the deme is empty, discards them: the messages are taken anyway, in
 *     synchronous mode so that later steps stay paired, in asynchronous mode
 *     so that they do not pile up in the local queue.
 *  -# Computes the number of individuals to replace,
 *     \f$k = \min(b, \max(1, \lfloor r\,n + 0.5 \rfloor))\f$, where \e b is
 *     the number of immigrants and \e r is `ec.transport.maxreplace`.
 *  -# Chooses up to \e k slots, each used once: first, if
 *     `ec.transport.replacesent`, the oldest \e k indices of the deme's FIFO
 *     in the TransportComponent (an index recorded twice, or beyond the deme,
 *     is skipped); then, if `ec.transport.replaceop` and slots are missing,
 *     individuals picked by the replacement operator (attribute `replace`,
 *     Beagle::EC::SelectRandomOp by default), shuffled with the System's
 *     randomizer; a pick already taken is dropped, not re-selected, so fewer
 *     than \e k may be replaced. With both flags false, nothing is replaced
 *     (with a warning).
 *  -# Copies the best immigrant into the first slot, the next into the
 *     second, and so on; each replaced individual gets an invalid fitness
 *     (to be evaluated by a later evaluation operator) and, if the System has
 *     a History component, a new history entry ("migration"). Immigrants
 *     without a slot are discarded.
 *
 *  \par Stamp check (synchronous mode)
 *  A migration message must carry the stamp of this island's own generation
 *  and deme, (\e g, \e d). A "Terminate" sent after the sender's deme
 *  \f$d_s\f$ of generation \f$g_s\f$ takes the place of the migration message
 *  the sender would have sent next. With \e I = `ec.transport.recvinterval`
 *  and \e D demes in this island's vivarium, that is
 *  \f[
 *    (g_s, d_s + 1) \text{ if } g_s > 0,\ g_s \bmod I = 0 \text{ and } d_s + 1 < D,
 *    \qquad \text{else } \left( \left(\lfloor g_s / I \rfloor + 1\right) I,\ 0 \right).
 *  \f]
 *  A "Terminate" stamped (\e g, \e d) is accepted too: it comes from a
 *  sender whose TermSendOp runs before its TransportSendOp. Any other stamp,
 *  or no stamp, throws a Beagle::RunTimeException naming both islands and
 *  both stamps: the islands are out of step (different numbers of demes or
 *  intervals, or a mix of modes).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.transport.recvinterval` | UInt | 1 | Generations between two receives; 0 disables receiving. Must equal `ec.transport.sendinterval` in synchronous mode. |
 *  | `ec.transport.maxreplace` | Double | 0.20 | Largest proportion of the deme replaced at each receive (rounded, at least one individual unless 0); must not be negative. |
 *  | `ec.transport.replacesent` | Bool | 1 | Immigrants take the slots of the individuals sent first. |
 *  | `ec.transport.replaceop` | Bool | 0 | The replacement operator chooses the slots still missing. |
 *  Also uses `ec.transport.sync` and `ec.transport.timeout` (see
 *  Beagle::Island::Communications), and registers the parameters of its
 *  replacement operator.
 *
 *  \par XML
 *  The attributes `comms` and `replace` are optional; `replace` names the
 *  replacement operator by its Factory name. Each `ReceiveFrom` child, with
 *  the attribute `address` (required), adds an island to receive from in
 *  synchronous mode, in order:
 *  \code{.xml}
 *  <Island-TransportReceiveOp replace="SelectWorstOp">
 *    <ReceiveFrom address="island3"/>
 *  </Island-TransportReceiveOp>
 *  \endcode
 *  `comms` is always written, `replace` whenever there is a replacement
 *  operator.
 *
 *  \par Threading and life cycle
 *  init() puts the operator's name on the do-not-purge list of the
 *  Communications component, checks that the component knows every
 *  `ReceiveFrom` island (a misspelled one would otherwise be waited for
 *  until the timeout), registers the parameters of the replacement operator
 *  again (in case it was read with `replace` after registerParams() ran) and
 *  initializes it, and, in synchronous mode, checks that
 *  `ec.transport.sendinterval` equals `ec.transport.recvinterval` (a warning
 *  if the `ReceiveFrom` list is empty). Place TransportSendOp before
 *  TransportReceiveOp in the main loop: in a synchronous ring, an island
 *  that receives before it sends waits for its predecessor's send of the
 *  same generation, which never comes if every island does the same.
 *
 *  \sa TransportSendOp, TransportComponent, TermReceiveOp, Communications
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
	/*!
	 *  \brief Returns the islands received from in synchronous mode.
	 *  \return The `ReceiveFrom` addresses, in order.
	 */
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

	//! Replacement operator (attribute `replace`).
	EC::SelectionOp::Handle mReplacementOp;
	//! Largest proportion of the deme to replace (`ec.transport.maxreplace`).
	Double::Handle mMaxReplace;
	//! Name of the Communications component (attribute `comms`).
	std::string mCommsName;
	//! Generations between two receives (`ec.transport.recvinterval`).
	UInt::Handle mTransportInterval;
	//! Name of the TransportComponent.
	std::string mTransCompName;
	//! Use the replacement operator for the missing slots (`ec.transport.replaceop`).
	Bool::Handle mUseReplaceOp;
	//! Replace the individuals sent first (`ec.transport.replacesent`).
	Bool::Handle mReplaceSent;
	//! Synchronous migration flag (`ec.transport.sync`).
	Bool::Handle mSync;
	//! Islands to receive from in synchronous mode, in order.
	std::vector<std::string> mReceiveFrom;
};

} // End of namespace Beagle::Island
} // End of namespace Beagle


#endif // Beagle_Island_TransportReceiveOp_hpp
