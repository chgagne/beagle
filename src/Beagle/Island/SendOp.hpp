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
 *  \file   Beagle/Island/SendOp.hpp
 *  \brief  Definition of the class Island::SendOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *
 *  Declares Beagle::Island::SendOp, the base class of the island operators
 *  that send messages.
 */

#ifndef Beagle_Island_SendOp_hpp
#define Beagle_Island_SendOp_hpp

#include <string>
#include <utility>
#include <vector>

#include "Beagle/Core.hpp"


namespace Beagle
{
namespace Island
{

/*!
 *  \class SendOp Beagle/Island/SendOp.hpp "Beagle/Island/SendOp.hpp"
 *  \brief Base class of the operators that send messages to other islands.
 *  \ingroup Island
 *  \ingroup Op
 *
 *  A SendOp holds a list of destinations, each an island address with an
 *  optional recipient, and sends one message to each of them with
 *  sendToAll(). A destination without a recipient gets
 *  getDefaultRecipient() at the time of the send, which subclasses override
 *  (TermSendOp's depends on `ec.transport.sync`). The class itself sends
 *  nothing: its operate() only warns about an empty or unknown destination
 *  list, and the subclasses Beagle::Island::TransportSendOp and
 *  Beagle::Island::TermSendOp call it before sending. It is not in the
 *  Factory.
 *
 *  \par XML
 *  The attribute `comms`, optional, names the Communications component
 *  (default "Island-Communications"); each `SendTo` child adds a
 *  destination, with the attribute `address` (required) and `recipient`
 *  (optional, written back only if given):
 *  \code{.xml}
 *  <Island-TransportSendOp comms="Island-Communications">
 *    <SendTo address="island2"/>
 *    <SendTo address="island3" recipient="Island-TransportReceiveOp"/>
 *  </Island-TransportSendOp>
 *  \endcode
 *  Reading replaces the destinations; a destination appears as many times as
 *  it is listed, and is sent as many messages.
 *
 *  \par Threading and life cycle
 *  init() checks that the Communications component exists and knows every
 *  destination (Communications::haveAddress()), so the transport must be in
 *  the System and the other islands known before the evolver is
 *  initialized.
 *
 *  \sa TransportSendOp, TermSendOp, Communications
 */
class SendOp : public Operator
{

public:

	//! SendOp allocator type.
	typedef AllocatorT<SendOp, Operator::Alloc>
		Alloc;
	//! SendOp handle type.
	typedef PointerT<SendOp, Operator::Handle>
		Handle;
	//! SendOp bag type.
	typedef ContainerT<SendOp, Operator::Bag>
		Bag;

	explicit SendOp(const std::string& inCommsName = "Island-Communications",
	                const std::string& inDefaultRecipient = std::string(),
	                const std::string& inName = "Island-SendOp");
	virtual ~SendOp();

	virtual void        addAddress(const std::string& inAddress, const std::string& inRecipient = std::string());
	virtual std::string getDefaultRecipient() const;
	virtual void        operate(Deme& ioDeme, Context& ioContext);
	virtual void        init(System& ioSystem);
	virtual void        readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void        sendToAll(const std::string& inMessage, Context& ioContext);
	virtual void        write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the name of the Communications component.
	 *  \return The name given to the constructor or read from `comms`.
	 */
	inline const std::string& getCommsName() const
	{
		return mCommsName;
	}

protected:

	//! Destinations: pairs of island address and recipient (empty: the default recipient), in order.
	typedef std::vector<std::pair<std::string, std::string>> AddressesType;

	virtual void writeAddresses(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	//! Name of the Communications component (attribute `comms`).
	std::string mCommsName;
	//! Destinations, with their recipient (empty: the default recipient).
	AddressesType mAddresses;
	//! Default recipient given to the constructor, returned by SendOp::getDefaultRecipient().
	std::string mDefaultRecipient;
};

} // End of namespace Beagle::Island
} // End of namespace Beagle


#endif // Beagle_Island_SendOp_hpp
