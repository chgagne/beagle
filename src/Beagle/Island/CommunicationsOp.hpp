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
 *  \file   Beagle/Island/CommunicationsOp.hpp
 *  \brief  Definition of the class Island::CommunicationsOp.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 */

#ifndef Beagle_Island_CommunicationsOp_hpp
#define Beagle_Island_CommunicationsOp_hpp

#include <string>

#include "Beagle/Core.hpp"


namespace Beagle
{
namespace Island
{

/*!
 *  \class CommunicationsOp Beagle/Island/CommunicationsOp.hpp "Beagle/Island/CommunicationsOp.hpp"
 *  \brief Operator that fills the queue of the Communications component
 *    (Communications::getMessages()), for the asynchronous receive.
 *  \ingroup Island
 *
 *  Attribute \c comms names the Communications component (default
 *  "Island-Communications").
 */
class CommunicationsOp : public Beagle::Operator
{

public:

	//! CommunicationsOp allocator type.
	typedef AllocatorT< CommunicationsOp, Operator::Alloc > Alloc;
	//! CommunicationsOp handle type.
	typedef PointerT  < CommunicationsOp, Operator::Handle > Handle;
	//! CommunicationsOp bag type.
	typedef ContainerT< CommunicationsOp, Operator::Bag > Bag;

	explicit CommunicationsOp(const std::string& inCommsName="Island-Communications",
	                          const std::string& inName="Island-CommunicationsOp");
	virtual ~CommunicationsOp()
	{}

	virtual void operate(Deme& ioDeme, Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent=true) const;

	//! Return the name of the Communications component.
	inline const std::string& getCommsName() const
	{
		return mCommsName;
	}

protected:

	//! Name of Communications component.
	std::string mCommsName;

};

} // End of namespace Beagle::Island
} // End of namespace Beagle


#endif // Beagle_Island_CommunicationsOp_hpp
