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
 *  \file   Beagle/CMA/AlgoCMAES.hpp
 *  \brief  Definition of the class CMA::AlgoCMAES.
 *  \author Christian Gagne
 *
 *  Declares Beagle::CMA::AlgoCMAES, the default CMA-ES algorithm, which fills an
 *  evolver's operator sets.
 */

#ifndef Beagle_CMA_AlgoCMAES_hpp
#define Beagle_CMA_AlgoCMAES_hpp

#include <map>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Algorithm.hpp"


namespace Beagle
{

namespace CMA
{

/*!
 *  \class AlgoCMAES Beagle/CMA/AlgoCMAES.hpp "Beagle/CMA/AlgoCMAES.hpp"
 *  \brief Default algorithm of the CMA library: builds a CMA-ES evolver.
 *  \ingroup CMA
 *  \ingroup Op
 *
 *  Beagle::CMA::PackageCMAES makes this class the factory's `Algorithm` concept.
 *  Beagle::Evolver::initialize() calls configure() before it reads the
 *  configuration files; configure() replaces the evolver's bootstrap and
 *  main-loop sets by the following ones:
 *  \verbatim
    bootstrap set                      main-loop set
    <InitializationOp concept>         CMA-MuWCommaLambdaCMAFltVecOp
    <EvaluationOp concept>               <EvaluationOp concept>        (breeder tree)
    <StatsCalculateOp concept>             CMA-MutationCMAFltVecOp
    <TerminationOp concept>                  SelectRandomOp
    MilestoneWriteOp                   <MigrationOp concept>
                                       <StatsCalculateOp concept>
                                       <TerminationOp concept>
                                       MilestoneWriteOp
    \endverbatim
 *  The operators named by concept are the classes the factory associates with
 *  these concepts when configure() runs; with the CMA package, the
 *  initialization is Beagle::CMA::InitCMAFltVecOp and the termination operator
 *  is Beagle::CMA::TermCMAOp. The replacement strategy, the mutation, the
 *  selection and the milestone writer are fixed by name; the mutation is the
 *  pseudo-random one even when Beagle::CMA::MutationQRCMAFltVecOp is available.
 *  The breeder tree draws its parent with SelectRandomOp from a pool that holds
 *  only the mean individual (see Beagle::CMA::MuWCommaLambdaCMAFltVecOp), so
 *  each child is a mutated copy of the mean.
 *
 *  Only the `TerminationOp` concept stops the evolution: with the CMA package
 *  that is Beagle::CMA::TermCMAOp alone, without a generation limit. An
 *  `<Evolver>` element in a configuration file read afterwards replaces these
 *  sets.
 *
 *  \sa Beagle::CMA::PackageCMAES, Beagle::Algorithm, Beagle::Evolver
 */
class AlgoCMAES : public Algorithm
{

public:

	//! AlgoCMAES allocator type.
	typedef AllocatorT<AlgoCMAES, Algorithm::Alloc> Alloc;
	//! AlgoCMAES handle type.
	typedef PointerT<AlgoCMAES, Algorithm::Handle> Handle;
	//! AlgoCMAES bag type.
	typedef ContainerT<AlgoCMAES, Algorithm::Bag> Bag;

	AlgoCMAES(void);

	virtual void configure(Evolver& ioEvolver, System& ioSystem);
};

}
}

#endif // Beagle_CMA_AlgoCMAES_hpp
