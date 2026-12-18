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
 *  \file   Beagle/ES.hpp
 *  \brief  File to include to import the ES library.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Includes Beagle/Core.hpp, Beagle/EC.hpp, Beagle/FltVec.hpp and every header
 *  of the ES library (target `Beagle::ES`), that is every class of the namespace
 *  Beagle::ES.
 */

/*!
 *  \namespace Beagle::ES
 *  \brief     Classes of the evolution strategies library on float vectors: the
 *             1/5th success rule and intermediate recombination.
 *  \ingroup ESF
 */

/*!
 *  \defgroup ESF Evolution Strategies Framework
 *  \brief Evolution strategies on float vectors: the 1/5th success rule and
 *    intermediate recombination.
 *
 *  The ES library (namespace Beagle::ES, header Beagle/ES.hpp, CMake target
 *  `Beagle::ES`) adds to the float vector library (Beagle::FltVec) what an
 *  evolution strategy needs beyond Gaussian mutation. Its individuals are
 *  ordinary Beagle::FltVec::FloatVector genotypes: unlike the self-adaptive ES
 *  library (Beagle::SAES), they carry no strategy parameters, and the mutation
 *  step size is one global register entry, `fltvec.mutgauss.sigma`, that every
 *  Beagle::FltVec::MutationGaussianOp of the system reads.
 *
 *  The library holds:
 *  - Beagle::ES::AdaptOneFifthRuleOp, a breeder operator that adapts
 *    `fltvec.mutgauss.sigma` with Rechenberg's 1/5th success rule;
 *  - Beagle::ES::AlgoOneFifthRule, the default algorithm of the package: a
 *    \f$(\mu+\lambda)\f$-ES whose breeder tree applies that rule to Gaussian
 *    mutation;
 *  - Beagle::ES::RecombinationOp and Beagle::ES::RecombinationWeightedOp,
 *    intermediate recombination of several float vectors (plain or
 *    rank-weighted mean);
 *  - Beagle::ES::Package, which adds them to the factory.
 *
 *  \par A (1+1)-ES with the 1/5th rule
 *  The classic (1+1)-ES of Rechenberg (1973) keeps one parent, makes one mutated
 *  child per generation, keeps the better of the two, and adapts the step size
 *  from the observed success rate. With this library it is a
 *  Beagle::EC::MuPlusLambdaOp whose breeder tree is, from the root to the leaf,
 *  AdaptOneFifthRuleOp, the evaluation operator, Gaussian mutation and a
 *  selection operator, with `ec.pop.size` and `ec.mulambda.ratio` both set to 1
 *  (the maxfctfloat example's `maxfctfloat-1+1-es.conf`):
 *  \code{.xml}
 *  <MuPlusLambdaOp>
 *    <ES-AdaptOneFifthRuleOp>
 *      <MaxFctFloatEvalOp>
 *        <FltVec-MutationGaussianOp>
 *          <SelectRandomOp/>
 *        </FltVec-MutationGaussianOp>
 *      </MaxFctFloatEvalOp>
 *    </ES-AdaptOneFifthRuleOp>
 *  </MuPlusLambdaOp>
 *  \endcode
 *  Beagle::ES::AlgoOneFifthRule builds the same tree, but leaves the population
 *  size and the ratio at their defaults (see its class description).
 *
 *  \par Factory names and default concepts
 *  Beagle::ES::Package depends on Beagle::EC::Package and Beagle::FltVec::Package.
 *  It adds its classes under their full names (`Beagle::ES::RecombinationOp`)
 *  and short names (`ES-RecombinationOp`), plus the names of Open BEAGLE
 *  4.0.0-alpha2 and earlier as legacy aliases, and sets the concepts `Algorithm`
 *  (ES-AlgoOneFifthRule), `Genotype` (FltVec-FloatVector), `InitializationOp`
 *  (FltVec-InitGaussianOp), `MutationOp` (FltVec-MutationGaussianOp) and
 *  `SelectionOp` (SelectRandomOp).
 */

#ifndef Beagle_ES_hpp
#define Beagle_ES_hpp


// Basic frameworks
#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"

// Float vector framework
#include "Beagle/FltVec.hpp"

// ES framework
#include "Beagle/ES/AdaptOneFifthRuleOp.hpp"
#include "Beagle/ES/AlgoOneFifthRule.hpp"
#include "Beagle/ES/Package.hpp"
#include "Beagle/ES/RecombinationOp.hpp"
#include "Beagle/ES/RecombinationWeightedOp.hpp"

#endif // Beagle_ES_hpp
