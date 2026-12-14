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
 *  \file   beagle/Coev/TermBroadcastOp.hpp
 *  \brief  Definition of the class TermBroadcastOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.11 $
 *  $Date: 2007/08/10 20:32:20 $
 */

#ifndef Beagle_TermBroadcastOp_hpp
#define Beagle_TermBroadcastOp_hpp

#include "Beagle/Core.hpp"
#include "Beagle/EC/TerminationOp.hpp"


namespace Beagle
{
namespace Coev
{

class Exchange;

/*!
 *  \class TermBroadcastOp beagle/Coev/TermBroadcastOp.hpp "beagle/Coev/TermBroadcastOp.hpp"
 *  \brief Broadcast termination criterion amoung coevolution threads operator class.
 *  \ingroup COEVF
 *
 *  Registers its System with the Coev::Exchange of the System (name
 *  "Coev-Exchange") in method init. At each call of terminate, it waits until
 *  every registered population has checked its termination, and returns true
 *  for all of them if any reached its termination criterion (that is, if the
 *  context's continue flag was already cleared by an earlier termination
 *  operator). Put it after the other termination operators of each population.
 */
class TermBroadcastOp : public EC::TerminationOp
{

public:

	//! TermBroadcastOp allocator type
	typedef AllocatorT<TermBroadcastOp,EC::TerminationOp::Alloc>
	Alloc;
	//! TermBroadcastOp handle type.
	typedef PointerT<TermBroadcastOp,EC::TerminationOp::Handle>
	Handle;
	//! TermBroadcastOp bag type.
	typedef ContainerT<TermBroadcastOp,EC::TerminationOp::Bag>
	Bag;

	explicit TermBroadcastOp(std::string inName="Coev-TermBroadcastOp");
	virtual ~TermBroadcastOp()
	{ }

	virtual void init(System& ioSystem);
	virtual bool terminate(const Deme& inDeme, Context& ioContext);

protected:

	//! Coev::Exchange of the System, set by init.
	PointerT<Exchange,Beagle::Component::Handle> mExchange;

};

}
}

#endif // Beagle_TerminationCheckOp_hpp
