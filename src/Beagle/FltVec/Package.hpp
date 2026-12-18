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
 *  \file   Beagle/FltVec/Package.hpp
 *  \brief  Definition of the class FltVec::Package.
 *  \author Christian Gagne
 *
 *  Declares Beagle::FltVec::Package, which configures a System for float vector
 *  evolution.
 */

#ifndef Beagle_FltVec_Package_hpp
#define Beagle_FltVec_Package_hpp

#include <map>
#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace FltVec
{

/*!
 *  \class Package Beagle/FltVec/Package.hpp "Beagle/FltVec/Package.hpp"
 *  \brief Configures a System for float vector evolution: factory names, concepts, quasi-random component, vector size.
 *  \ingroup FltVecF
 *
 *  A program using the FltVec library adds this package to its System before
 *  initializing the evolver, giving it the vector size:
 *  \code
 *  System::Handle lSystem = new System;
 *  lSystem->addPackage(new FltVec::Package(5));
 *  \endcode
 *  Adding it also adds Beagle::EC::Package, on which it depends
 *  (listDependencies()).
 *
 *  \par What configure() does
 *  - Adds every class of the library to the factory, under its full name
 *    (`Beagle::FltVec::CrossoverBlendOp`) and its short name
 *    (`FltVec-CrossoverBlendOp`), the one used in configuration files.
 *  - Declares the names of Open BEAGLE 4.0.0-alpha2 and earlier
 *    (`GA-FloatVector`, `GA-InitFltVecOp`, `GA-CrossoverBlendFltVecOp`, ...) as
 *    legacy aliases, and the old register keys (`ga.init.vectorsize`,
 *    `ga.mutgauss.sigma`, ...) as legacy keys of the current ones. The legacy
 *    keys `ga.init.minvalue` and `ga.init.maxvalue` stand for the uniform
 *    initialization bounds, `fltvec.initunif.minvalue` and
 *    `fltvec.initunif.maxvalue`.
 *  - Sets the concepts: `Genotype` is Beagle::FltVec::FloatVector,
 *    `InitializationOp` is Beagle::FltVec::InitUniformOp, `CrossoverOp` is
 *    Beagle::FltVec::CrossoverSBXOp and `MutationOp` is
 *    Beagle::FltVec::MutationGaussianOp. The default algorithms of the EC library
 *    build their operators from these concepts.
 *  - Adds a Beagle::QuasiRandom component named `QuasiRandom`, without
 *    dimension, if the System has none, for the quasi-random operators.
 *  - Sets the default of `fltvec.init.vectorsize` to the size given to the
 *    constructor. This default wins over the one the initialization operators
 *    would register; a configuration file or the command line can still set
 *    the key.
 *
 *  \par
 *  configure() must run before the evolver registers its parameters, since
 *  Beagle::Register::setEntryDefaultValue() refuses a key already registered;
 *  System::addPackage() runs it at once. A package is installed once per name:
 *  adding a second `FltVec-Package` is ignored, with its size. When several
 *  representation packages are added, the last one sets the concepts: the ES
 *  and CMA packages add this one as a dependency, then replace some of its
 *  concepts.
 *
 *  \sa Beagle::PackageAbstract, Beagle::BitStr::Package, Beagle::IntVec::Package
 */
class Package : public PackageAbstract
{

public:

	//! FltVec::Package allocator type.
	typedef AllocatorT<Package, PackageAbstract::Alloc>
		Alloc;
	//! FltVec::Package handle type.
	typedef PointerT<Package, PackageAbstract::Handle>
		Handle;
	//! FltVec::Package bag type.
	typedef ContainerT<Package, PackageAbstract::Bag>
		Bag;

	explicit Package(unsigned int inInitSize = 0);

	virtual void                 configure(System& ioSystem);
	virtual PackageAbstract::Bag listDependencies(void);

protected:

	unsigned int mInitSize;  //!< Vector size set as the default of `fltvec.init.vectorsize`.
};

}
}

#endif // Beagle_FltVec_Package_hpp
