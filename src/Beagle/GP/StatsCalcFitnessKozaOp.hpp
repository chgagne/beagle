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
 *  \file   Beagle/GP/StatsCalcFitnessKozaOp.hpp
 *  \brief  Definition of the class StatsCalcFitnessKozaOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::StatsCalcFitnessKozaOp, the statistics of a GP deme whose
 *  individuals have a Koza fitness.
 */

#ifndef Beagle_GP_StatsCalcFitnessKozaOp_hpp
#define Beagle_GP_StatsCalcFitnessKozaOp_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/Operator.hpp"
#include "Beagle/Core/Stats.hpp"
#include "Beagle/Core/Vivarium.hpp"
#include "Beagle/Core/Context.hpp"
#include "Beagle/EC/StatsCalculateOp.hpp"

namespace Beagle
{

namespace GP
{

/*!
 *  \class StatsCalcFitnessKozaOp Beagle/GP/StatsCalcFitnessKozaOp.hpp "Beagle/GP/StatsCalcFitnessKozaOp.hpp"
 *  \brief Statistics of a GP deme whose individuals have a Koza fitness: the four
 *    fitness measures, the hits, the tree depth and the tree size.
 *  \ingroup GPF
 *  \ingroup GPOp
 *  \ingroup GPFit
 *
 *  The statistics operator to use with Beagle::GP::FitnessKoza, in place of the
 *  default Beagle::GP::StatsCalcFitnessSimpleOp: set the concept `StatsCalculateOp`
 *  to `GP-StatsCalcFitnessKozaOp`, or name the operator in the bootstrap and
 *  main-loop sets. No shipped example uses it. It implements calculateStatsDeme();
 *  the rest is done by Beagle::EC::StatsCalculateOp.
 *
 *  \par Algorithm
 *  One pass over the deme computes seven measures, each with its mean, sample
 *  standard deviation, maximum and minimum:
 *  | Measure | Value per individual |
 *  |---|---|
 *  | `normalized` | Normalized fitness, the value used by selection |
 *  | `adjusted` | Adjusted fitness |
 *  | `standardized` | Standardized fitness |
 *  | `raw` | Raw fitness |
 *  | `hits` | Number of hits |
 *  | `treedepth` | Depth of the deepest tree (Beagle::GP::Individual::getMaxTreeDepth()) |
 *  | `treesize` | Number of nodes of all the trees (Beagle::GP::Individual::getTotalNodes()) |
 *  The mean and the deviation are computed as in Beagle::GP::StatsCalcFitnessSimpleOp,
 *  from sums in double precision, then rounded to float. The maximum and minimum
 *  differ for the fitness measures: the `max` of the five measures `normalized` to
 *  `hits` are the values of one individual, the first one with the highest
 *  normalized fitness, and their `min` those of the first one with the lowest. Since
 *  a higher normalized fitness means a lower standardized fitness, the `max` of
 *  `standardized` is usually its smallest value. The `max` and `min` of `treedepth`
 *  and `treesize` are the extremes over the deme. A deme of one individual has
 *  deviations of 0; an empty deme gives measures of zeros. Every individual must
 *  be a Beagle::GP::Individual with a non-NULL Beagle::GP::FitnessKoza; this is not
 *  checked.
 *
 *  \par XML
 *  \code{.xml}
 *  <GP-StatsCalcFitnessKozaOp/>
 *  \endcode
 *
 *  \par Threading
 *  The pass over the deme runs in one thread.
 *
 *  \sa Beagle::GP::FitnessKoza, Beagle::GP::StatsCalcFitnessSimpleOp,
 *      Beagle::GP::TermMaxHitsOp
 */
class StatsCalcFitnessKozaOp : public EC::StatsCalculateOp
{

public:

	//! StatsCalcFitnessKozaOp allocator type
	typedef AllocatorT<StatsCalcFitnessKozaOp, EC::StatsCalculateOp::Alloc>
		Alloc;
	//! StatsCalcFitnessKozaOp handle type.
	typedef PointerT<StatsCalcFitnessKozaOp, EC::StatsCalculateOp::Handle>
		Handle;
	//! StatsCalcFitnessKozaOp bag type.
	typedef ContainerT<StatsCalcFitnessKozaOp, EC::StatsCalculateOp::Bag>
		Bag;

	explicit StatsCalcFitnessKozaOp(std::string inName = "GP-StatsCalcFitnessKozaOp");
	//! Destructor.
	virtual ~StatsCalcFitnessKozaOp()
	{ }

	virtual void calculateStatsDeme(Beagle::Stats&   outStats,
	                                Beagle::Deme&    ioDeme,
	                                Beagle::Context& ioContext) const;
};

}

}

#endif // Beagle_GP_StatsCalcFitnessKozaOp_hpp
