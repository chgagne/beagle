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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/EC/HistoryMarkOp.hpp
 *  \brief  Definition of the class HistoryMarkOp.
 *  \author Alexandre Devert
 *
 *  Declares Beagle::EC::HistoryMarkOp, the operator that records a `mark` entry
 *  in the history for every individual of a deme.
 */

#ifndef Beagle_EC_HistoryMarkOp_hpp
#define Beagle_EC_HistoryMarkOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class HistoryMarkOp Beagle/EC/HistoryMarkOp.hpp "Beagle/EC/HistoryMarkOp.hpp"
 *  \brief Records a `mark` history entry for each individual of the deme.
 *  \ingroup EC
 *  \ingroup Op
 *  \ingroup History
 *
 *  When a Beagle::History component is installed in the System, operate() calls
 *  Beagle::History::trace() once for each individual of the deme, with no
 *  parent, the operator's name and the action `mark`. Placed at a chosen point
 *  of the main-loop set, it records which individuals were present in the deme
 *  at that point. A trace for an individual whose history identifier and
 *  variation number already have an entry adds the action and the operator name
 *  to that entry; otherwise a new entry is made (see Beagle::History::trace()).
 *  Each individual must already carry a history identifier, as the
 *  initialization operators give it, otherwise History::trace() throws. Without
 *  a History component the operator does nothing. It registers no parameter.
 *
 *  \par XML
 *  The element has no attribute: <tt>\<HistoryMarkOp/\></tt>.
 *
 *  \sa Beagle::History, Beagle::EC::HistoryFlushOp
 */
class HistoryMarkOp : public Beagle::Operator
{

public:

	//! HistoryMarkOp allocator type.
	typedef Beagle::AllocatorT<HistoryMarkOp, Beagle::Operator::Alloc> Alloc;
	//! HistoryMarkOp handle type.
	typedef Beagle::PointerT<HistoryMarkOp, Beagle::Operator::Handle> Handle;
	//! HistoryMarkOp bag type.
	typedef Beagle::ContainerT<HistoryMarkOp, Beagle::Operator::Bag> Bag;

	explicit HistoryMarkOp(std::string inName = "HistoryMarkOp");
	//! Destructor.
	virtual ~HistoryMarkOp()
	{ }

	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);

protected:

	virtual void mark(Beagle::Individual::Bag& ioIndividuals, Beagle::Context& ioContext);
};

}

}

#endif // Beagle_EC_HistoryMarkOp_hpp
