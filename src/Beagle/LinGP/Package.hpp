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
 *  \file   Beagle/LinGP/Package.hpp
 *  \brief  Definition of the class LinGP::Package.
 *  \author Christian Gagne
 *
 *  Declares Beagle::LinGP::Package, the package that sets up a system for
 *  linear GP.
 */

#ifndef Beagle_LinGP_Package_hpp
#define Beagle_LinGP_Package_hpp

#include <map>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Core/Evolver.hpp"
#include "Beagle/Core/Package.hpp"


namespace Beagle
{

namespace LinGP
{

/*!
 *  \class Package Beagle/LinGP/Package.hpp "Beagle/LinGP/Package.hpp"
 *  \brief Package that sets up a system for linear GP.
 *  \ingroup LinGPF
 *
 *  A linear GP program adds this package to its Beagle::System
 *  (`addPackage(new LinGP::Package)`); the system then adds its dependency,
 *  Beagle::EC::Package, and calls configure(), which:
 *  - registers the allocators of the LinGP classes in the factory, under their
 *    full names (`Beagle::LinGP::Program`) and short aliases (`LinGP-Program`):
 *    Context, the three crossovers, InitializationOp, InstructionSet,
 *    InstructionSuperSet, Memory, MutationOp, Package and Program;
 *  - makes five of them the defaults of their concepts (table below);
 *  - declares `LinGP-InitializationOp` a legacy register key of
 *    `ec.repro.prob` (before 4.0 the initialization operator registered the
 *    reproduction probability under its own name);
 *  - adds an empty Beagle::LinGP::InstructionSuperSet to the system, unless a
 *    component named `LinGP-InstructionSuperSet` is already there. The program
 *    then fetches it with `getComponent("LinGP-InstructionSuperSet")` and
 *    inserts its instruction sets.
 *
 *  | Concept | Default |
 *  |---|---|
 *  | `Context` | `LinGP-Context` |
 *  | `CrossoverOp` | `LinGP-CrossoverOnePointOp` |
 *  | `Genotype` | `LinGP-Program` |
 *  | `InitializationOp` | `LinGP-InitializationOp` |
 *  | `MutationOp` | `LinGP-MutationOp` |
 *
 *  The evaluation operator is not registered: it is the user's
 *  Beagle::LinGP::EvaluationOp subclass.
 *
 *  \sa Beagle::EC::Package, Beagle::PackageAbstract
 */
class Package : public PackageAbstract
{

public:

	//! LinGP::Package allocator type.
	typedef AllocatorT<Package, PackageAbstract::Alloc> Alloc;
	//! LinGP::Package handle type.
	typedef PointerT<Package, PackageAbstract::Handle> Handle;
	//! LinGP::Package bag type.
	typedef ContainerT<Package, PackageAbstract::Bag> Bag;

	Package(void);

	virtual void                 configure(Beagle::System& ioSystem);
	virtual PackageAbstract::Bag listDependencies(void);
};

}
}

#endif // Beagle_LinGP_Package_hpp
