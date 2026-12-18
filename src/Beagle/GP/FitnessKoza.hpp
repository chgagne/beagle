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
 *  \file   Beagle/GP/FitnessKoza.hpp
 *  \brief  Definition of the class GP::FitnessKoza.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::FitnessKoza, the fitness with Koza's four measures and
 *  hits, and defines the GPFit group.
 */

/*!
 *  \defgroup GPFit GP Fitness
 *  \ingroup GPF
 *  \brief The fitness measures of Koza's genetic programming and the operators
 *    that use them.
 *
 *  Most GP applications of the library use a single fitness value
 *  (Beagle::EC::FitnessSimple, maximized) and need nothing from this group.
 *  Beagle::GP::FitnessKoza adds the measures Koza (1992) reports for a program:
 *  raw, standardized, adjusted and normalized fitness, and the number of hits,
 *  the fitness cases solved within a tolerance. Selection uses only the
 *  normalized fitness; the other measures are carried along for statistics
 *  (Beagle::GP::StatsCalcFitnessKozaOp) and for the stopping criterion on hits
 *  (Beagle::GP::TermMaxHitsOp, parameter `gp.term.maxhits`), which requires every
 *  individual of the deme to have a Koza fitness.
 */

#ifndef Beagle_GP_FitnessKoza_hpp
#define Beagle_GP_FitnessKoza_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Stats.hpp"
#include "Beagle/EC/FitnessSimple.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class FitnessKoza Beagle/GP/FitnessKoza.hpp "Beagle/GP/FitnessKoza.hpp"
 *  \brief Koza's fitness: normalized, adjusted, standardized and raw fitness, and
 *    the number of hits.
 *  \ingroup GPF
 *  \ingroup GPFit
 *
 *  Koza (1992, Genetic Programming) describes a program by four
 *  related measures, which an evaluation operator computes and passes to the
 *  constructor or to setFitness():
 *  - the **raw fitness** \f$r\f$, in the natural terms of the problem (for
 *    example the sum of absolute errors over the fitness cases, or food eaten);
 *  - the **standardized fitness** \f$s \geq 0\f$, where lower is better and 0 is
 *    best (\f$s = r\f$ when lower raw fitness is better, \f$s = r_{max} - r\f$
 *    otherwise);
 *  - the **adjusted fitness** \f$a = 1 / (1 + s)\f$, in (0, 1], greater is
 *    better;
 *  - the **normalized fitness** \f$n = a / \sum_j a_j\f$ over the population, in
 *    [0, 1], summing to 1;
 *
 *  and the **hits**, the number of fitness cases the program solves (exactly or
 *  within a tolerance). The class computes none of these: it stores the values
 *  given, as floats. In particular it does not check that they are consistent,
 *  and since evaluate() sees one individual at a time, an evaluation operator
 *  that wants Koza's population-relative normalized fitness must compute it
 *  itself.
 *
 *  The normalized fitness is the value of the underlying
 *  Beagle::EC::FitnessSimple: it is the only measure that selection, the hall of
 *  fame and Beagle::EC::FitnessSimple::isLess() (greater is better) use. The
 *  others are read by Beagle::GP::StatsCalcFitnessKozaOp and the hits by
 *  Beagle::GP::TermMaxHitsOp.
 *
 *  \par XML
 *  The type is `GP-FitnessKoza` (factory name `Beagle::GP::FitnessKoza`). A valid
 *  fitness is written with each measure at full precision:
 *  \code{.xml}
 *  <Fitness type="GP-FitnessKoza" valid="yes">
 *    <Normalized>0.25</Normalized><Adjusted>0.5</Adjusted>
 *    <Standardized>1</Standardized><Raw>1</Raw><Hits>12</Hits>
 *  </Fitness>
 *  \endcode
 *  An invalid one is `<Fitness type="GP-FitnessKoza" valid="no"/>`. See read()
 *  for what is accepted on reading.
 *
 *  \sa Beagle::EC::FitnessSimple, Beagle::GP::StatsCalcFitnessKozaOp,
 *      Beagle::GP::TermMaxHitsOp
 */
class FitnessKoza : public EC::FitnessSimple
{

public:

	//! GP::FitnessKoza allocator type.
	typedef AllocatorT<FitnessKoza, EC::FitnessSimple::Alloc>
		Alloc;
	//! GP::FitnessKoza handle type.
	typedef PointerT<FitnessKoza, EC::FitnessSimple::Handle>
		Handle;
	//! GP::FitnessKoza bag type.
	typedef ContainerT<FitnessKoza, EC::FitnessSimple::Bag>
		Bag;

	FitnessKoza();
	explicit FitnessKoza(float        inNormalizedFitness,
	                     float        inAdjustedFitness,
	                     float        inStandardizedFitness,
	                     float        inRawFitness,
	                     unsigned int inHits);

	virtual void               copy(const Beagle::Member& inOriginal, Beagle::System& ioSystem);
	virtual const std::string& getType() const;
	virtual void               read(Beagle::XML::ConstIterator inIter);
	virtual void               setFitness(float        inNormalizedFitness,
	                                      float        inAdjustedFitness,
	                                      float        inStandardizedFitness,
	                                      float        inRawFitness,
	                                      unsigned int inHits);
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the normalized fitness, the value used by selection.
	 *  \return Normalized fitness, as a float.
	 */
	inline float getNormalizedFitness() const
	{
		Beagle_StackTraceBeginM();
		return mValue;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the adjusted fitness.
	 *  \return Adjusted fitness, as a float.
	 */
	inline float getAdjustedFitness() const
	{
		Beagle_StackTraceBeginM();
		return mAdjustedFitness;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the standardized fitness.
	 *  \return Standardized fitness, as a float.
	 */
	inline float getStandardizedFitness() const
	{
		Beagle_StackTraceBeginM();
		return mStandardizedFitness;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the raw fitness.
	 *  \return Raw fitness, as a float.
	 */
	inline float getRawFitness() const
	{
		Beagle_StackTraceBeginM();
		return mRawFitness;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the number of hits.
	 *  \return Number of fitness cases solved, as given by the evaluation.
	 */
	inline unsigned int getHits() const
	{
		Beagle_StackTraceBeginM();
		return mHits;
		Beagle_StackTraceEndM();
	}

private:

	float        mAdjustedFitness;      //!< Adjusted fitness measure.
	float        mStandardizedFitness;  //!< Standardized fitness measure.
	float        mRawFitness;           //!< Raw fitness measure.
	unsigned int mHits;                 //!< Number of hits.
};

}
}

#endif // Beagle_GP_FitnessKoza_hpp
