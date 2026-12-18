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
 *  \file   Beagle/STGP/PackageConstrained.hpp
 *  \brief  Definition of the class STGP::PackageConstrained.
 *  \author Christian Gagne
 *
 *  Declares Beagle::STGP::PackageConstrained, the package that installs the STGP
 *  library in a System.
 */

#ifndef Beagle_STGP_PackageConstrained_hpp
#define Beagle_STGP_PackageConstrained_hpp

#include <map>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Core/Evolver.hpp"
#include "Beagle/Core/Package.hpp"
#include "Beagle/GP/PrimitiveSuperSet.hpp"


namespace Beagle
{

namespace STGP
{

/*!
 *  \class PackageConstrained Beagle/STGP/PackageConstrained.hpp "Beagle/STGP/PackageConstrained.hpp"
 *  \brief Package that installs the constrained GP operators in a System.
 *  \ingroup STGPF
 *
 *  A GP program that needs strongly typed primitives, ADFs or modules adds this
 *  package to its Beagle::System, with Beagle::System::addPackage(). The system
 *  first installs the dependencies returned by listDependencies(),
 *  Beagle::EC::Package and a Beagle::GP::PackageBase built with this package's
 *  primitive super set, unless a package of the same name is already installed,
 *  then calls configure(). configure() therefore runs after the GP package, and
 *  its concept defaults replace those of Beagle::GP::PackageBase:
 *
 *  | Concept | GP::PackageBase default | Default with this package |
 *  |---|---|---|
 *  | `InitializationOp` | `GP-InitHalfOp` | `GP-InitHalfConstrainedOp` |
 *  | `CrossoverOp` | `GP-CrossoverOp` | `GP-CrossoverConstrainedOp` |
 *  | `MutationOp` | `GP-MutationStandardOp` | `GP-MutationStandardConstrainedOp` |
 *
 *  The primitive super set matters only when this package installs the GP
 *  package itself. A program that adds its own Beagle::GP::PackageBase first (as
 *  the parity and symbreg examples do) can use the default constructor: the GP
 *  package is then already installed, and the empty super set of this package is
 *  not used.
 *
 *  \par Factory names
 *  configure() registers each class of the library under a long name and an
 *  alias. The aliases (`GP-CrossoverConstrainedOp`, `GP-InitFullConstrainedOp`,
 *  `GP-InitGrowConstrainedOp`, `GP-InitHalfConstrainedOp`,
 *  `GP-MutationInsertConstrainedOp`, `GP-MutationShrinkConstrainedOp`,
 *  `GP-MutationStandardConstrainedOp`, `GP-MutationSwapConstrainedOp`,
 *  `GP-MutationSwapSubtreeConstrainedOp`, `GP-PackageConstrained`, `GP-ValidateOp`)
 *  are the operators' default names, used in configuration files. The long
 *  names keep the namespace of earlier versions, `Beagle::GP::` (for example
 *  `Beagle::GP::CrossoverConstrainedOp`), although the classes are in
 *  Beagle::STGP.
 *
 *  \sa Beagle::GP::PackageBase, Beagle::PackageAbstract
 */
class PackageConstrained : public Beagle::PackageAbstract
{

public:

	//! STGP::PackageConstrained allocator type.
	typedef AllocatorT<PackageConstrained, Beagle::PackageAbstract::Alloc> Alloc;
	//! STGP::PackageConstrained handle type.
	typedef PointerT<PackageConstrained, Beagle::PackageAbstract::Handle> Handle;
	//! STGP::PackageConstrained bag type.
	typedef ContainerT<PackageConstrained, Beagle::PackageAbstract::Bag> Bag;

	PackageConstrained(void);
	explicit PackageConstrained(GP::PrimitiveSuperSet::Handle inPrimitiveSuperSet);
	explicit PackageConstrained(GP::PrimitiveSet::Handle inPrimitiveSet);

	virtual void                         configure(Beagle::System& ioSystem);
	virtual Beagle::PackageAbstract::Bag listDependencies(void);

protected:

	GP::PrimitiveSuperSet::Handle mPrimitiveSuperSet; //!< Primitive super set given to the Beagle::GP::PackageBase of listDependencies().
};

}
}

#endif // Beagle_STGP_PackageConstrained_hpp
