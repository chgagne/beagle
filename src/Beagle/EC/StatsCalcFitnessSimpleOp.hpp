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
 *  \file   Beagle/EC/StatsCalcFitnessSimpleOp.hpp
 *  \brief  Definition of the class StatsCalcFitnessSimpleOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::StatsCalcFitnessSimpleOp, the statistics operator for a
 *  single fitness value.
 */

#ifndef Beagle_EC_StatsCalcFitnessSimpleOp_hpp
#define Beagle_EC_StatsCalcFitnessSimpleOp_hpp

#include "Beagle/Core.hpp"
#include "Beagle/EC/StatsCalculateOp.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class StatsCalcFitnessSimpleOp Beagle/EC/StatsCalcFitnessSimpleOp.hpp "Beagle/EC/StatsCalcFitnessSimpleOp.hpp"
 *  \brief Statistics of a deme whose individuals have a single fitness value
 *    (Beagle::EC::FitnessSimple).
 *  \ingroup EC
 *  \ingroup Op
 *  \ingroup FitStats
 *
 *  The default concept `StatsCalculateOp` of the EC package. It computes one
 *  measure, `fitness`, over the values returned by
 *  Beagle::EC::FitnessSimple::getValue(): mean, sample standard deviation,
 *  maximum and minimum, plus the items `processed` and `total-processed`, the
 *  deme's evaluation counts. The rest (when it runs, the vivarium statistics) is
 *  done by Beagle::EC::StatsCalculateOp.
 *
 *  \par Algorithm
 *  One pass over the deme accumulates \f$\sum f_i\f$ and \f$\sum f_i^2\f$, then
 *  \f[ \bar{f} = \frac{1}{n}\sum_i f_i, \qquad
 *      s = \sqrt{\max\left(\frac{\sum_i f_i^2 - (\sum_i f_i)^2 / n}{n - 1},\ 0\right)} \f]
 *  The clamp at 0 removes the small negative variance that rounding gives when all
 *  the values are equal. A deme of one individual has a deviation of 0; an empty
 *  deme gives a measure of zeros. The raw value is used whatever the direction of
 *  the fitness: with Beagle::EC::FitnessSimpleMin, `max` is the worst value. Every
 *  individual must have a non-NULL fitness of class Beagle::EC::FitnessSimple or a
 *  subclass (checked: a Beagle::RunTimeException is thrown otherwise); its
 *  validity is not tested, so the operator runs after an evaluation operator.
 *
 *  \par XML
 *  \code{.xml}
 *  <StatsCalcFitnessSimpleOp/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  Under OpenMP (`BEAGLE_OMP_MODE` STATIC or DYNAMIC) the pass over the deme is
 *  split in the fixed blocks a static schedule would give the threads
 *  (omp_get_max_threads() of them, Beagle::ParallelLoop::getStaticBlock()); the
 *  calling thread sums the blocks one after the other (since 4.1.0, without a
 *  parallel region) and adds the partial sums in block order. The statistics
 *  are thus the same in every run with the same number of threads, but the last
 *  digits of the mean and deviation can differ from a run with another number
 *  of threads or without OpenMP, since the additions are grouped differently.
 *
 *  \sa Beagle::EC::StatsCalculateOp, Beagle::EC::FitnessSimple
 */
class StatsCalcFitnessSimpleOp : public Beagle::EC::StatsCalculateOp
{

public:

	//! StatsCalcFitnessSimpleOp allocator type
	typedef Beagle::AllocatorT<StatsCalcFitnessSimpleOp, Beagle::EC::StatsCalculateOp::Alloc> Alloc;
	//! StatsCalcFitnessSimpleOp handle type.
	typedef Beagle::PointerT<StatsCalcFitnessSimpleOp, Beagle::EC::StatsCalculateOp::Handle> Handle;
	//! StatsCalcFitnessSimpleOp bag type.
	typedef Beagle::ContainerT<StatsCalcFitnessSimpleOp, Beagle::EC::StatsCalculateOp::Bag> Bag;

	explicit StatsCalcFitnessSimpleOp(std::string inName = "StatsCalcFitnessSimpleOp");
	//! Destructor.
	virtual ~StatsCalcFitnessSimpleOp()
	{ }

	virtual void calculateStatsDeme(Beagle::Stats& outStats, Beagle::Deme& ioDeme, Beagle::Context& ioContext) const;
};

}

}

#endif // Beagle_EC_StatsCalcFitnessSimpleOp_hpp
