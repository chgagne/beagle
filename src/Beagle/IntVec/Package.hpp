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
 *  \file   Beagle/IntVec/Package.hpp
 *  \brief  Definition of the class IntVec::Package.
 *  \author Christian Gagne
 *
 *  Declares Beagle::IntVec::Package, the package that sets up a System for the
 *  IntVec library.
 */

#ifndef Beagle_IntVec_Package_hpp
#define Beagle_IntVec_Package_hpp

#include "Beagle/IntVec.hpp"


namespace Beagle
{

namespace IntVec
{

/*!
 *  \class Package Beagle/IntVec/Package.hpp "Beagle/IntVec/Package.hpp"
 *  \brief Package that sets up a System for integer vector individuals.
 *  \ingroup IntVecF
 *
 *  A program adds the package to its Beagle::System with the size of the vectors
 *  (`System::addPackage(new IntVec::Package(n))`); the system calls
 *  listDependencies(), adds the Core package (Beagle::Package) and the EC package
 *  (Beagle::EC::Package) if they are not there yet, then calls configure(). The
 *  package then:
 *  - registers every class of the library in the factory, under its full name
 *    (`Beagle::IntVec::CrossoverPMXOp`) and its short name
 *    (`IntVec-CrossoverPMXOp`), and makes the names used before 4.0
 *    (`GA-CrossoverPMXOp`, `GA-InitIntVecOp`, `GA-IntegerVector`, ...) legacy
 *    aliases of the short names;
 *  - sets the concepts `Genotype` to `IntVec-IntegerVector`,
 *    `InitializationOp` to `IntVec-InitializationOp`, `CrossoverOp` to
 *    `IntVec-CrossoverUniformOp` and `MutationOp` to `IntVec-MutationUniformOp`;
 *    a permutation problem sets other concepts after adding the package (the
 *    `tsp` example uses `IntVec-InitIndicesOp`, `IntVec-CrossoverIndicesOp` and
 *    `IntVec-MutationShuffleOp`);
 *  - adds a Beagle::QuasiRandom component to the system if there is none, for
 *    the quasi-random operators;
 *  - gives `intvec.init.vectorsize` the default value \e n, the constructor
 *    argument, which every initialization operator of the library then
 *    registers;
 *  - makes the pre-4.0 keys `ga.*` (`ga.init.vectorsize`, `ga.cxpm.prob`,
 *    `ga.mutshuf.indpb`, ...) legacy aliases of the `intvec.*` keys.
 *
 *  \par Threading and life cycle
 *  configure() must run before the evolver is initialized: the default of
 *  `intvec.init.vectorsize` can only be set before the key is registered
 *  (Beagle::Register::setEntryDefaultValue()).
 *
 *  \sa Beagle::PackageAbstract, Beagle::IntVec::IntegerVector
 */
class Package : public PackageAbstract
{

public:

	//! IntVec::Package allocator type.
	typedef AllocatorT<Package, PackageAbstract::Alloc> Alloc;
	//! IntVec::Package handle type.
	typedef PointerT<Package, PackageAbstract::Handle> Handle;
	//! IntVec::Package bag type.
	typedef ContainerT<Package, PackageAbstract::Bag> Bag;

	explicit Package(unsigned int inInitSize = 0);

	virtual void                 configure(System& ioSystem);
	virtual PackageAbstract::Bag listDependencies(void);

protected:

	unsigned int mInitSize;  //!< Default of `intvec.init.vectorsize`, set by configure().
};

}
}

#endif // Beagle_IntVec_Package_hpp
