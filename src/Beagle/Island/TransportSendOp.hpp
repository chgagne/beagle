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
 *  \file   Beagle/Island/TransportSendOp.hpp
 *  \brief  Definition of the class Island::TransportSendOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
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
 *  \brief Operator that sends emigrants to other islands via the Communications component.
 *  \ingroup Island
 *
 *  Every \c ec.transport.sendinterval generations (never at generation 0),
 *  selects \c ceil(ec.transport.send * deme size) individuals of the deme with
 *  the selection operator (attribute \c select, default SelectRandomOp),
 *  records their indices in the TransportComponent (so that
 *  TransportReceiveOp can put immigrants in their slots), and sends them, as
 *  one serialized Individual::Bag, to every SendTo island (default recipient
 *  "Island-TransportReceiveOp"). The emigrants stay in the deme. If the
 *  selection returns fewer individuals than requested, only those are sent.
 *
 *  In synchronous mode (\c ec.transport.sync), exactly one message is sent to
 *  each SendTo island at each send step, even with no individual (empty deme,
 *  or a proportion that rounds to 0), so that receivers never wait for a
 *  message that will not come. Place it after the evaluation, so that the
 *  emigrants have a valid fitness, and before TransportReceiveOp: in a
 *  synchronous ring every island must send before it waits for its
 *  predecessor's message of the same generation.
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

	//! Selection operator used to select individuals to send
	EC::SelectionOp::Handle mSelectionOp;
	//! Proportion of the population to send
	Float::Handle mProportionToSend;
	//! Generations between transportations
	UInt::Handle mTransportInterval;
	//! Synchronous migration flag (ec.transport.sync)
	Bool::Handle mSync;
	//! Name of transport component
	std::string mTransCompName;
};

} // End of namespace Beagle::Island
} // End of namespace Beagle


#endif // Beagle_Island_TransportSendOp_hpp
