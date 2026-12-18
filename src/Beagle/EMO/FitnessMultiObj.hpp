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
 *  \file   Beagle/EMO/FitnessMultiObj.hpp
 *  \brief  Definition of the class FitnessMultiObj.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EMO::FitnessMultiObj, a fitness made of several objectives,
 *  all maximized.
 */

#ifndef Beagle_EMO_FitnessMultiObj_hpp
#define Beagle_EMO_FitnessMultiObj_hpp

#include <vector>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Stats.hpp"
#include "Beagle/Core/Fitness.hpp"

namespace Beagle
{
namespace EMO
{

/*!
 *  \class FitnessMultiObj Beagle/EMO/FitnessMultiObj.hpp "Beagle/EMO/FitnessMultiObj.hpp"
 *  \brief Multi-objective fitness: a vector of objective values, all maximized.
 *  \ingroup MultiObj
 *  \ingroup FitStats
 *
 *  FitnessMultiObj is the default `Fitness` concept of the EMO library
 *  (Beagle::EMO::PackageMultiObj). It is a `std::vector<double>`, one value per
 *  objective, which the evaluation operator fills; the vector interface is
 *  public. It implements the methods of Beagle::Fitness that the EMO operators
 *  use: isDominated() for Pareto dominance, getNumberOfObjectives() and
 *  getObjective() for crowding distances and statistics, getDistance() for
 *  niche counts. For objectives that are all minimized, use
 *  Beagle::EMO::FitnessMultiObjMin; for mixed directions, derive a class and
 *  override isDominated() (and isLess() if a hall-of-fame order matters).
 *
 *  \par Comparisons
 *  For fitnesses \f$a\f$ and \f$b\f$ with \f$m\f$ objectives:
 *  - **Dominance.** `a.isDominated(b)` is true when \f$b\f$ dominates \f$a\f$:
 *    \f$a_i \le b_i\f$ for every \f$i\f$ and \f$a_i < b_i\f$ for at least one.
 *    Equal fitnesses do not dominate each other.
 *  - **Order.** `a.isLess(b)` compares lexicographically, first objective first:
 *    the first objective where they differ decides. This total order is used
 *    where the library needs one (sorting a hall-of-fame for writing, for
 *    example); it says nothing about dominance.
 *  - **Distance.** getDistance() is the Euclidean distance
 *    \f$\sqrt{\sum_i (a_i - b_i)^2}\f$ in objective space, on the raw values (no
 *    scaling per objective).
 *
 *  \par
 *  An invalid fitness (not yet evaluated) neither dominates nor is dominated, and
 *  is neither less nor greater than any fitness; two invalid fitnesses are equal.
 *  The comparisons assume both fitnesses have the same number of objectives; this
 *  is checked by an assertion in Debug builds only. getDistance(),
 *  getNumberOfObjectives() and getObjective() throw on an invalid fitness, and
 *  getDistance() also when the numbers of objectives differ.
 *
 *  \par XML
 *  The fitness is written by Beagle::Fitness::write(), which adds the `type` and
 *  `valid` attributes, and writeContent(), which adds the number of objectives
 *  and one `Obj` element per objective, with 17 significant digits:
 *  \code{.xml}
 *  <Fitness type="FitnessMultiObj" valid="yes" size="2">
 *    <Obj>1032</Obj>
 *    <Obj>412</Obj>
 *  </Fitness>
 *  <Fitness type="FitnessMultiObj" valid="no"/>
 *  \endcode
 *  On reading, `size` is ignored: the objectives are the `Obj` children, in
 *  order.
 *
 *  \sa Beagle::EMO::FitnessMultiObjMin, Beagle::Fitness, Beagle::EMO::NSGA2Op,
 *      Beagle::EMO::NPGA2Op
 */
class FitnessMultiObj : public Fitness, public std::vector<double>
{

public:

	//! FitnessMultiObj allocator type.
	typedef AllocatorT<FitnessMultiObj, Fitness::Alloc> Alloc;
	//! FitnessMultiObj handle type.
	typedef PointerT<FitnessMultiObj, Fitness::Handle> Handle;
	//! FitnessMultiObj bag type.
	typedef ContainerT<FitnessMultiObj, Fitness::Bag> Bag;

	explicit FitnessMultiObj(unsigned int inSize = 0, double inValue = 0.f);
	explicit FitnessMultiObj(const std::vector<double>& inFitness);
	//! Destructor.
	virtual ~FitnessMultiObj()
	{ }

	virtual void               copy(const Member& inOriginal, System& ioSystem);
	virtual double             getDistance(const Fitness& inRightFitness) const;
	virtual unsigned int       getNumberOfObjectives() const;
	virtual double             getObjective(unsigned int inObjIndex) const;
	virtual const std::string& getType() const;
	virtual bool               isDominated(const Fitness& inRightFitness) const;
	virtual bool               isEqual(const Object& inRightObj) const;
	virtual bool               isLess(const Object& inRightObj) const;
	virtual void               read(Beagle::XML::ConstIterator inIter);
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
};

}
}

#endif // Beagle_EMO_FitnessMultiObj_hpp
