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
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle/EMO/ParetoFrontCalculateOp.hpp
 *  \brief  Definition of the class ParetoFrontCalculateOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EMO::ParetoFrontCalculateOp, the operator that replaces the
 *  halls-of-fame by the Pareto fronts of the demes before a milestone.
 */

#ifndef Beagle_EMO_ParetoFrontCalculateOp_hpp
#define Beagle_EMO_ParetoFrontCalculateOp_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/Operator.hpp"
#include "Beagle/Core/UInt.hpp"
#include "Beagle/Core/String.hpp"
#include "Beagle/Core/Bool.hpp"
#include "Beagle/Core/UInt.hpp"
#include "Beagle/Core/Vivarium.hpp"
#include "Beagle/Core/Context.hpp"

namespace Beagle
{
namespace EMO
{

/*!
 *  \class ParetoFrontCalculateOp Beagle/EMO/ParetoFrontCalculateOp.hpp "Beagle/EMO/ParetoFrontCalculateOp.hpp"
 *  \brief Replaces the halls-of-fame by the current Pareto fronts when a milestone
 *    is due.
 *  \ingroup MultiObj
 *  \ingroup Op
 *
 *  ParetoFrontCalculateOp computes the Pareto front of each deme, and of the
 *  whole vivarium, from the individuals present at that moment, and stores them
 *  as the halls-of-fame (Beagle::EMO::ParetoFrontHOF) of the demes and of the
 *  vivarium, replacing any previous one. It is an alternative to updating a
 *  ParetoFrontHOF at each evaluation: the front is that of the current
 *  population, not of every individual seen during the run. Place it just before
 *  Beagle::EC::MilestoneWriteOp, after the termination operators, so that the
 *  milestone holds the fronts:
 *  \code{.xml}
 *  <TermMaxGenOp/>
 *  <ParetoFrontCalculateOp/>
 *  <MilestoneWriteOp/>
 *  \endcode
 *
 *  \par Algorithm
 *  operate() does nothing unless Beagle::EC::MilestoneWriteOp would write a
 *  milestone at this point, by the same test on the same parameters:
 *  `ms.write.prefix` is not empty, and either the evolution is stopping
 *  (the context's continue flag is false, set by a termination operator), or
 *  `ms.write.interval` is not 0 and divides the generation number and, unless
 *  `ms.write.perdeme` is true, the current deme is the last one (its index is
 *  the number of entries of `ec.pop.size` minus 1). When it runs, it
 *  -# for each deme, offers the deme's individuals to a new ParetoFrontHOF
 *     (Beagle::EMO::ParetoFrontHOF::updateWithDeme()) and replaces the deme's
 *     `HallOfFame` member by it;
 *  -# offers the individuals of all the demes, in order, to another new
 *     ParetoFrontHOF and replaces the vivarium's `HallOfFame` member by it.
 *
 *  The deme index and deme handle of the context are set to each deme in turn,
 *  so that the entries record their deme, and are restored at the end.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ms.write.prefix` | String | `beagle` | Milestone file prefix; empty disables the operator. |
 *  | `ms.write.interval` | UInt | 0 | Milestone interval in generations; 0 means at the end only. |
 *  | `ms.write.perdeme` | Bool | 0 | Whether milestones are written after each deme. |
 *  | `ec.pop.size` | UIntArray | 100 | Deme sizes; only the number of entries is used. |
 *  All four are shared with Beagle::EC::MilestoneWriteOp, which registers them
 *  with the same defaults.
 *
 *  \par Threading and life cycle
 *  operate() runs on one thread, once per deme and generation like the other
 *  main-loop operators, and computes all the fronts when it runs. The
 *  halls-of-fame it builds are not updated afterwards, unless `ec.hof.demesize`
 *  or `ec.hof.vivasize` is greater than 0, in which case the evaluation operator
 *  goes on updating them.
 *
 *  \sa Beagle::EMO::ParetoFrontHOF, Beagle::EC::MilestoneWriteOp
 */
class ParetoFrontCalculateOp : public Operator
{

public:

	//! ParetoFrontCalculateOp allocator type
	typedef AllocatorT<ParetoFrontCalculateOp, Operator::Alloc>
		Alloc;
	//! ParetoFrontCalculateOp handle type.
	typedef PointerT<ParetoFrontCalculateOp, Operator::Handle>
		Handle;
	//! ParetoFrontCalculateOp bag type.
	typedef ContainerT<ParetoFrontCalculateOp, Operator::Bag>
		Bag;

	explicit ParetoFrontCalculateOp(std::string inName = "ParetoFrontCalculateOp");
	//! Destructor.
	virtual ~ParetoFrontCalculateOp()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual void operate(Deme& ioDeme, Context& ioContext);

private:
	String::Handle    mMilestonePrefix;     //!< Milestone file prefix (`ms.write.prefix`).
	UInt::Handle      mWritingInterval;     //!< Milestone interval in generations (`ms.write.interval`).
	Bool::Handle      mPerDemeMilestone;    //!< Whether milestones are written per deme (`ms.write.perdeme`).
	UIntArray::Handle mPopSize;             //!< Deme sizes (`ec.pop.size`).
};

}
}

#endif // Beagle_EMO_ParetoFrontCalculateOp_hpp
