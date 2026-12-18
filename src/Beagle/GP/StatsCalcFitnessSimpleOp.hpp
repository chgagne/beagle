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
 *  \file   Beagle/GP/StatsCalcFitnessSimpleOp.hpp
 *  \brief  Definition of the class GP::StatsCalcFitnessSimpleOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::StatsCalcFitnessSimpleOp, the statistics of a GP deme with a
 *  single fitness value, with tree depth and size.
 */

#ifndef Beagle_GP_StatsCalcFitnessSimpleOp_hpp
#define Beagle_GP_StatsCalcFitnessSimpleOp_hpp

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
#include "Beagle/EC/StatsCalcFitnessSimpleOp.hpp"

namespace Beagle
{
namespace GP
{

/*!
 *  \class StatsCalcFitnessSimpleOp Beagle/GP/StatsCalcFitnessSimpleOp.hpp "Beagle/GP/StatsCalcFitnessSimpleOp.hpp"
 *  \brief Statistics of a GP deme whose individuals have a single fitness value: the
 *    fitness, the tree depth and the tree size.
 *  \ingroup GPF
 *  \ingroup GPOp
 *
 *  The default concept `StatsCalculateOp` of the GP package
 *  (Beagle::GP::PackageBase), named in the configurations of the GP examples. It replaces
 *  calculateStatsDeme() of Beagle::EC::StatsCalcFitnessSimpleOp to add two measures
 *  of the programs; the rest (when it runs, the vivarium statistics) is done by
 *  Beagle::EC::StatsCalculateOp.
 *
 *  \par Algorithm
 *  One pass over the deme computes three measures, each with its mean, sample
 *  standard deviation, maximum and minimum:
 *  | Measure | Value per individual |
 *  |---|---|
 *  | `fitness` | Beagle::EC::FitnessSimple::getValue() |
 *  | `treedepth` | Depth of the deepest tree of the individual (Beagle::GP::Individual::getMaxTreeDepth(); depth counts from 1) |
 *  | `treesize` | Number of nodes of all the trees of the individual (Beagle::GP::Individual::getTotalNodes()) |
 *  For each measure, with \f$x_i\f$ the values of the \e n individuals,
 *  \f[ \bar{x} = \frac{1}{n}\sum_i x_i, \qquad
 *      s = \sqrt{\max\left(\frac{\sum_i x_i^2 - (\sum_i x_i)^2 / n}{n - 1},\ 0\right)} \f]
 *  The fitness is accumulated in double precision; the depth and size statistics
 *  are rounded to float. A deme of one individual has deviations of 0; an empty
 *  deme gives measures of zeros. The items `processed` and `total-processed` hold
 *  the deme's evaluation counts. Every individual must be a Beagle::GP::Individual
 *  with a non-NULL fitness of class Beagle::EC::FitnessSimple or a subclass; this is
 *  not checked, and the validity of the fitness is not tested.
 *
 *  \par XML
 *  \code{.xml}
 *  <GP-StatsCalcFitnessSimpleOp/>
 *  \endcode
 *
 *  \par Threading
 *  Unlike its EC base, the pass over the deme runs in one thread, so the results do
 *  not depend on the number of threads.
 *
 *  \sa Beagle::EC::StatsCalcFitnessSimpleOp, Beagle::GP::StatsCalcFitnessKozaOp
 */
class StatsCalcFitnessSimpleOp : public Beagle::EC::StatsCalcFitnessSimpleOp
{

public:

	//! StatsCalcFitnessSimpleOp allocator type
	typedef AllocatorT<StatsCalcFitnessSimpleOp, Beagle::EC::StatsCalcFitnessSimpleOp::Alloc>
		Alloc;
	//! StatsCalcFitnessSimpleOp handle type.
	typedef PointerT<StatsCalcFitnessSimpleOp, Beagle::EC::StatsCalcFitnessSimpleOp::Handle>
		Handle;
	//! StatsCalcFitnessSimpleOp bag type.
	typedef ContainerT<StatsCalcFitnessSimpleOp, Beagle::EC::StatsCalcFitnessSimpleOp::Bag>
		Bag;

	explicit StatsCalcFitnessSimpleOp(std::string inName = "GP-StatsCalcFitnessSimpleOp");
	//! Destructor.
	virtual ~StatsCalcFitnessSimpleOp()
	{ }

	virtual void calculateStatsDeme(Beagle::Stats&   outStats,
	                                Beagle::Deme&    ioDeme,
	                                Beagle::Context& ioContext) const;
};

}
}

#endif // Beagle_GP_StatsCalcFitnessSimpleOp_hpp
