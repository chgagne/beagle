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
 *  \file   Beagle/GP/PackageBase.hpp
 *  \brief  Definition of the class GP::PackageBase.
 *  \author Christian Gagne
 *
 *  Declares Beagle::GP::PackageBase, the package that sets up a System for tree-based
 *  genetic programming.
 */

#ifndef Beagle_GP_PackageBase_hpp
#define Beagle_GP_PackageBase_hpp

#include <map>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Core/Evolver.hpp"
#include "Beagle/Core/Package.hpp"


namespace Beagle
{

namespace GP
{

/*!
 *  \class PackageBase Beagle/GP/PackageBase.hpp "Beagle/GP/PackageBase.hpp"
 *  \brief Package that configures a System for tree-based GP: factory entries,
 *    concepts, the primitive super set and some default parameters.
 *  \ingroup GPF
 *  \ingroup GPSys
 *
 *  A GP program builds its primitive set, creates a Beagle::System and adds this
 *  package to it, usually as its first package:
 *  \code
 *  GP::PrimitiveSet::Handle lSet = new GP::PrimitiveSet;
 *  lSet->insert(new GP::Add);
 *  lSet->insert(new GP::TokenT<Double>("X"));
 *  System::Handle lSystem = new System;
 *  lSystem->addPackage(new GP::PackageBase(lSet));
 *  \endcode
 *  Beagle::System::addPackage() first adds the packages returned by
 *  listDependencies() (Beagle::EC::Package), then calls configure(). Because the
 *  EC package is configured first, the concepts set here replace the EC ones.
 *
 *  \par What configure() does
 *  - Registers in the factory an allocator for the concrete classes of the GP
 *    library (the non-template primitives, the operators, the context, the
 *    individual, the tree, the Koza fitness, the primitive sets), under its full name
 *    (`Beagle::GP::Tree`) and under its short alias (`GP-Tree`), the name used in
 *    configuration files.
 *  - Sets the concepts: `Context` to `GP-Context`, `CrossoverOp` to
 *    `GP-CrossoverOp`, `Genotype` to `GP-Tree`, `Individual` to `GP-Individual`,
 *    `InitializationOp` to `GP-InitHalfOp`, `MutationOp` to
 *    `GP-MutationStandardOp`, `StatsCalculateOp` to `GP-StatsCalcFitnessSimpleOp`,
 *    and `GP-PrimitiveSet` and `GP-PrimitiveSuperSet` to themselves.
 *  - Adds two components to the System: the primitive super set given to the
 *    constructor (Beagle::GP::PrimitiveSuperSet, component `GP-PrimitiveSuperSet`)
 *    and a new Beagle::GP::ModuleVectorComponent, the storage of the modules of
 *    evolutionary module acquisition.
 *  - Changes two default values, before any operator registers the keys:
 *    `ec.pop.size` becomes one deme of 500 individuals and `ec.sel.tournsize`
 *    becomes 7, the usual settings of Koza-style GP. A configuration file or the
 *    command line still overrides them.
 *
 *  \par
 *  The package registers no parameter itself.
 *
 *  \sa Beagle::PackageAbstract, Beagle::EC::Package, Beagle::GP::PrimitiveSuperSet
 */
class PackageBase : public Beagle::PackageAbstract
{

public:

	//! GP::PackageBase allocator type.
	typedef AllocatorT<PackageBase, Beagle::Package::Alloc> Alloc;
	//! GP::PackageBase handle type.
	typedef PointerT<PackageBase, Beagle::Package::Handle> Handle;
	//! GP::PackageBase bag type.
	typedef ContainerT<PackageBase, Beagle::Package::Bag> Bag;

	PackageBase(void);
	explicit PackageBase(GP::PrimitiveSuperSet::Handle inPrimitiveSuperSet);
	explicit PackageBase(GP::PrimitiveSet::Handle inPrimitiveSet);

	virtual void                         configure(Beagle::System& ioSystem);
	virtual Beagle::PackageAbstract::Bag listDependencies(void);

protected:

	GP::PrimitiveSuperSet::Handle mPrimitiveSuperSet; //!< Primitive super set added to the System by configure().
};

}
}

#endif // Beagle_GP_PackageBase_hpp
