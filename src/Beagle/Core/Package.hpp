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
 *  \file   Beagle/Core/Package.hpp
 *  \brief  Definition of the class Package.
 *  \author Christian Gagne
 *
 *  Declares Beagle::Package, the package of the Core library.
 */

#ifndef Beagle_Core_PackageBase_hpp
#define Beagle_Core_PackageBase_hpp

#include <map>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Core/PackageAbstract.hpp"


namespace Beagle
{

/*!
 *  \class Package Beagle/Core/Package.hpp "Beagle/Core/Package.hpp"
 *  \brief Package of the Core library: the basic classes, concepts and legacy names every system needs.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  Every other package depends on it, directly or through another package, so
 *  it is the first package configured in a system (see Beagle::PackageAbstract
 *  for the installation order). A system needs it: without the concepts it sets,
 *  Beagle::Evolver::initialize() stops with an error about the Logger concept. Its name is "Package"; before Open BEAGLE 4.0 the class
 *  was PackageBase, a name the factory still accepts. configure() installs:
 *  - an allocator for each basic class of Core (wrappers such as Beagle::UInt
 *    and their arrays, Beagle::Vector, Beagle::Matrix, the data sets, Beagle::Deme,
 *    Beagle::Vivarium, Beagle::Individual, Beagle::Context, Beagle::Evolver,
 *    Beagle::Randomizer, Beagle::QuasiRandom, Beagle::Register, Beagle::System...),
 *    under the name "Beagle::X" and the alias "X";
 *  - the default concepts: Vivarium, Deme, Individual, Stats, HallOfFame,
 *    Context, Factory, Randomizer, Register and System are played by the class
 *    of the same name, and Logger by Beagle::LoggerXML;
 *  - the names removed in 4.0 (the HPC operators, SwitchTypeOp,
 *    GA-AlgoSAESPlus and the SA-ES vector crossovers), and the removed register
 *    keys (`lg.show.class`, `lg.show.type` and the `es.cx*` keys), each with the
 *    reason given to users who still name them.
 *
 *  \sa Beagle::PackageAbstract, Beagle::System::addPackage(), Beagle::Factory
 */
class Package : public PackageAbstract
{

public:

	//! Package allocator type.
	typedef AllocatorT<Package, PackageAbstract::Alloc> Alloc;
	//! Package handle type.
	typedef PointerT<Package, PackageAbstract::Handle> Handle;
	//! Package bag type.
	typedef ContainerT<Package, PackageAbstract::Bag> Bag;

	Package();
	//! Destructor.
	virtual ~Package()
	{ }

	virtual void                 configure(System& ioSystem);
	virtual PackageAbstract::Bag listDependencies(void);
};

}

#endif // Beagle_Core_Package_hpp
