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
 *  \file   Beagle/EC/StatsCalculateOp.hpp
 *  \brief  Definition of the class StatsCalculateOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::StatsCalculateOp, the abstract base class of the operators
 *  that compute the statistics of the demes and of the vivarium.
 */

#ifndef Beagle_EC_StatsCalculateOp_hpp
#define Beagle_EC_StatsCalculateOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{


/*!
 *  \class StatsCalculateOp Beagle/EC/StatsCalculateOp.hpp "Beagle/EC/StatsCalculateOp.hpp"
 *  \brief Abstract base class of the operators that compute the statistics of each
 *    deme and of the vivarium.
 *  \ingroup EC
 *  \ingroup Op
 *  \ingroup FitStats
 *
 *  A statistics operator is placed in the bootstrap and main-loop sets, after the
 *  evaluation operator. A subclass implements calculateStatsDeme(), which knows
 *  the fitness type (Beagle::EC::StatsCalcFitnessSimpleOp for
 *  Beagle::EC::FitnessSimple, the default concept `StatsCalculateOp` of the EC
 *  package). StatsCalculateOp attaches the statistics to the deme, logs them, and
 *  combines the statistics of all the demes into those of the vivarium once the
 *  last deme of the generation has been processed. The termination operators and
 *  the milestones read these statistics; the evaluation counts they hold
 *  (`processed`, `total-processed`) are what Beagle::Evolver uses to rebuild the
 *  context's counters on a restart.
 *
 *  \par Algorithm
 *  operate(), on each deme:
 *  -# Creates the deme's Beagle::Stats member (concept `Stats`) if it has none.
 *  -# If the deme's statistics are not valid (an evaluation operator invalidates
 *     them when it evaluates an individual), calls calculateStatsDeme() and marks
 *     them valid; otherwise keeps them. Logs them at the stats level.
 *  -# Counts the demes processed in the current generation; when the count reaches
 *     the number of demes of `ec.pop.size`, computes the vivarium statistics with
 *     calculateStatsVivarium() and logs them.
 *
 *  calculateStatsVivarium() combines, for each measure, the deme statistics without
 *  going back to the individuals. A deme of \f$n_d\f$ individuals with mean
 *  \f$\bar{x}_d\f$ and standard deviation \f$s_d\f$ contributes
 *  \f[ S_d = n_d \bar{x}_d, \qquad Q_d = \frac{S_d^2}{n_d} + (n_d - 1)\, s_d^2 \f]
 *  (its sum and its sum of squares), and with \f$N = \sum_d n_d\f$:
 *  \f[ \bar{x} = \frac{\sum_d S_d}{N}, \qquad
 *      s = \sqrt{\frac{\max\left(\sum_d Q_d - N \bar{x}^2,\ 0\right)}{N - 1}} \f]
 *  that is, the mean and the sample standard deviation of the whole population. The
 *  clamp at 0 removes the small negative values that rounding gives when all values
 *  are equal (they printed `nan` before 4.0). The maximum and minimum are the
 *  extremes of the demes' maxima and minima, starting from those of the first
 *  deme, even when it is empty (its statistics then hold zeros). Empty demes add
 *  nothing to the sums; a population of 0 gives zeros, of 1 a deviation of 0.
 *  Every deme must have statistics with the same measures, in the same order, as
 *  the first one. The vivarium statistics also carry the
 *  items `processed` and `total-processed`, the evaluation counts of the context.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.pop.size` | UIntArray | 100 | Size of each deme; its number of values is the number of demes. |
 *  The key is shared with the evolver and other operators; this operator only
 *  reads its number of values.
 *
 *  \par Threading and life cycle
 *  The count of processed demes is kept in the operator, not in a milestone. It
 *  restarts at the first deme of each new generation that the operator sees; in a
 *  run restarted from a milestone written within a generation, that deme is not
 *  the first of the vivarium, and the count starts at its index, since the demes
 *  before it had their statistics computed before the milestone was written. The
 *  operator runs in the evolver's thread.
 *
 *  \sa Beagle::EC::StatsCalcFitnessSimpleOp, Beagle::Stats, Beagle::EvaluationOp
 */
class StatsCalculateOp : public Beagle::Operator
{

public:

	//! StatsCalculateOp allocator type
	typedef Beagle::AbstractAllocT<StatsCalculateOp, Beagle::Operator::Alloc> Alloc;
	//! StatsCalculateOp handle type.
	typedef Beagle::PointerT<StatsCalculateOp, Beagle::Operator::Handle> Handle;
	//! StatsCalculateOp bag type.
	typedef Beagle::ContainerT<StatsCalculateOp, Beagle::Operator::Bag> Bag;

	explicit StatsCalculateOp(std::string inName = "StatsCalculateOp");
	//! Destructor.
	virtual ~StatsCalculateOp()
	{ }

	/*!
	 *  \brief Computes the statistics of a deme.
	 *  \param outStats Statistics written: cleared, then filled with the generation
	 *    values (deme name, generation, size), the measures and the items.
	 *  \param ioDeme Deme whose individuals are measured.
	 *  \param ioContext Context of the evolution; its deme index, generation and
	 *    evaluation counts are read.
	 *
	 *  Implemented for each fitness type. operate() marks the result valid.
	 */
	virtual void calculateStatsDeme(Beagle::Stats&   outStats,
	                                Beagle::Deme&    ioDeme,
	                                Beagle::Context& ioContext) const = 0;

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);
	virtual void calculateStatsVivarium(Beagle::Stats&    outStats,
	                                    Beagle::Vivarium& ioVivarium,
	                                    Beagle::Context&  ioContext) const;

protected:

	Beagle::UIntArray::Handle mPopSize;              //!< Deme sizes (`ec.pop.size`); only the number of demes is used.
	unsigned int              mNbDemesCalculated;    //!< Number of demes processed in generation mGenerationCalculated.
	unsigned int              mGenerationCalculated; //!< Generation being counted; the largest unsigned value before the first deme.
};

}

}

#endif // Beagle_EC_StatsCalculateOp_hpp
