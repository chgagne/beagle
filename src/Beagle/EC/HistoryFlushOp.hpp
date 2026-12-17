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
 *  \file   Beagle/EC/HistoryFlushOp.hpp
 *  \brief  Definition of the class HistoryFlushOp.
 *  \author Alexandre Devert
 *
 *  Declares Beagle::EC::HistoryFlushOp, the operator that empties the history
 *  records once a milestone has saved them.
 */

#ifndef Beagle_EC_HistoryFlushOp_hpp
#define Beagle_EC_HistoryFlushOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class HistoryFlushOp Beagle/EC/HistoryFlushOp.hpp "Beagle/EC/HistoryFlushOp.hpp"
 *  \brief Empties the history records each time a milestone is written.
 *  \ingroup EC
 *  \ingroup Op
 *  \ingroup History
 *
 *  When a Beagle::History component is installed in the System, every traced
 *  operation adds an entry to its records, and the records are written into
 *  each milestone (see Beagle::EC::MilestoneWriteOp). Without this operator the
 *  records grow for the whole run and each milestone repeats them all.
 *  HistoryFlushOp, placed in the main-loop set right after MilestoneWriteOp,
 *  clears the records each time a milestone has just been written, so that each
 *  milestone holds only the history since the previous one.
 *
 *  \par Algorithm
 *  operate() uses the same test as MilestoneWriteOp to decide whether it acts:
 *  - it does nothing if `ms.write.prefix` is empty;
 *  - while the evolution continues (continue flag true), it does nothing if
 *    `ms.write.interval` is 0 or does not divide the generation number, or if
 *    `ms.write.perdeme` is false and the current deme is not the last one
 *    (index `ec.pop.size` size - 1);
 *  - once a termination operator has cleared the continue flag, it always acts.
 *
 *  When it acts and a History component is installed, it calls
 *  Beagle::History::flush(), which drops the stored traces and makes the next
 *  identifier the first one that later traces may use. Then, for each
 *  individual of the current deme, it allocates a new history identifier
 *  (Beagle::History::allocateNewID()) and records a trace with action `flush`
 *  whose parent is the individual's previous identifier. These traces link the
 *  individuals of the next milestone to those of the previous one, so the
 *  genealogy can be followed across milestones. Without a History component the
 *  operator only logs its message.
 *
 *  Only the individuals of the current deme receive a new identifier. With
 *  several demes, those of the other demes keep identifiers below the new first
 *  identifier: until the operator reaches their deme when `ms.write.perdeme` is
 *  true, for good when it is false (the operator then acts on the last deme
 *  only). Beagle::History::trace() throws a Beagle::RunTimeException for an
 *  individual whose identifier is below the first one, so a trace of such an
 *  individual that keeps its identifier (a variation, for example) fails. The
 *  operator is therefore safe with a single deme only.
 *
 *  \par Register parameters
 *  The operator registers the same keys as MilestoneWriteOp, with the same
 *  defaults, so that both read the same values:
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ms.write.prefix` | String | `beagle` | Milestone file prefix; empty means no milestone, and no flush. |
 *  | `ms.write.interval` | UInt | 0 | Interval between milestones, in generations; 0 means only at the end of the run. |
 *  | `ms.write.perdeme` | Bool | 0 | Whether a milestone is written after each deme instead of after the last one. |
 *  | `ec.pop.size` | UIntArray | 100 | Deme sizes; only its size, the number of demes, is used. |
 *
 *  \par XML
 *  The element has no attribute: <tt>\<HistoryFlushOp/\></tt>, after
 *  <tt>\<MilestoneWriteOp/\></tt> in the main-loop set.
 *
 *  \sa Beagle::History, Beagle::EC::HistoryMarkOp, Beagle::EC::MilestoneWriteOp
 */
class HistoryFlushOp : public Beagle::Operator
{

public:

	//! HistoryFlushOp allocator type.
	typedef Beagle::AllocatorT<HistoryFlushOp, Beagle::Operator::Alloc> Alloc;
	//! HistoryFlushOp handle type.
	typedef Beagle::PointerT<HistoryFlushOp, Beagle::Operator::Handle> Handle;
	//! HistoryFlushOp bag type.
	typedef Beagle::ContainerT<HistoryFlushOp, Beagle::Operator::Bag> Bag;

	explicit HistoryFlushOp(std::string inName = "HistoryFlushOp");
	//! Destructor.
	virtual ~HistoryFlushOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);

private:

	Beagle::String::Handle    mMilestonePrefix;     //!< Prefix of the milestone file names (`ms.write.prefix`).
	Beagle::UInt::Handle      mWritingInterval;     //!< Milestone writing interval, in generations (`ms.write.interval`).
	Beagle::Bool::Handle      mPerDemeMilestone;    //!< Whether milestones are written after each deme (`ms.write.perdeme`).
	Beagle::UIntArray::Handle mPopSize;             //!< Deme sizes (`ec.pop.size`); its size is the number of demes.
};

}

}

#endif // Beagle_EC_HistoryFlushOp_hpp
