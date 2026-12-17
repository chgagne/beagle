/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/ES/AlgoOneFifthRule.hpp
 *  \brief  Definition of the class ES::AlgoOneFifthRule.
 *  \author Christian Gagne
 *
 *  Declares Beagle::ES::AlgoOneFifthRule, the default algorithm of the ES package.
 */

#ifndef Beagle_ES_AlgoOneFifthRule_hpp
#define Beagle_ES_AlgoOneFifthRule_hpp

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
 *  \class Beagle::ES::AlgoOneFifthRule Beagle/ES/AlgoOneFifthRule.hpp "Beagle/ES/AlgoOneFifthRule.hpp"
 *  \brief Default algorithm of the ES package: a \f$(\mu+\lambda)\f$-ES with
 *    Gaussian mutation adapted by the 1/5th success rule.
 *  \ingroup ESF
 *  \ingroup Op
 *
 *  Beagle::ES::Package sets the factory concept `Algorithm` to this class
 *  (ES-AlgoOneFifthRule), so an evolver of a system that loads the ES package
 *  last starts from it when no configuration file gives the operators (see
 *  Beagle::Algorithm). It is meant for the classic (1+1)-ES of Rechenberg
 *  (1973), but it does not set the population size or the offspring ratio:
 *  with the defaults (`ec.pop.size` 100, `ec.mulambda.ratio` 7) a run is a
 *  (100+700)-ES, whose 700 children each update the 1/5th rule counters. A
 *  (1+1)-ES needs `ec.pop.size` = 1 and `ec.mulambda.ratio` = 1 in the
 *  configuration, as in the maxfctfloat example's `maxfctfloat-1+1-es.conf`.
 *  The package does not change these defaults because `ec.pop.size` is shared
 *  by the whole program.
 *
 *  \par Algorithm
 *  configure() empties the evolver's two operator sets and fills them as
 *  follows; a name in parentheses is the class the factory associates with that
 *  concept, the other names are fixed:
 *  \verbatim
    bootstrap set         main-loop set
    -------------         -------------
    (InitializationOp)    MuPlusLambdaOp
    (EvaluationOp)          ES-AdaptOneFifthRuleOp
    (StatsCalculateOp)        (EvaluationOp)
    (TerminationOp)             FltVec-MutationGaussianOp
    MilestoneWriteOp              SelectRandomOp
                          (MigrationOp)
                          (StatsCalculateOp)
                          (TerminationOp)
                          MilestoneWriteOp
    \endverbatim
 *  The indented names under MuPlusLambdaOp are its breeder tree. At each
 *  generation, Beagle::EC::MuPlusLambdaOp breeds
 *  \f$\lambda = \lceil \mu r \rceil\f$ children from the \f$\mu\f$ parents
 *  of the deme (\f$\mu\f$ = `ec.pop.size`, \f$r\f$ = `ec.mulambda.ratio`): each child is a random parent mutated by
 *  Gaussian noise of standard deviation `fltvec.mutgauss.sigma`, then evaluated;
 *  the \f$\mu\f$ best of parents and children survive.
 *  Beagle::ES::AdaptOneFifthRuleOp adapts the standard deviation every
 *  `es.adapt.period` children. The program must set the `EvaluationOp`
 *  concept; the initialization is the `InitializationOp` concept
 *  (FltVec-InitGaussianOp with the ES package alone).
 *
 *  \par Threading and life cycle
 *  Beagle::Evolver::initialize() calls configure() through
 *  Beagle::Evolver::configureDefaultAlgorithm(), before any configuration file is
 *  read: a file with its own `<BootStrapSet>` or `<MainLoopSet>` replaces the
 *  corresponding set. Before 4.0.0 the MuPlusLambdaOp was built but not added to
 *  the main loop, so the default algorithm did not breed.
 *
 *  \sa Beagle::ES::AdaptOneFifthRuleOp, Beagle::EC::MuPlusLambdaOp,
 *      Beagle::SAES::Algorithm
 */
class AlgoOneFifthRule : public Algorithm
{

public:

	//! AlgoOneFifthRule allocator type.
	typedef AllocatorT<AlgoOneFifthRule, Algorithm::Alloc> Alloc;
	//! AlgoOneFifthRule handle type.
	typedef PointerT<AlgoOneFifthRule, Algorithm::Handle> Handle;
	//! AlgoOneFifthRule bag type.
	typedef ContainerT<AlgoOneFifthRule, Algorithm::Bag> Bag;

	AlgoOneFifthRule(void);

	virtual void configure(Evolver& ioEvolver, System& ioSystem);
};

}
}

#endif // Beagle_ES_AlgoOneFifthRule_hpp
