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
 *  \file   Beagle/Island/TransportComponent.hpp
 *  \brief  Definition of the class Island::TransportComponent.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 */

#ifndef Beagle_Island_TransportComponent_hpp
#define Beagle_Island_TransportComponent_hpp

#include <deque>
#include <string>
#include <vector>

#include "Beagle/Core.hpp"


namespace Beagle
{
namespace Island
{

/*!
 *  \class TransportComponent Beagle/Island/TransportComponent.hpp "Beagle/Island/TransportComponent.hpp"
 *  \brief System component that keeps, per deme, the indices of the sent
 *    individuals (a FIFO), so that TransportReceiveOp can put immigrants in
 *    their slots.
 *  \ingroup Island
 *
 *  Written in milestones as
 *  \c <Island-TransportComponent><Deme index="0" size="2"><Index>3</Index><Index>7</Index></Deme></Island-TransportComponent>
 *  (only the demes with indices).
 *
 *  Limit: the indices are removed only when TransportReceiveOp uses them as
 *  slots. If an island sends more individuals than it replaces (an
 *  asynchronous island that receives little, or a TransportSendOp with no
 *  TransportReceiveOp), the FIFO grows by the number sent at each migration
 *  and its oldest entries no longer match the emigrants.
 */
class TransportComponent : public Component
{

public:

	//! TransportComponent allocator type.
	typedef AllocatorT<TransportComponent, Component::Alloc>
		Alloc;
	//! TransportComponent handle type.
	typedef PointerT<TransportComponent, Component::Handle>
		Handle;
	//! TransportComponent bag type.
	typedef ContainerT<TransportComponent, Component::Bag>
		Bag;

	explicit TransportComponent(const std::string& inName = "Island-TransportComponent");

	void         getIndices(const unsigned int         inNumberToGet,
	                        std::vector<unsigned int>& outIndices,
	                        const unsigned int         inDemeIndex);
	void         insertIndices(const std::vector<unsigned int>& inIndices,
	                           const unsigned int               inDemeIndex);
	virtual void init(System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	//! Return the number of indices kept for deme \c inDemeIndex.
	inline unsigned int getNumberIndices(const unsigned int inDemeIndex) const
	{
		return (inDemeIndex < mIndices.size()) ? (unsigned int)mIndices[inDemeIndex].size() : 0;
	}

protected:

	std::vector<std::deque<unsigned int>> mIndices; //!< Per deme, indices of the sent individuals, oldest first.
};

} // End of namespace Beagle::Island
} // End of namespace Beagle


#endif // Beagle_Island_TransportComponent_hpp
