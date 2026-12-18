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
 *  \file   Beagle/Island/TransportSendOp.hpp
 *  \brief  Definition of the class Island::TransportSendOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *
 *  Declares Beagle::Island::TransportSendOp, the operator that sends
 *  emigrants to other islands.
 */

#ifndef Beagle_Island_TransportSendOp_hpp
#define Beagle_Island_TransportSendOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC/SelectionOp.hpp"
#include "Beagle/Island/SendOp.hpp"


namespace Beagle
{
namespace Island
{

/*!
 *  \class TransportSendOp Beagle/Island/TransportSendOp.hpp "Beagle/Island/TransportSendOp.hpp"
 *  \brief Operator that sends emigrants of the deme to other islands.
 *  \ingroup Island
 *  \ingroup Op
 *
 *  A Beagle::Island::SendOp that, at each migration step, selects some
 *  individuals of the deme, records their slots in the
 *  Beagle::Island::TransportComponent and sends copies of them, as one
 *  message, to every `SendTo` island (default recipient
 *  "Island-TransportReceiveOp"). The emigrants stay in the deme.
 *
 *  \par Algorithm
 *  At generation \e g, for the deme of \e n individuals being processed:
 *  -# If `ec.transport.sendinterval` is 0, or \e g is 0, or \e g is not a
 *     multiple of the interval, does nothing.
 *  -# Computes \f$k = \lceil p\,n \rceil\f$, with \e p =
 *     `ec.transport.send`, and selects \e k individuals with the selection
 *     operator (attribute `select`, Beagle::EC::SelectRandomOp by default),
 *     with the context's selection index set to 0 for the call. Like any
 *     selection, it can pick an individual more than once. If it returns
 *     fewer than \e k, only those are sent, with a warning.
 *  -# Shuffles the selected indices with the System's randomizer, appends
 *     them to the deme's FIFO of the TransportComponent, and puts the
 *     individuals, in that order, in a bag.
 *  -# Sends the bag, serialized as XML (an `IndividualBag` element), to every
 *     `SendTo` island (send()). In synchronous mode the message starts with
 *     the stamp "<g>/<deme index>" (Communications::stampMessage()).
 *  In synchronous mode (`ec.transport.sync`), exactly one message goes to
 *  each `SendTo` island at each send step, even an empty bag (an empty deme,
 *  or \e k = 0 when \e p is 0), so that the receivers never wait for a
 *  message that will not come; in asynchronous mode an empty deme sends
 *  nothing.
 *
 *  Place it after the evaluation, so that the emigrants have a valid
 *  fitness, and before TransportReceiveOp: in a synchronous ring every
 *  island must send before it waits for its predecessor's message of the
 *  same generation.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.transport.sendinterval` | UInt | 1 | Generations between two sends; 0 disables sending. Must equal `ec.transport.recvinterval` in synchronous mode. |
 *  | `ec.transport.send` | Float | 0.05 | Proportion of the deme sent, rounded up. |
 *  Also uses `ec.transport.sync` (see Beagle::Island::Communications), and
 *  registers the parameters of its selection operator.
 *
 *  \par XML
 *  The attributes `comms` and `select` are optional; `select` names the
 *  selection operator by its Factory name. The `SendTo` children are those
 *  of Beagle::Island::SendOp:
 *  \code{.xml}
 *  <Island-TransportSendOp select="SelectTournamentOp">
 *    <SendTo address="island2"/>
 *  </Island-TransportSendOp>
 *  \endcode
 *  `comms` is always written, `select` whenever there is a selection operator.
 *
 *  \par Threading and life cycle
 *  init() records the `SendTo` islands in the Communications component
 *  (Communications::addTransportSendTo(), for TermSendOp's check), then
 *  registers the parameters of the selection operator again, in case it
 *  was read with `select` after registerParams() ran, and initializes it.
 *
 *  \sa TransportReceiveOp, TransportComponent, SendOp
 */
class TransportSendOp : public SendOp
{

public:

	//! TransportSendOp allocator type.
	typedef AllocatorT<TransportSendOp, SendOp::Alloc>
		Alloc;
	//! TransportSendOp handle type.
	typedef PointerT<TransportSendOp, SendOp::Handle>
		Handle;
	//! TransportSendOp bag type.
	typedef ContainerT<TransportSendOp, SendOp::Bag>
		Bag;

	explicit TransportSendOp(const std::string& inCommsName = "Island-Communications",
	                         const std::string& inTransCompName = "Island-TransportComponent",
	                         const std::string& inDefaultRecipient = "Island-TransportReceiveOp",
	                         const std::string& inName = "Island-TransportSendOp");
	explicit TransportSendOp(EC::SelectionOp::Handle inSelectionOp,
	                         const std::string&      inCommsName = "Island-Communications",
	                         const std::string&      inTransCompName = "Island-TransportComponent",
	                         const std::string&      inDefaultRecipient = "Island-TransportReceiveOp",
	                         const std::string&      inName = "Island-TransportSendOp");
	virtual ~TransportSendOp();

	virtual void init(System& ioSystem);
	virtual void registerParams(System& ioSystem);
	virtual void operate(Deme& ioDeme, Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void send(const Individual::Bag& inIndividuals, Context& ioContext);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	//! Selection operator of the emigrants (attribute `select`).
	EC::SelectionOp::Handle mSelectionOp;
	//! Proportion of the deme to send (`ec.transport.send`).
	Float::Handle mProportionToSend;
	//! Generations between two sends (`ec.transport.sendinterval`).
	UInt::Handle mTransportInterval;
	//! Synchronous migration flag (`ec.transport.sync`).
	Bool::Handle mSync;
	//! Name of the TransportComponent.
	std::string mTransCompName;
};

} // End of namespace Beagle::Island
} // End of namespace Beagle


#endif // Beagle_Island_TransportSendOp_hpp
