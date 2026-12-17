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
 *  \file   Beagle/EC/Package.hpp
 *  \brief  Definition of the class Package.
 *  \author Christian Gagne
 *
 *  Declares Beagle::EC::Package, the package that installs the EC library in a
 *  System.
 */

#ifndef Beagle_EC_Package_hpp
#define Beagle_EC_Package_hpp

#include <map>
#include <string>

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class Package Beagle/EC/Package.hpp "Beagle/EC/Package.hpp"
 *  \brief Installs the classes of the EC library in a System.
 *  \ingroup EC
 *
 *  A program adds it to its Beagle::System (Beagle::System::addPackage()), usually
 *  through the package of its representation (the BitStr, FltVec, GP packages and
 *  the others list it as a dependency). It depends on the core package,
 *  Beagle::Package, which is installed first.
 *
 *  configure() does three things:
 *  - it registers an allocator in the factory for the instantiable classes of the
 *    library (operators, algorithms, fitness classes, the migration buffer),
 *    under its full name (`Beagle::EC::SelectTournamentOp`) and under its short
 *    name, used in configuration files (`SelectTournamentOp`; the
 *    package itself is `EC-Package`);
 *  - it sets the default class of these concepts:
 *    | Concept | Class |
 *    |---|---|
 *    | `Fitness` | FitnessSimple |
 *    | `MigrationBuffer` | MigrationBuffer |
 *    | `StatsCalculateOp` | StatsCalcFitnessSimpleOp |
 *    | `SelectionOp` | SelectTournamentOp |
 *    | `MigrationOp` | MigrationRingOp |
 *    | `TerminationOp` | TermMaxGenOp |
 *    | `Algorithm` | AlgoSequential |
 *    A package added afterwards (a representation package, EMO, GP) may set them
 *    again;
 *  - it declares the legacy register keys `ec.rec.nbrind` and `ec.rec.prob`
 *    (4.0.0-alpha2 and earlier) as names of `ec.recomb.nbrind` and `ec.recomb.prob`
 *    (Beagle::Register::aliasLegacyKey()).
 *
 *  \sa Beagle::PackageAbstract, Beagle::Package, Beagle::System
 */
class Package : public Beagle::PackageAbstract
{

public:

	//! Package allocator type.
	typedef AllocatorT<Package, Beagle::PackageAbstract::Alloc> Alloc;
	//! Package handle type.
	typedef PointerT<Package, Beagle::PackageAbstract::Handle> Handle;
	//! Package bag type.
	typedef ContainerT<Package, Beagle::PackageAbstract::Bag> Bag;

	Package();
	//! Destructor.
	virtual ~Package()
	{ }

	virtual void                 configure(Beagle::System& ioSystem);
	virtual PackageAbstract::Bag listDependencies(void);
};

}

}

#endif // Beagle_EC_Package_hpp
