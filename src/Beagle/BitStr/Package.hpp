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
 *  \file   Beagle/BitStr/Package.hpp
 *  \brief  Definition of the class BitStr::Package.
 *  \author Christian Gagne
 *
 *  Declares Beagle::BitStr::Package, which configures a System for bit string
 *  evolution.
 */

#ifndef Beagle_BitStr_Package_hpp
#define Beagle_BitStr_Package_hpp

#include <map>
#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{
namespace BitStr
{


/*!
 *  \class Package Beagle/BitStr/Package.hpp "Beagle/BitStr/Package.hpp"
 *  \brief Configures a System for bit string evolution: factory names, concepts, string length.
 *  \ingroup BitStrF
 *
 *  A program using the BitStr library adds this package to its System before
 *  initializing the evolver, giving it the string length:
 *  \code
 *  System::Handle lSystem = new System;
 *  lSystem->addPackage(new BitStr::Package(100));
 *  \endcode
 *  Adding it also adds Beagle::EC::Package, on which it depends
 *  (listDependencies()).
 *
 *  \par What configure() does
 *  - Adds every class of the library to the factory, under its full name
 *    (`Beagle::BitStr::InitUniformOp`) and its short name
 *    (`BitStr-InitUniformOp`), the one used in configuration files.
 *  - Declares the names of Open BEAGLE 4.0.0-alpha2 and earlier
 *    (`GA-BitString`, `GA-InitBitStrOp`, `GA-CrossoverOnePointBitStrOp`, ...) as
 *    legacy aliases, and the old register keys (`ga.init.numberbits`,
 *    `ga.mutflip.bitpb`, ...) as legacy keys of the current ones.
 *  - Sets the concepts: `Genotype` is Beagle::BitStr::BitString,
 *    `InitializationOp` is Beagle::BitStr::InitUniformOp, `CrossoverOp` is
 *    Beagle::BitStr::CrossoverUniformOp and `MutationOp` is
 *    Beagle::BitStr::MutationFlipBitOp. The default algorithms of the EC library
 *    build their operators from these concepts.
 *  - Sets the default of `bitstr.init.numberbits` to the length given to the
 *    constructor. This default wins over the one the initialization operators
 *    would register; a configuration file or the command line can still set
 *    the key.
 *
 *  \par
 *  configure() must run before the evolver registers its parameters, since
 *  Beagle::Register::setEntryDefaultValue() refuses a key already registered;
 *  System::addPackage() runs it at once. A package is installed once per name:
 *  adding a second `BitStr-Package` is ignored, with its length. When several
 *  representation packages are added, the last one sets the concepts.
 *
 *  \sa Beagle::PackageAbstract, Beagle::FltVec::Package, Beagle::IntVec::Package
 */
class Package : public PackageAbstract
{

public:

	//! BitStr::Package allocator type.
	typedef AllocatorT<Package, PackageAbstract::Alloc>
		Alloc;
	//! BitStr::Package handle type.
	typedef PointerT<Package, PackageAbstract::Handle>
		Handle;
	//! BitStr::Package bag type.
	typedef ContainerT<Package, PackageAbstract::Bag>
		Bag;

	explicit Package(unsigned int inInitSize = 0);

	virtual void                 configure(System& ioSystem);
	virtual PackageAbstract::Bag listDependencies(void);

protected:

	unsigned int mInitSize;    //!< String length set as the default of `bitstr.init.numberbits`.
};

}
}

#endif // Beagle_BitStr_Package_hpp
