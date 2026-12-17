/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/EMO/FitnessMultiObjMin.hpp
 *  \brief  Definition of the class FitnessMultiObjMin.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EMO::FitnessMultiObjMin, a fitness made of several
 *  objectives, all minimized.
 */

#ifndef Beagle_EMO_FitnessMultiObjMin_hpp
#define Beagle_EMO_FitnessMultiObjMin_hpp

#include <vector>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Stats.hpp"
#include "Beagle/EMO/FitnessMultiObj.hpp"

namespace Beagle
{
namespace EMO
{

/*!
 *  \class FitnessMultiObjMin Beagle/EMO/FitnessMultiObjMin.hpp "Beagle/EMO/FitnessMultiObjMin.hpp"
 *  \brief Multi-objective fitness whose objectives are all minimized.
 *  \ingroup MultiObj
 *  \ingroup FitStats
 *
 *  FitnessMultiObjMin is Beagle::EMO::FitnessMultiObj with the direction of the
 *  objectives reversed: it overrides isDominated() and isLess(), and keeps the
 *  storage, distance, objective access and XML format of its base class (with
 *  `type="FitnessMultiObjMin"`). To use it, the evaluation operator returns
 *  FitnessMultiObjMin objects; individuals read from a milestone get the type
 *  named by the `type` attribute.
 *
 *  \par Comparisons
 *  - **Dominance.** `a.isDominated(b)` is true when \f$a_i \ge b_i\f$ for every
 *    objective \f$i\f$ and \f$a_i > b_i\f$ for at least one.
 *  - **Order.** `a.isLess(b)` is true when, at the first objective where they
 *    differ, \f$a_i > b_i\f$: a fitness with smaller values is "greater", so that
 *    a hall-of-fame sorted from best to worst lists the smallest values first.
 *
 *  Invalid fitnesses behave as in the base class.
 *
 *  \sa Beagle::EMO::FitnessMultiObj
 */
class FitnessMultiObjMin : public FitnessMultiObj
{

public:

	//! FitnessMultiObjMin allocator type.
	typedef AllocatorT<FitnessMultiObjMin, FitnessMultiObj::Alloc> Alloc;
	//! FitnessMultiObjMin handle type.
	typedef PointerT<FitnessMultiObjMin, FitnessMultiObj::Handle> Handle;
	//! Bag type; it holds FitnessMultiObj handles, as the base class's Bag does.
	typedef ContainerT<FitnessMultiObj, FitnessMultiObj::Bag> Bag;

	explicit FitnessMultiObjMin(unsigned int inSize = 0, double inValue = 0.f);
	explicit FitnessMultiObjMin(const std::vector<double>& inFitness);
	//! Destructor.
	virtual ~FitnessMultiObjMin()
	{ }

	virtual void               copy(const Member& inOriginal, System& ioSystem);
	virtual const std::string& getType() const;
	virtual bool               isDominated(const Fitness& inRightFitness) const;
	virtual bool               isLess(const Object& inRightObj) const;
};

}
}

#endif // Beagle_EMO_FitnessMultiObjMin_hpp
