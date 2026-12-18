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
 *  \file   Beagle/ES/Package.hpp
 *  \brief  Definition of the class ES::Package.
 *  \author Christian Gagne
 *
 *  Declares Beagle::ES::Package, which adds the ES library to a system.
 */

#ifndef Beagle_ES_Package_hpp
#define Beagle_ES_Package_hpp

#include <map>
#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec.hpp"


namespace Beagle
{

namespace ES
{

/*!
 *  \class Beagle::ES::Package Beagle/ES/Package.hpp "Beagle/ES/Package.hpp"
 *  \brief Adds the classes of the ES library to a system and sets its default
 *    concepts.
 *  \ingroup ESF
 *
 *  A program adds the package to its system before initializing it
 *  (`lSystem->addPackage(new ES::Package)`). Beagle::System::addPackage() first
 *  adds the packages this one depends on, Beagle::EC::Package and
 *  Beagle::FltVec::Package (unless they are already added), then calls
 *  configure() at once.
 *
 *  \par What configure() does
 *  - Adds to the factory the allocators of Beagle::ES::AdaptOneFifthRuleOp,
 *    Beagle::ES::AlgoOneFifthRule, Beagle::ES::Package,
 *    Beagle::ES::RecombinationOp and Beagle::ES::RecombinationWeightedOp, under
 *    their full names (`Beagle::ES::RecombinationOp`) and short names
 *    (`ES-RecombinationOp`).
 *  - Adds the names of Open BEAGLE 4.0.0-alpha2 and earlier as legacy aliases:
 *    | Legacy name | Current name |
 *    |---|---|
 *    | `GA-AdaptOneFifthRuleFltVecOp` | `ES-AdaptOneFifthRuleOp` |
 *    | `GA-AlgoESOneFifthRule` | `ES-AlgoOneFifthRule` |
 *    | `GA-RecombinationFltVecOp` | `ES-RecombinationOp` |
 *    | `GA-RecombinationWeightedFltVecOp` | `ES-RecombinationWeightedOp` |
 *  - Sets the concepts `Algorithm` = ES-AlgoOneFifthRule, `Genotype` =
 *    FltVec-FloatVector, `InitializationOp` = FltVec-InitGaussianOp,
 *    `MutationOp` = FltVec-MutationGaussianOp and `SelectionOp` =
 *    SelectRandomOp. A package added after this one may set them again.
 *  - Adds a Beagle::QuasiRandom component to the system if it has none.
 *  - Declares the legacy register keys `ga.adapt.alpha`, `ga.adapt.count`,
 *    `ga.adapt.period`, `ga.adapt.success`, `ga.rec.nbrind` and `ga.rec.prob`
 *    as aliases of `es.adapt.alpha`, `es.adapt.count`, `es.adapt.period`,
 *    `es.adapt.success`, `es.recomb.nbind` and `es.recomb.prob`.
 *
 *  \sa Beagle::PackageAbstract, Beagle::SAES::Package
 */
class Package : public PackageAbstract
{

public:

	//! ES::Package allocator type.
	typedef AllocatorT<Package, PackageAbstract::Alloc>
		Alloc;
	//! ES::Package handle type.
	typedef PointerT<Package, PackageAbstract::Handle>
		Handle;
	//! ES::Package bag type.
	typedef ContainerT<Package, PackageAbstract::Bag>
		Bag;

	explicit Package();

	virtual void                 configure(System& ioSystem);
	virtual PackageAbstract::Bag listDependencies(void);
};

}
}

#endif // Beagle_ES_Package_hpp
