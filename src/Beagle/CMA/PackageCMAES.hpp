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
 *  \file   Beagle/CMA/PackageCMAES.hpp
 *  \brief  Definition of the class CMA::PackageCMAES.
 *  \author Christian Gagne
 *
 *  Declares Beagle::CMA::PackageCMAES, the package that adds the CMA-ES library
 *  to a system.
 */

#ifndef Beagle_CMA_PackageCMAES_hpp
#define Beagle_CMA_PackageCMAES_hpp

#include <map>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Core/Evolver.hpp"
#include "Beagle/Core/Package.hpp"


namespace Beagle
{

namespace CMA
{

/*!
 *  \class PackageCMAES Beagle/CMA/PackageCMAES.hpp "Beagle/CMA/PackageCMAES.hpp"
 *  \brief Package that adds the CMA-ES library to a system.
 *  \ingroup CMA
 *  \ingroup Sys
 *
 *  A program adds it with Beagle::System::addPackage(), giving the size \e n of
 *  the float vectors, for example `addPackage(new CMA::PackageCMAES(5))`. The
 *  system first adds the packages listed by listDependencies(),
 *  Beagle::EC::Package and Beagle::FltVec::Package (with the same size), then
 *  calls configure(), which:
 *  - registers the eight classes of the library in the factory under their full
 *    names (`Beagle::CMA::AlgoCMAES`, ...), their short names (`CMA-AlgoCMAES`,
 *    ...) and, as legacy aliases, the `GA-*` names of Open BEAGLE 4.0.0-alpha2
 *    and earlier;
 *  - sets the concepts `Algorithm` (`CMA-AlgoCMAES`), `InitializationOp`
 *    (`CMA-InitCMAFltVecOp`), `MutationOp` (`CMA-MutationCMAFltVecOp`) and
 *    `TerminationOp` (`CMA-TermCMAOp`);
 *  - adds a Beagle::CMA::CMAHolder component named `CMAHolder`, unless the
 *    system already has a component of that name;
 *  - sets default values of register keys (below);
 *  - makes the `ga.cmaes.*` keys legacy aliases of the `cma.*` keys
 *    (`ga.cmaes.mulambdaratio`, `ga.cmaes.mutpb`, `ga.cmaes.sigma`,
 *    `ga.cmaes.tolcond`, `ga.cmaes.tolval`).
 *
 *  Packages added later can set the same concepts again; the last one wins.
 *
 *  \par Population size
 *  The package follows the default population size of Hansen's CMA-ES tutorial,
 *  \f$\lambda_H = 4 + \lfloor 3 \ln n \rfloor\f$ children and
 *  \f$\mu = \lceil (\lambda_H - 1) / 2 \rceil\f$ parents (the same as
 *  \f$\lfloor \lambda_H / 2 \rfloor\f$). It sets the default of `ec.pop.size`, the
 *  number of parents per deme, to \f$\mu\f$ (one deme), and the default of
 *  `cma.mulambdaratio` to 2.0. The replacement strategy then breeds
 *  \f$\lambda = \lceil 2 \mu \rceil = 2\mu\f$ children, which is \f$\lambda_H\f$
 *  when \f$\lambda_H\f$ is even and \f$\lambda_H - 1\f$ when it is odd:
 *  | \e n | \f$\lambda_H\f$ | \f$\mu\f$ (`ec.pop.size`) | \f$\lambda\f$ |
 *  |---|---|---|---|
 *  | 2 | 6 | 3 | 6 |
 *  | 3 | 7 | 3 | 6 |
 *  | 5 | 8 | 4 | 8 |
 *  | 10 | 10 | 5 | 10 |
 *  | 100 | 17 | 8 | 16 |
 *
 *  A package built without a vector size (\e n = 0, the constructor's default)
 *  uses \e n = 1: \f$\lambda_H = 4\f$, \f$\mu = 2\f$ (since 4.0; \f$\ln 0\f$ was
 *  converted to an unsigned integer, which is undefined behaviour).
 *
 *  \par Register defaults
 *  | Key | Type | Default set | Note |
 *  |---|---|---|---|
 *  | `fltvec.init.vectorsize` | UInt | \e n | Also set by Beagle::FltVec::Package. |
 *  | `ec.pop.size` | UIntArray | \f$\mu\f$ | See above; registered by the evolver and the initialization operator. |
 *  | `cma.mulambdaratio` | Float | 2.0 | Registered by Beagle::CMA::MuWCommaLambdaCMAFltVecOp (7.0 without the package). |
 *  The package registers no key itself: these defaults apply when an operator
 *  registers the key, which must happen after the package is added.
 *
 *  \sa Beagle::CMA::AlgoCMAES, Beagle::CMA::CMAHolder, Beagle::PackageAbstract
 */
class PackageCMAES : public PackageAbstract
{

public:

	//! CMA::PackageCMAES allocator type.
	typedef AllocatorT<PackageCMAES, Package::Alloc>
		Alloc;
	//! CMA::PackageCMAES handle type.
	typedef PointerT<PackageCMAES, Package::Handle>
		Handle;
	//! CMA::PackageCMAES bag type.
	typedef ContainerT<PackageCMAES, Package::Bag>
		Bag;

	explicit PackageCMAES(unsigned int inInitSize = 0);

	virtual void                 configure(System& ioSystem);
	virtual PackageAbstract::Bag listDependencies(void);

protected:

	unsigned int mInitSize;  //!< Size \e n of the float vectors, given to the constructor.
};

}
}

#endif // Beagle_CMA_PackageCMAES_hpp
