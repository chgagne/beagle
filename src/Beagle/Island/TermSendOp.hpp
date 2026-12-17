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
 *  \file   Beagle/Island/TermSendOp.hpp
 *  \brief  Definition of the class Island::TermSendOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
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
 *  \brief Operator that tells the SendTo islands that this island stops.
 *  \ingroup Island
 *
 *  If termination has been requested (Context::getContinueFlag() is false),
 *  sends the body "Terminate" to every SendTo island. Place it after the
 *  termination operators of the main loop.
 *
 *  In asynchronous mode, it sends on success if \c ec.term.sendonsuccess
 *  (default 1) and on failure if \c ec.term.sendonfailure (default 0), and the
 *  default recipient is "Island-TermReceiveOp". In synchronous mode
 *  (\c ec.transport.sync) it always sends, and the default recipient is
 *  "Island-TransportReceiveOp": the message then takes the place of the next
 *  migration message, so that the receiving island stops waiting for this one
 *  (see TransportReceiveOp). A SendTo entry with an explicit recipient keeps it.
 *
 *  The evolver stops after the deme where termination was requested, so
 *  "Terminate" is sent once. In synchronous mode it carries the stamp of
 *  that generation and deme (Communications::stampMessage()), and the
 *  receiver accepts it in place of the next migration message after that
 *  generation and deme only.
 *
 *  In synchronous mode, init() throws if a TransportSendOp of the island,
 *  initialized before this operator (it comes earlier in the main loop),
 *  sends to an island that this operator does not send to: that island
 *  would wait for this one after it stops. The first call of operate()
 *  checks again, once every operator of the evolver is initialized, so that
 *  a TransportSendOp initialized after this operator (this operator in the
 *  bootstrap set, or later in the main loop) is checked too.
 */
class TermSendOp : public SendOp
{

public:

	//! TermSendOp allocator type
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
	virtual ~TermSendOp()
	{ }

	virtual std::string getDefaultRecipient() const;
	virtual void        init(System& ioSystem);
	virtual void        registerParams(System& ioSystem);
	virtual void        operate(Deme& ioDeme, Context& ioContext);

protected:

	void checkTransportSendTo(Communications& inComms) const;

	//! Flag for send termination-on-success
	Beagle::Bool::Handle mSendOnSuccess;
	//! Flag for send termination-on-failure
	Beagle::Bool::Handle mSendOnFailure;
	//! Synchronous migration flag (ec.transport.sync)
	Beagle::Bool::Handle mSync;
	//! Whether operate() has checked the TransportSendOp islands since init().
	bool mSendToChecked;
};

} // End of namespace Beagle::Island
} // End of namespace Beagle


#endif // Beagle_Island_TermSendOp_hpp
