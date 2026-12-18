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
 *  \file   Beagle/SAES/Algorithm.hpp
 *  \brief  Definition of the class SAES::Algorithm.
 *  \author Christian Gagne
 *
 *  Declares Beagle::SAES::Algorithm, the default algorithm of the SA-ES package.
 */

#ifndef Beagle_SAES_Algorithm_hpp
#define Beagle_SAES_Algorithm_hpp

#include <map>
#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace SAES
{


/*!
 *  \class Beagle::SAES::Algorithm Beagle/SAES/Algorithm.hpp "Beagle/SAES/Algorithm.hpp"
 *  \brief Default algorithm of the SA-ES package: a \f$(\mu,\lambda)\f$-ES with
 *    self-adaptive mutation and no recombination.
 *  \ingroup SAESF
 *  \ingroup Op
 *
 *  Beagle::SAES::Package sets the factory concept `Algorithm` to this class
 *  (SAES-Algorithm), so an evolver of a system that loads the SA-ES package
 *  last starts from it when no configuration file gives the operators (see
 *  Beagle::Algorithm).
 *
 *  \par Algorithm
 *  configure() empties the evolver's two operator sets and fills them as
 *  follows; a name in parentheses is the class the factory associates with that
 *  concept, the other names are fixed:
 *  \verbatim
    bootstrap set         main-loop set
    -------------         -------------
    (InitializationOp)    MuCommaLambdaOp
    (EvaluationOp)          (EvaluationOp)
    (StatsCalculateOp)        SAES-MutationOp
    (TerminationOp)             SelectRandomOp
    MilestoneWriteOp      (MigrationOp)
                          (StatsCalculateOp)
                          (TerminationOp)
                          MilestoneWriteOp
    \endverbatim
 *  The indented names under MuCommaLambdaOp are its breeder tree. At each
 *  generation, Beagle::EC::MuCommaLambdaOp breeds
 *  \f$\lambda = \lceil \mu r \rceil\f$ children from the \f$\mu\f$ parents of
 *  the deme (\f$\mu\f$ = `ec.pop.size`, \f$r\f$ = `ec.mulambda.ratio`): each
 *  child is a uniformly chosen parent mutated by Beagle::SAES::MutationOp, then
 *  evaluated. The \f$\mu\f$ best of the children and of the
 *  `ec.elite.keepsize` best parents (0 by default since 4.0.0, set by
 *  Beagle::SAES::Package: a plain comma strategy) replace the parents. The step sizes travel in the genotypes, so
 *  this selection is what adapts them. The defaults (`ec.pop.size` 100,
 *  `ec.mulambda.ratio` 7) give a (100,700)-ES. The program must set the
 *  `EvaluationOp` concept.
 *
 *  \par Threading and life cycle
 *  Beagle::Evolver::initialize() calls configure() through
 *  Beagle::Evolver::configureDefaultAlgorithm(), before any configuration file is
 *  read: a file with its own `<BootStrapSet>` or `<MainLoopSet>` replaces the
 *  corresponding set (every shipped maxfctes configuration does). Before 4.0.0
 *  the MuCommaLambdaOp was built but not added to the main loop, so the default
 *  algorithm did not breed.
 *
 *  \sa Beagle::SAES::MutationOp, Beagle::EC::MuCommaLambdaOp,
 *      Beagle::ES::AlgoOneFifthRule
 */
class Algorithm : public Beagle::Algorithm
{

public:

	//! Algorithm allocator type.
	typedef AllocatorT<Algorithm, Beagle::Algorithm::Alloc> Alloc;
	//! Algorithm handle type.
	typedef PointerT<Algorithm, Beagle::Algorithm::Handle> Handle;
	//! Algorithm bag type.
	typedef ContainerT<Algorithm, Beagle::Algorithm::Bag> Bag;

	Algorithm(void);

	virtual void configure(Evolver& ioEvolver, System& ioSystem);
};

}
}

#endif // Beagle_SAES_Algorithm_hpp
