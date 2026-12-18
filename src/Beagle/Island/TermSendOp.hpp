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
 *  \file   Beagle/Island/TermSendOp.hpp
 *  \brief  Definition of the class Island::TermSendOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *
 *  Declares Beagle::Island::TermSendOp, the operator that tells other islands
 *  that this island stops.
 */

#ifndef Beagle_Island_TermSendOp_hpp
#define Beagle_Island_TermSendOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/Island/SendOp.hpp"


namespace Beagle
{
namespace Island
{

/*!
 *  \class TermSendOp Beagle/Island/TermSendOp.hpp "Beagle/Island/TermSendOp.hpp"
 *  \brief Operator that tells the `SendTo` islands that this island stops.
 *  \ingroup Island
 *  \ingroup Op
 *
 *  If termination has been requested in this generation (the context's
 *  continue flag is false), sends the body "Terminate" to every `SendTo`
 *  island. Place it after the termination operators of the main loop,
 *  TermReceiveOp included, so that a stop received from a neighbour is
 *  passed on; the evolver stops after the deme where termination was
 *  requested, so "Terminate" is sent once.
 *
 *  \par Algorithm
 *  - In synchronous migration (`ec.transport.sync`), it always sends, and the
 *    default recipient is "Island-TransportReceiveOp": the message takes the
 *    place of the next migration message, so that the receiving island stops
 *    waiting for this one (see the termination walk-through on the Island
 *    group page). The message carries the stamp of the generation and deme
 *    where termination was requested (Communications::stampMessage()), and
 *    the receiver accepts it only in place of the next migration message
 *    after that generation and deme, or in place of the message of that
 *    same generation and deme (when this operator comes before
 *    TransportSendOp).
 *  - In asynchronous migration, the default recipient is
 *    "Island-TermReceiveOp", and it sends on a successful termination (the
 *    context's termination-successful flag, set by Beagle::EC::TermMaxFitnessOp
 *    and Beagle::EC::TermMinFitnessOp) if `ec.term.sendonsuccess`, and on any
 *    other termination if `ec.term.sendonfailure`. With the defaults, an
 *    island stopped by a generation limit or by TermReceiveOp does not pass
 *    the stop on.
 *  A `SendTo` entry with an explicit recipient keeps it in both modes.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.term.sendonsuccess` | Bool | 1 | Asynchronous migration: send "Terminate" when the termination is successful. |
 *  | `ec.term.sendonfailure` | Bool | 0 | Asynchronous migration: send "Terminate" when it is not. |
 *  Also uses `ec.transport.sync` (see Beagle::Island::Communications).
 *
 *  \par XML
 *  As Beagle::Island::SendOp: attribute `comms` and `SendTo` children:
 *  \code{.xml}
 *  <Island-TermSendOp>
 *    <SendTo address="island2"/>
 *  </Island-TermSendOp>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  In synchronous migration, every island that a TransportSendOp of this
 *  island sends to waits for this island at each migration step, so it must
 *  receive the "Terminate" too. init() throws if a TransportSendOp of the
 *  island initialized before this operator (earlier in the main loop) sends
 *  to an island that this operator does not send to. The first call of
 *  operate() checks again, once every operator of the evolver is
 *  initialized, so that a TransportSendOp initialized after this operator
 *  (this operator in the bootstrap set, or later in the main loop) is
 *  checked too. The check uses the islands recorded by
 *  Communications::addTransportSendTo().
 *
 *  \sa TermReceiveOp, TransportReceiveOp, SendOp
 */
class TermSendOp : public SendOp
{

public:

	//! TermSendOp allocator type.
	typedef AllocatorT<TermSendOp, SendOp::Alloc>
		Alloc;
	//! TermSendOp handle type.
	typedef PointerT<TermSendOp, SendOp::Handle>
		Handle;
	//! TermSendOp bag type.
	typedef ContainerT<TermSendOp, SendOp::Bag>
		Bag;

	explicit TermSendOp(const std::string& inCommsName = "Island-Communications",
	                    const std::string& inName = "Island-TermSendOp");
	//! Destructor.
	virtual ~TermSendOp()
	{ }

	virtual std::string getDefaultRecipient() const;
	virtual void        init(System& ioSystem);
	virtual void        registerParams(System& ioSystem);
	virtual void        operate(Deme& ioDeme, Context& ioContext);

protected:

	void checkTransportSendTo(Communications& inComms) const;

	//! Send on a successful termination, asynchronous migration (`ec.term.sendonsuccess`).
	Beagle::Bool::Handle mSendOnSuccess;
	//! Send on another termination, asynchronous migration (`ec.term.sendonfailure`).
	Beagle::Bool::Handle mSendOnFailure;
	//! Synchronous migration flag (`ec.transport.sync`).
	Beagle::Bool::Handle mSync;
	//! Whether operate() has checked the TransportSendOp islands since init().
	bool mSendToChecked;
};

} // End of namespace Beagle::Island
} // End of namespace Beagle


#endif // Beagle_Island_TermSendOp_hpp
