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
 *  \file   Beagle/EC/FitnessSimple.hpp
 *  \brief  Definition of the class Beagle::EC::FitnessSimple.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::FitnessSimple, a fitness made of one value to maximize.
 */

#ifndef Beagle_EC_FitnessSimple_hpp
#define Beagle_EC_FitnessSimple_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class FitnessSimple Beagle/EC/FitnessSimple.hpp "Beagle/EC/FitnessSimple.hpp"
 *  \brief Fitness made of a single value, to be maximized.
 *  \ingroup EC
 *  \ingroup FitStats
 *
 *  FitnessSimple is the default fitness of the framework (the `Fitness` concept
 *  set by Beagle::EC::Package): an evaluation operator returns
 *  `new FitnessSimple(value)` and larger values are better. For a problem to
 *  minimize, use Beagle::EC::FitnessSimpleMin. Beagle::EC::StatsCalcFitnessSimpleOp
 *  computes the statistics of a deme from these values.
 *
 *  \par Order and validity
 *  A fitness is valid once it holds an evaluated value. isLess() and
 *  isDominated() return true when this value is smaller than the other one;
 *  isEqual() compares the values. When one of the two fitnesses is invalid,
 *  isLess() and isDominated() return false, and isEqual() returns true only if
 *  both are invalid. An invalid fitness is therefore neither better nor worse
 *  than a valid one: operators that compare fitnesses (selection, elitism,
 *  hall-of-fame) expect the individuals to be evaluated first.
 *
 *  \par
 *  A value that is not finite (NaN or an infinity), given to the constructor or
 *  to setValue(), is replaced by \c -DBL_MAX, the worst value, so that a failed
 *  evaluation cannot win a comparison. read() does not apply this replacement.
 *  The default constructor makes an invalid fitness of value \c -DBL_MAX.
 *
 *  \par XML
 *  A valid fitness is written with its type and its value, with 17 significant
 *  digits so that a milestone reads it back exactly (since 4.0; 12 digits
 *  before); an invalid fitness has no value:
 *  \code{.xml}
 *  <Fitness type="FitnessSimple" valid="yes">0.84999999999999998</Fitness>
 *  <Fitness type="FitnessSimple" valid="no"/>
 *  \endcode
 *  On reading, a missing `valid` attribute means `yes`, and a `type` attribute,
 *  when present, must be the fitness's own type.
 *
 *  \sa Beagle::EC::FitnessSimpleMin, Beagle::Fitness, Beagle::EC::StatsCalcFitnessSimpleOp
 */
class FitnessSimple : public Beagle::Fitness
{

public:

	//! FitnessSimple allocator type.
	typedef Beagle::AllocatorT<FitnessSimple, Beagle::Fitness::Alloc> Alloc;
	//! FitnessSimple handle type.
	typedef Beagle::PointerT<FitnessSimple, Beagle::Fitness::Handle> Handle;
	//! FitnessSimple bag type.
	typedef Beagle::ContainerT<FitnessSimple, Beagle::Fitness::Bag> Bag;

	FitnessSimple();
	explicit FitnessSimple(double inValue);
	//! Destructor.
	virtual ~FitnessSimple()
	{ }

	virtual void               copy(const Beagle::Member& inOriginal, Beagle::System& ioSystem);
	virtual double             getDistance(const Beagle::Fitness& inRightFitness) const;
	virtual unsigned int       getNumberOfObjectives() const;
	virtual double             getObjective(unsigned int inObjIndex) const;
	virtual const std::string& getType() const;
	virtual bool               isDominated(const Beagle::Fitness& inRightFitness) const;
	virtual bool               isEqual(const Beagle::Object& inRightObj) const;
	virtual bool               isLess(const Beagle::Object& inRightObj) const;
	virtual void               read(Beagle::XML::ConstIterator inIter);
	virtual void               setValue(double inValue);
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the fitness value, whether or not the fitness is valid.
	 *  \return Fitness value.
	 */
	inline double getValue() const
	{
		Beagle_StackTraceBeginM();
		return mValue;
		Beagle_StackTraceEndM();
	}

protected:

	double mValue;  //!< Fitness value; \c -DBL_MAX until a value is set.
};

}

}

#endif // Beagle_EC_FitnessSimple_hpp
