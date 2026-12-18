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
 *  \file   Beagle/Island/TransportComponent.hpp
 *  \brief  Definition of the class Island::TransportComponent.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *
 *  Declares Beagle::Island::TransportComponent, which keeps the slots of the
 *  individuals sent by each deme.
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
 *  \brief System component that remembers, per deme, the slots of the individuals
 *    sent, so that immigrants take their place.
 *  \ingroup Island
 *
 *  When the immigrants replace the emigrants, the individuals that left a
 *  deme are the ones that new individuals come in for, and the population
 *  keeps its other members. The component links the two operators:
 *  TransportSendOp appends the indices of the individuals it sends
 *  (insertIndices()), and TransportReceiveOp, if `ec.transport.replacesent`
 *  is true, takes the oldest ones as the slots of its immigrants
 *  (getIndices()). Island::Package adds one, named
 *  "Island-TransportComponent", to the System.
 *
 *  \par Data layout
 *  One FIFO (a std::deque) of deme indices per deme, oldest first. With a
 *  deme 0 that sent individuals 3 and 7 at generation 4 and got no
 *  immigrant then, sent 5 at generation 5, and got two immigrants at
 *  generation 5:
 *  \verbatim
    after the send of generation 4   deme 0: [3, 7]
    after the send of generation 5   deme 0: [3, 7, 5]
    receive of generation 5 takes 2  slots 3 and 7;  deme 0: [5]
    \endverbatim
 *  An index can appear more than once (the selection of the emigrants
 *  draws with replacement); TransportReceiveOp uses each slot once. The
 *  indices are positions in the deme, which other operators may have
 *  reordered since; they are slots, not identities.
 *
 *  \par XML
 *  The component is written in milestones (only the demes with indices),
 *  and read back on restart; reading replaces every FIFO:
 *  \code{.xml}
 *  <Island-TransportComponent>
 *    <Deme index="0" size="2"><Index>3</Index><Index>7</Index></Deme>
 *  </Island-TransportComponent>
 *  \endcode
 *  `size` must equal the number of `Index` children.
 *
 *  \par Limits
 *  The indices are removed only when TransportReceiveOp uses them as
 *  slots. If an island sends more individuals than it replaces (an
 *  asynchronous island that receives little, a `ec.transport.maxreplace`
 *  smaller than `ec.transport.send`, or a TransportSendOp with no
 *  TransportReceiveOp), the FIFO grows at each migration and its oldest
 *  entries no longer match the latest emigrants.
 *
 *  \sa TransportSendOp, TransportReceiveOp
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

	/*!
	 *  \brief Returns the number of indices kept for a deme.
	 *  \param inDemeIndex Index of the deme.
	 *  \return Size of the deme's FIFO; 0 for a deme beyond the last one known.
	 */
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
