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
 *  \file   Beagle/EMO/StatsCalcFitnessMultiObjOp.hpp
 *  \brief  Definition of the class StatsCalcFitnessMultiObjOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EMO::StatsCalcFitnessMultiObjOp, the statistics operator for
 *  multi-objective fitnesses.
 */

#ifndef Beagle_EMO_StatsCalcFitnessMultiObjOp_hpp
#define Beagle_EMO_StatsCalcFitnessMultiObjOp_hpp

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
namespace EMO
{


/*!
 *  \class StatsCalcFitnessMultiObjOp Beagle/EMO/StatsCalcFitnessMultiObjOp.hpp "Beagle/EMO/StatsCalcFitnessMultiObjOp.hpp"
 *  \brief Statistics operator for multi-objective fitnesses: mean, deviation,
 *    maximum and minimum of each objective.
 *  \ingroup MultiObj
 *  \ingroup Op
 *  \ingroup FitStats
 *
 *  StatsCalcFitnessMultiObjOp is the `StatsCalculateOp` concept of the EMO
 *  library (Beagle::EMO::PackageMultiObj). It implements calculateStatsDeme();
 *  Beagle::EC::StatsCalculateOp calls it for each deme and combines the deme
 *  statistics into the vivarium's. It reads the fitnesses only through
 *  Beagle::Fitness::getNumberOfObjectives() and Beagle::Fitness::getObjective(),
 *  so it works with any fitness that implements them, not only
 *  Beagle::EMO::FitnessMultiObj.
 *
 *  \par Measures
 *  For a deme of \f$n\f$ individuals and each objective \f$j\f$ (from 0), one
 *  measure `objective<j>` holds, over the values \f$x_i\f$ of the objective:
 *  - the mean \f$\bar{x} = \frac{1}{n}\sum_i x_i\f$;
 *  - the sample standard deviation
 *    \f$\sqrt{\max\left(0, \frac{\sum_i x_i^2 - (\sum_i x_i)^2/n}{n-1}\right)}\f$,
 *    computed in one pass (the \f$\max\f$ absorbs a slightly negative result of
 *    rounding), and 0 when \f$n = 1\f$;
 *  - the maximum and the minimum.
 *
 *  \par
 *  The deme statistics also carry the items `processed` and `total-processed`,
 *  the context's counts Beagle::Context::getProcessedDeme() and
 *  Beagle::Context::getTotalProcessedDeme(). An empty deme gives statistics with
 *  a population size of 0 and no measure. The number of objectives is
 *  read from the first individual; every individual must have a valid fitness
 *  with that many objectives (Beagle::Fitness::getObjective() throws on an
 *  invalid fitness; the number is checked by an assertion in Debug builds).
 *
 *  \par Threading
 *  With OpenMP (`BEAGLE_OMP_MODE` STATIC or DYNAMIC) the loop over the
 *  individuals of the deme is split in the fixed blocks a static schedule would
 *  give the threads (omp_get_max_threads() of them,
 *  Beagle::ParallelLoop::getStaticBlock()); the calling thread sums the blocks
 *  one after the other (since 4.1.0, without a parallel region) and adds the
 *  partial sums in block order. The statistics are thus the same in every run
 *  with the same number of threads, but may differ in their last digits from a
 *  run with another number of threads or without OpenMP.
 *
 *  \sa Beagle::EC::StatsCalculateOp, Beagle::Stats, Beagle::Measure
 */
class StatsCalcFitnessMultiObjOp : public EC::StatsCalculateOp
{

public:

	//! StatsCalcFitnessMultiObjOp allocator type.
	typedef AllocatorT<StatsCalcFitnessMultiObjOp, Beagle::EC::StatsCalculateOp::Alloc> Alloc;
	//! StatsCalcFitnessMultiObjOp handle type.
	typedef PointerT<StatsCalcFitnessMultiObjOp, Beagle::EC::StatsCalculateOp::Handle> Handle;
	//! StatsCalcFitnessMultiObjOp bag type.
	typedef ContainerT<StatsCalcFitnessMultiObjOp, Beagle::EC::StatsCalculateOp::Bag> Bag;

	explicit StatsCalcFitnessMultiObjOp(std::string inName = "StatsCalcFitnessMultiObjOp");
	//! Destructor.
	virtual ~StatsCalcFitnessMultiObjOp()
	{ }

	virtual void calculateStatsDeme(Stats& outStats, Deme& ioDeme, Context& ioContext) const;
};

}
}

#endif // Beagle_EMO_StatsCalcFitnessMultiObjOp_hpp
