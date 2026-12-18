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
 *  \file   Beagle/EMO/PackageMultiObj.hpp
 *  \brief  Definition of the class PackageMultiObj.
 *  \author Christian Gagne
 *
 *  Declares Beagle::EMO::PackageMultiObj, the package that sets up the EMO
 *  library in a System.
 */

#ifndef Beagle_EMO_PackageMultiObj_hpp
#define Beagle_EMO_PackageMultiObj_hpp

#include <map>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Core/Evolver.hpp"
#include "Beagle/Core/Package.hpp"


namespace Beagle
{
namespace EMO
{

/*!
 *  \class PackageMultiObj Beagle/EMO/PackageMultiObj.hpp "Beagle/EMO/PackageMultiObj.hpp"
 *  \brief Package of the EMO library: registers its classes and makes them the
 *    default concepts.
 *  \ingroup MultiObj
 *
 *  A program adds the package to its System with Beagle::System::addPackage(),
 *  which first adds its dependency, Beagle::EC::Package, then calls configure().
 *  configure() registers the nine EMO classes in the factory, under their full
 *  names (`Beagle::EMO::NSGA2Op`) and their short names (`NSGA2Op`), and sets
 *  these concepts:
 *  | Concept | Type |
 *  |---|---|
 *  | `Algorithm` | `AlgoNSGA2` |
 *  | `Fitness` | `FitnessMultiObj` |
 *  | `HallOfFame` | `ParetoFrontHOF` |
 *  | `StatsCalculateOp` | `StatsCalcFitnessMultiObjOp` |
 *  | `SelectionOp` | `SelectTournamentOp` |
 *  `SelectionOp` is the EC library's default; before 4.0 the package set it to
 *  `NPGA2Op`, which is not a selection operator. A package added after this one
 *  can override these concepts (the GP, ES and SAES packages set some of them), so
 *  the EMO package is added after the representation's package, as in the
 *  knapsack example:
 *  \code
 *  lSystem->addPackage(new BitStr::Package(lNumberOfBits));
 *  lSystem->addPackage(new EMO::PackageMultiObj);
 *  \endcode
 *
 *  \sa Beagle::PackageAbstract, Beagle::EC::Package
 */
class PackageMultiObj : public PackageAbstract
{

public:

	//! PackageMultiObj allocator type.
	typedef AllocatorT<PackageMultiObj, PackageAbstract::Alloc> Alloc;
	//! PackageMultiObj handle type.
	typedef PointerT<PackageMultiObj, PackageAbstract::Handle> Handle;
	//! PackageMultiObj bag type.
	typedef ContainerT<PackageMultiObj, PackageAbstract::Bag> Bag;

	PackageMultiObj(void);
	//! Destructor.
	virtual ~PackageMultiObj()
	{ }

	virtual void                 configure(System& ioSystem);
	virtual PackageAbstract::Bag listDependencies(void);
};

}
}

#endif // Beagle_EMO_PackageMultiObj_hpp
