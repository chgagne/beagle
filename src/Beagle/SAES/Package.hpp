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
 *  \file   Beagle/SAES/Package.hpp
 *  \brief  Definition of the class SAES::Package.
 *  \author Christian Gagne
 *
 *  Declares Beagle::SAES::Package, which adds the SA-ES library to a system.
 */

#ifndef Beagle_SAES_Package_hpp
#define Beagle_SAES_Package_hpp

#include <map>
#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace SAES
{

/*!
 *  \class Beagle::SAES::Package Beagle/SAES/Package.hpp "Beagle/SAES/Package.hpp"
 *  \brief Adds the classes of the SA-ES library to a system, sets its default
 *    concepts, the default vector size and the default elitism size.
 *  \ingroup SAESF
 *
 *  A program adds the package to its system before initializing it, giving the
 *  number of pairs of its individuals (the maxfctes example does
 *  `lSystem->addPackage(new SAES::Package(lVectorSize))`).
 *  Beagle::System::addPackage() first adds Beagle::EC::Package (unless it is
 *  already added), then calls configure() at once.
 *
 *  \par What configure() does
 *  - Adds to the factory the allocators of Beagle::SAES::Algorithm,
 *    Beagle::SAES::InitializationOp, Beagle::SAES::InitializationQROp,
 *    Beagle::SAES::MutationOp, Beagle::SAES::MutationQROp,
 *    Beagle::SAES::Package, Beagle::SAES::PairVector,
 *    Beagle::SAES::RecombinationOp and Beagle::SAES::RecombinationWeightedOp,
 *    under their full names (`Beagle::SAES::MutationOp`) and short names
 *    (`SAES-MutationOp`).
 *  - Adds the names of Open BEAGLE 4.0.0-alpha2 and earlier as legacy aliases:
 *    | Legacy name | Current name |
 *    |---|---|
 *    | `GA-AlgoSAESComma` | `SAES-Algorithm` |
 *    | `GA-ESVector` | `SAES-PairVector` |
 *    | `GA-InitESVecOp` | `SAES-InitializationOp` |
 *    | `GA-InitQRESVecOp` | `SAES-InitializationQROp` |
 *    | `GA-MutationESVecOp` | `SAES-MutationOp` |
 *    | `GA-MutationQRESVecOp` | `SAES-MutationQROp` |
 *    | `GA-RecombinationESVecOp` | `SAES-RecombinationOp` |
 *    | `GA-RecombinationWeightedESVecOp` | `SAES-RecombinationWeightedOp` |
 *    | `GA-PackageES` | `SAES-Package` |
 *  - Sets the concepts `Algorithm` = SAES-Algorithm, `Genotype` =
 *    SAES-PairVector, `InitializationOp` = SAES-InitializationOp, `MutationOp`
 *    = SAES-MutationOp and `SelectionOp` = SelectRandomOp. A package added
 *    after this one may set them again.
 *  - Adds a Beagle::QuasiRandom component to the system if it has none.
 *  - Sets the default value of `saes.init.vectorsize` to the size given to the
 *    constructor (Beagle::Register::setEntryDefaultValue()); the default given
 *    by the initialization operators is then ignored. This throws
 *    Beagle::RunTimeException if the key is already registered.
 *  - Sets the default value of `ec.elite.keepsize` to 0 (since 4.0.0; it was
 *    the 1 of Beagle::EC::MuCommaLambdaOp before), so that the
 *    (\f$\mu\f$,\f$\lambda\f$) selection of Beagle::SAES::Algorithm and of the
 *    shipped maxfctes configurations is a pure comma selection, in which no
 *    parent survives. A configuration file can still set the key. The default
 *    applies to every operator of the system that registers the key, including
 *    Beagle::EC::GenerationalOp and Beagle::EC::SteadyStateOp. This throws
 *    Beagle::RunTimeException if the key is already registered.
 *  - Declares the legacy register keys `es.init.strategy`,
 *    `es.init.vectorsize`, `es.mut.minstrategy`, `es.mut.prob`,
 *    `es.rec.nbrind`, `es.rec.prob`, `es.value.max` and `es.value.min` as
 *    aliases of the corresponding `saes.*` keys (`saes.init.strategy`, ...,
 *    `saes.recomb.nbind`, `saes.recomb.prob`, ...).
 *
 *  \sa Beagle::PackageAbstract, Beagle::ES::Package
 */
class Package : public PackageAbstract
{

public:

	//! SAES::Package allocator type.
	typedef AllocatorT<Package, PackageAbstract::Alloc>
		Alloc;
	//! SAES::Package handle type.
	typedef PointerT<Package, PackageAbstract::Handle>
		Handle;
	//! SAES::Package bag type.
	typedef ContainerT<Package, PackageAbstract::Bag>
		Bag;

	explicit Package(unsigned int inInitSize = 0);

	virtual void                 configure(System& ioSystem);
	virtual PackageAbstract::Bag listDependencies(void);

protected:

	unsigned int mInitSize;  //!< Default of `saes.init.vectorsize`, set by configure().
};

}
}

#endif // Beagle_SAES_Package_hpp
