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
 *  \file   Beagle/Core/Fitness.hpp
 *  \brief  Definition of the class Fitness.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Fitness, the abstract base of the fitness values of
 *  individuals, and defines the documentation group FitStats.
 */

/*!
 *  \defgroup FitStats Fitness and Statistics
 *  \ingroup Core
 *  \brief The fitness of individuals, how it is computed, and the statistics
 *    computed from it.
 *
 *  Every individual holds a handle to a fitness object, an instance of a
 *  subclass of Beagle::Fitness. The fitness is computed by the evaluation
 *  operator of the problem, a subclass of Beagle::EvaluationOp whose
 *  evaluate() returns a new fitness object; the evaluation operator then marks
 *  it valid. A fitness also has a validity flag: a variation operator that
 *  changes an individual marks its fitness invalid, and the next evaluation
 *  operator evaluates exactly the individuals whose fitness is invalid or
 *  missing.
 *
 *  Individuals are compared through their fitness: Beagle::Individual::isLess()
 *  calls the fitness's isLess(), and "less" means **worse**. Selection,
 *  replacement and the halls-of-fame keep the individuals that are not less
 *  than the others, so a fitness class defines the direction of the
 *  optimization in its isLess(). The shipped fitness classes are:
 *  | Class | Value | Better is |
 *  |---|---|---|
 *  | Beagle::EC::FitnessSimple | one double | larger |
 *  | Beagle::EC::FitnessSimpleMin | one double | smaller |
 *  | Beagle::GP::FitnessKoza | normalized fitness, with adjusted, standardized and raw fitness and hits as indications | larger normalized fitness |
 *  | Beagle::EMO::FitnessMultiObj | vector of objectives | larger; isLess() compares lexicographically, isDominated() tests Pareto dominance |
 *  | Beagle::EMO::FitnessMultiObjMin | vector of objectives | smaller, same comparisons reversed |
 *  The fitness type of a run is the factory's `Fitness` concept; it is used
 *  when an individual is read without a fitness `type` attribute.
 *
 *  At the end of each generation a statistics operator (a subclass of
 *  Beagle::EC::StatsCalculateOp) summarizes the fitnesses of each deme, then of
 *  the vivarium, into a Beagle::Stats member: one Beagle::Measure (average,
 *  standard deviation, maximum, minimum) per measured quantity, plus named
 *  items such as the number of evaluations of the generation (`processed`)
 *  and of the run (`total-processed`). Termination operators and the logs read
 *  these statistics.
 */


#ifndef Beagle_Core_Fitness_hpp
#define Beagle_Core_Fitness_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Stats.hpp"


namespace Beagle
{

// Forward declaration.
class Deme;
class Context;

/*!
 *  \class Fitness Beagle/Core/Fitness.hpp "Beagle/Core/Fitness.hpp"
 *  \brief Abstract base of the fitness values of individuals: a validity flag
 *    and the interface used to compare fitnesses.
 *  \ingroup Core
 *  \ingroup FitStats
 *
 *  A Fitness is a Beagle::Member named `Fitness`; its individual holds it in a
 *  handle of its own (Beagle::Individual::getFitness()), not in its member map.
 *  The base class holds only the validity flag (see the \ref FitStats group for its
 *  role); subclasses hold the values and define:
 *  - isLess() and isEqual() (from Beagle::Object), the order used by every
 *    selection and replacement, "less" meaning worse;
 *  - writeContent() and read(), the value's XML;
 *  - copy() and getType(), required of a Member;
 *  - for multiobjective algorithms, getNumberOfObjectives(), getObjective(),
 *    isDominated() and getDistance(), which in this base class throw
 *    Beagle::InternalException.
 *
 *  \par XML
 *  A fitness is written as a `<Fitness>` element with the attributes `type`
 *  (its type name in the factory) and `valid` (`yes` or `no`); the value,
 *  written by writeContent(), is present only when the fitness is valid:
 *  \code{.xml}
 *  <Fitness type="FitnessSimple" valid="yes">36</Fitness>
 *  <Fitness type="FitnessSimple" valid="no"/>
 *  \endcode
 *  The base class's read() reads only the flag: `valid="yes"` makes the
 *  fitness valid and any other value, or no attribute, invalid. Subclasses
 *  override read() to read the value too, with their own rule for the
 *  attribute (Beagle::EC::FitnessSimple takes a missing `valid` as valid).
 *
 *  \sa Beagle::EvaluationOp, Beagle::Individual, Beagle::Stats
 */
class Fitness : public Member
{

public:

	//! Fitness allocator type.
	typedef AbstractAllocT<Fitness, Member::Alloc> Alloc;
	//! Fitness handle type.
	typedef PointerT<Fitness, Member::Handle> Handle;
	//! Fitness bag type.
	typedef ContainerT<Fitness, Member::Bag> Bag;

	explicit Fitness(bool inValid = false);
	//! Destructor.
	virtual ~Fitness()
	{ }

	virtual double             getDistance(const Fitness& inRightFitness) const;
	virtual const std::string& getName() const;
	virtual unsigned int       getNumberOfObjectives() const;
	virtual double             getObjective(unsigned int inObjIndex) const;
	virtual bool               isDominated(const Fitness& inRightFitness) const;
	virtual void               read(Beagle::XML::ConstIterator inIter);
	virtual void               readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext);
	virtual void               write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns whether the fitness is valid, that is up to date with its
	 *    individual.
	 *  \return True if the fitness is valid.
	 */
	inline bool isValid() const
	{
		Beagle_StackTraceBeginM();
		return mValid;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Marks the fitness invalid, so that the next evaluation operator
	 *    evaluates the individual again.
	 */
	inline void setInvalid()
	{
		Beagle_StackTraceBeginM();
		mValid = false;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Marks the fitness valid; called by the evaluation operator after
	 *    evaluate().
	 */
	inline void setValid()
	{
		Beagle_StackTraceBeginM();
		mValid = true;
		Beagle_StackTraceEndM();
	}

private:

	bool mValid;  //!< True if the fitness is valid.
};

}

#endif // Beagle_Core_Fitness_hpp
