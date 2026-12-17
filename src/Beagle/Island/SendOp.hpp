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
 *  \file   Beagle/Island/SendOp.hpp
 *  \brief  Definition of the class Island::SendOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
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
 *  \brief Base class for operators that send messages via a
 *    Communications system-component.
 *  \ingroup Island
 *
 *  The islands to send to are read from \c <SendTo address="..." recipient="..."/>
 *  children; the recipient may be omitted, in which case getDefaultRecipient()
 *  is used when sending. Attribute \c comms names the Communications
 *  component (default "Island-Communications").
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

	//! Return the name of the Communications component.
	inline const std::string& getCommsName() const
	{
		return mCommsName;
	}

protected:

	//! Typedef of vector of pairs of addresses and recipients to send to
	typedef std::vector<std::pair<std::string, std::string>> AddressesType;

	virtual void writeAddresses(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	//! Name of Communications component
	std::string mCommsName;
	//! Addresses to send to, with their recipient (empty: the default recipient)
	AddressesType mAddresses;
	//! Default recipient
	std::string mDefaultRecipient;
};

} // End of namespace Beagle::Island
} // End of namespace Beagle


#endif // Beagle_Island_SendOp_hpp
