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
 *  \file   Beagle/SAES.hpp
 *  \brief  File to include to import the SA-ES library.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Includes Beagle/Core.hpp, Beagle/EC.hpp and every header of the SA-ES library
 *  (target `Beagle::SAES`), that is every class of the namespace Beagle::SAES.
 */

/*!
 *  \namespace Beagle::SAES
 *  \brief     Classes of the self-adaptive evolution strategy library: vectors of
 *             (value, step size) pairs and their operators.
 *  \ingroup SAESF
 */

/*!
 *  \defgroup SAESF Self-Adaptive Evolution Strategy Framework
 *  \brief Anisotropic self-adaptive evolution strategy (SA-ES): each value
 *    carries its own mutation step size, which evolves with it.
 *
 *  The SA-ES library (namespace Beagle::SAES, header Beagle/SAES.hpp, CMake
 *  target `Beagle::SAES`) implements the self-adaptive evolution strategy of
 *  Schwefel (1981) with one step size per variable (the "anisotropic" or
 *  uncorrelated-mutations variant, \f$n_\sigma = n\f$). Unlike the ES library
 *  (Beagle::ES), where one register entry holds the step size of the whole
 *  population and the 1/5th rule adapts it, here each individual carries its step
 *  sizes in its genotype: they are mutated before the values they control, and
 *  selection keeps the step sizes that produced good children.
 *
 *  \par Representation
 *  The genotype is a Beagle::SAES::PairVector, a vector of Beagle::SAES::Pair
 *  \f$(x_i, \sigma_i)\f$, the value and its strategy parameter (standard
 *  deviation of its mutation). In a milestone or seed file it is written as
 *  \code{.xml}
 *  <Genotype type="SAES-PairVector" size="2">(0.5,1)/(-1.25,0.75)</Genotype>
 *  \endcode
 *
 *  \par Operators
 *  - Beagle::SAES::InitializationOp draws each value from
 *    \f$N(\mu_i, \sigma_{\mathrm{init},i}^2)\f$ and sets its strategy to
 *    \f$\sigma_{\mathrm{init},i}\f$; Beagle::SAES::InitializationQROp does the
 *    same from a quasi-random sequence.
 *  - Beagle::SAES::MutationOp first updates the strategies with the log-normal
 *    rule, then adds Gaussian noise of the new standard deviations to the
 *    values; Beagle::SAES::MutationQROp does the same with quasi-random draws.
 *  - Beagle::SAES::RecombinationOp and Beagle::SAES::RecombinationWeightedOp
 *    average both the values and the strategies of several parents (plain or
 *    rank-weighted mean).
 *  - Beagle::SAES::Algorithm, the default algorithm of the package, is a
 *    \f$(\mu,\lambda)\f$-ES with mutation only.
 *
 *  \par
 *  A typical breeder tree, under a Beagle::EC::MuCommaLambdaOp, recombines
 *  parents, mutates the child and evaluates it (the maxfctes example's
 *  `maxfctes-recombination.conf`):
 *  \code{.xml}
 *  <MuCommaLambdaOp>
 *    <MaxFctESEvalOp>
 *      <SAES-MutationOp>
 *        <SAES-RecombinationOp/>
 *      </SAES-MutationOp>
 *    </MaxFctESEvalOp>
 *  </MuCommaLambdaOp>
 *  \endcode
 *
 *  \par Factory names and default concepts
 *  Beagle::SAES::Package depends on Beagle::EC::Package. It adds the classes of
 *  the library under their full names (`Beagle::SAES::MutationOp`) and short
 *  names (`SAES-MutationOp`), plus the names of Open BEAGLE 4.0.0-alpha2 and
 *  earlier as legacy aliases, and sets the concepts `Algorithm`
 *  (SAES-Algorithm), `Genotype` (SAES-PairVector), `InitializationOp`
 *  (SAES-InitializationOp), `MutationOp` (SAES-MutationOp) and `SelectionOp`
 *  (SelectRandomOp). The vector size, `saes.init.vectorsize`, is given to the
 *  package's constructor.
 */

#ifndef Beagle_SAES_hpp
#define Beagle_SAES_hpp


// Beagle generic components

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"

// SA-ES framework
#include "Beagle/SAES/Algorithm.hpp"
#include "Beagle/SAES/InitializationOp.hpp"
#include "Beagle/SAES/InitializationQROp.hpp"
#include "Beagle/SAES/MutationOp.hpp"
#include "Beagle/SAES/MutationQROp.hpp"
#include "Beagle/SAES/Package.hpp"
#include "Beagle/SAES/PairVector.hpp"
#include "Beagle/SAES/RecombinationOp.hpp"
#include "Beagle/SAES/RecombinationWeightedOp.hpp"

#endif // Beagle_SAES_hpp
