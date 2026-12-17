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
 *  \file   Beagle/EC/FitnessSimpleMin.hpp
 *  \brief  Definition of the class FitnessSimpleMin.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::FitnessSimpleMin, a fitness made of one value to minimize.
 */

#ifndef Beagle_EC_FitnessSimpleMin_hpp
#define Beagle_EC_FitnessSimpleMin_hpp

#include "Beagle/Core.hpp"
#include "Beagle/EC/FitnessSimple.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class FitnessSimpleMin Beagle/EC/FitnessSimpleMin.hpp "Beagle/EC/FitnessSimpleMin.hpp"
 *  \brief Fitness made of a single value, to be minimized.
 *  \ingroup EC
 *  \ingroup FitStats
 *
 *  FitnessSimpleMin is Beagle::EC::FitnessSimple with the order reversed: smaller
 *  values are better. isLess() ("this fitness is worse") and isDominated() return
 *  true when this value is **larger** than the other one, so every operator that
 *  ranks individuals through these methods (selection, elitism, hall-of-fame,
 *  decimation) minimizes without knowing it. The value itself, its statistics
 *  and its XML form are those of FitnessSimple, with the type name
 *  `FitnessSimpleMin`. An operator that uses the value directly rather than
 *  the order does not see the reversal: Beagle::EC::SelectRouletteOp, which
 *  draws in proportion to the value, favours the worst individuals.
 *
 *  \par
 *  A value that is not finite, given to the constructor or to setValue(), is
 *  replaced by \c DBL_MAX, the worst value for minimization. The default
 *  constructor makes an invalid fitness of value \c -DBL_MAX (inherited from
 *  FitnessSimple). The comparison rules for invalid fitnesses are those of
 *  FitnessSimple.
 *
 *  \par XML
 *  \code{.xml}
 *  <Fitness type="FitnessSimpleMin" valid="yes">0.0012500000000000001</Fitness>
 *  \endcode
 *
 *  \sa Beagle::EC::FitnessSimple
 */
class FitnessSimpleMin : public Beagle::EC::FitnessSimple
{

public:

	//! FitnessSimpleMin allocator type.
	typedef Beagle::AllocatorT<FitnessSimpleMin, Beagle::EC::FitnessSimple::Alloc> Alloc;
	//! FitnessSimpleMin handle type.
	typedef Beagle::PointerT<FitnessSimpleMin, Beagle::EC::FitnessSimple::Handle> Handle;
	//! FitnessSimpleMin bag type.
	typedef Beagle::ContainerT<FitnessSimpleMin, Beagle::EC::FitnessSimple::Bag> Bag;

	//! Constructs an invalid fitness of value \c -DBL_MAX.
	FitnessSimpleMin() { }
	explicit FitnessSimpleMin(double inFitness);
	//! Destructor.
	virtual ~FitnessSimpleMin()
	{ }

	virtual void               copy(const Beagle::Member& inOriginal, Beagle::System& ioSystem);
	virtual const std::string& getType() const;
	virtual bool               isDominated(const Beagle::Fitness& inRightFitness) const;
	virtual bool               isLess(const Beagle::Object& inRightObj) const;
	virtual void               setValue(double inFitness);
};

}

}

#endif // Beagle_EC_FitnessSimpleMin_hpp
