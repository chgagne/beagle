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
 *  \file   Beagle/CMA.hpp
 *  \brief  File to include to import all the classes of the CMA-ES library.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Includes Beagle/Core.hpp and every header of the CMA library (target
 *  `Beagle::CMA`), that is every class of the namespace Beagle::CMA.
 */

/*!
 *  \namespace Beagle::CMA
 *  \brief     Classes of the CMA-ES library: the covariance matrix adaptation
 *             evolution strategy on float vectors.
 *  \ingroup CMA
 */

/*!
 *  \defgroup CMA CMA-ES library
 *  \brief Covariance matrix adaptation evolution strategy (CMA-ES) on float vectors.
 *
 *  The CMA library (namespace Beagle::CMA, header Beagle/CMA.hpp, CMake target
 *  `Beagle::CMA`) implements the (\f$\mu_W\f$, \f$\lambda\f$)-CMA-ES of Hansen and
 *  Ostermeier (2001), with the weighted recombination, the rank-one and rank-\f$\mu\f$
 *  covariance updates and the parameter settings of Hansen's tutorial (October
 *  2004) and of his Matlab code `cmaes.m` of that period. Individuals are
 *  Beagle::FltVec::FloatVector genotypes of a fixed size \e n
 *  (`fltvec.init.vectorsize`), one vector per individual.
 *
 *  \par The algorithm in short
 *  CMA-ES samples each generation's \f$\lambda\f$ children from a multivariate
 *  normal distribution,
 *  \f[ x_k = m + \sigma\, B D z_k, \qquad z_k \sim N(0, I), \qquad k = 1, \ldots, \lambda, \f]
 *  where \f$m\f$ is the mean (the weighted mean of the selected parents),
 *  \f$\sigma\f$ the global step size and \f$C = B D^2 B^T\f$ the covariance matrix
 *  (\f$B\f$ holds its unit eigenvectors in columns, \f$D\f$ the square roots of its
 *  eigenvalues). After evaluation, the \f$\mu\f$ best children become the new
 *  parents and give the new mean; two evolution paths, \f$p_c\f$ and
 *  \f$p_\sigma\f$, accumulate the successive moves of the mean, and the
 *  covariance matrix and step size are adapted from them (see
 *  Beagle::CMA::MuWCommaLambdaCMAFltVecOp for the equations). No step size is
 *  stored in the individuals: the whole strategy state is held, one entry per
 *  deme, by the system component Beagle::CMA::CMAHolder.
 *
 *  \par How the classes work together
 *  - Beagle::CMA::PackageCMAES adds the library to a system: it registers the
 *    classes in the factory, adds the Beagle::CMA::CMAHolder component, sets the
 *    default concepts (algorithm, initialization, mutation, termination) and the
 *    default population size from \e n.
 *  - Beagle::CMA::InitCMAFltVecOp initializes each deme with a single individual,
 *    the starting mean.
 *  - Beagle::CMA::MuWCommaLambdaCMAFltVecOp, a replacement strategy, computes the
 *    mean of the parents, has its breeder tree produce the \f$\lambda\f$ children
 *    from that mean, keeps the \f$\mu\f$ best and updates the strategy state.
 *  - Beagle::CMA::MutationCMAFltVecOp (pseudo-random draws) or
 *    Beagle::CMA::MutationQRCMAFltVecOp (quasi-random draws), in that breeder
 *    tree, adds \f$\sigma B D z\f$ to a copy of the mean.
 *  - Beagle::CMA::TermCMAOp stops the evolution when the distribution has
 *    become degenerate or too small to move the mean.
 *  - Beagle::CMA::AlgoCMAES builds this evolver when no configuration file gives
 *    one.
 *
 *  \par
 *  A configuration file gives the same evolver as follows (from the maxfctfloat
 *  example, `maxfctfloat-cmaes.conf`):
 *  \code{.xml}
 *  <BootStrapSet>
 *    <CMA-InitCMAFltVecOp/>
 *    <MaxFctFloatEvalOp/>
 *    <StatsCalcFitnessSimpleOp/>
 *    <TermMaxGenOp/>
 *    <MilestoneWriteOp/>
 *  </BootStrapSet>
 *  <MainLoopSet>
 *    <CMA-MuWCommaLambdaCMAFltVecOp>
 *      <MaxFctFloatEvalOp>
 *        <CMA-MutationCMAFltVecOp>
 *          <SelectRandomOp/>
 *        </CMA-MutationCMAFltVecOp>
 *      </MaxFctFloatEvalOp>
 *    </CMA-MuWCommaLambdaCMAFltVecOp>
 *    <StatsCalcFitnessSimpleOp/>
 *    <TermMaxGenOp/>
 *    <TermMaxFitnessOp/>
 *    <CMA-TermCMAOp/>
 *    <MilestoneWriteOp/>
 *  </MainLoopSet>
 *  \endcode
 *
 *  \par Register parameters of the library
 *  | Key | Type | Default | Registered by |
 *  |---|---|---|---|
 *  | `cma.sigma` | Double | 0.5 | MuWCommaLambdaCMAFltVecOp, TermCMAOp: initial step size \f$\sigma_0\f$. |
 *  | `cma.mulambdaratio` | Float | 2.0 with the package (7.0 otherwise) | EC::MuCommaLambdaOp: \f$\lambda / \mu\f$. |
 *  | `cma.mutpb` | Double | 0.1 | EC::MutationOp: breeding probability of the CMA mutation. |
 *  | `cma.tolval` | Double | 1e-12 | TermCMAOp: tolerance on the step, relative to `cma.sigma`. |
 *  | `cma.tolcond` | Double | 1e14 | TermCMAOp: largest condition number of \f$C\f$. |
 *  The keys `ga.cmaes.*` of Open BEAGLE 4.0.0-alpha2 and earlier are legacy
 *  aliases of these keys (set by Beagle::CMA::PackageCMAES).
 *
 *  \par References
 *  Hansen, N. and Ostermeier, A. (2001). Completely Derandomized Self-Adaptation
 *  in Evolution Strategies. Evolutionary Computation, 9(2), pp. 159-195.
 *  Hansen, N. (2004). The CMA Evolution Strategy: A Tutorial, and the Matlab
 *  code `cmaes.m` of the same period.
 */

#ifndef Beagle_CMA_hpp
#define Beagle_CMA_hpp


// Beagle generic components

#include "Beagle/Core.hpp"

// CMA-ES library

#include "Beagle/CMA/AlgoCMAES.hpp"
#include "Beagle/CMA/CMAHolder.hpp"
#include "Beagle/CMA/InitCMAFltVecOp.hpp"
#include "Beagle/CMA/MutationCMAFltVecOp.hpp"
#include "Beagle/CMA/MutationQRCMAFltVecOp.hpp"
#include "Beagle/CMA/MuWCommaLambdaCMAFltVecOp.hpp"
#include "Beagle/CMA/PackageCMAES.hpp"
#include "Beagle/CMA/TermCMAOp.hpp"

#endif // Beagle_CMA_hpp
