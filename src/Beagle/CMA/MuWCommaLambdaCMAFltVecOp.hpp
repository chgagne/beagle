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
 *  \file   Beagle/CMA/MuWCommaLambdaCMAFltVecOp.hpp
 *  \brief  Definition of the class CMA::MuWCommaLambdaCMAFltVecOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::CMA::MuWCommaLambdaCMAFltVecOp, the replacement strategy that
 *  runs the CMA-ES selection and adaptation.
 */


#ifndef Beagle_GA_MuWCommaLambdaCMAFltVecOp_hpp
#define Beagle_GA_MuWCommaLambdaCMAFltVecOp_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Operator.hpp"
#include "Beagle/Core/ReplacementStrategyOp.hpp"
#include "Beagle/Core/Float.hpp"
#include "Beagle/Core/Matrix.hpp"
#include "Beagle/Core/Vector.hpp"

namespace Beagle
{
namespace CMA
{

/*!
 *  \class MuWCommaLambdaCMAFltVecOp Beagle/CMA/MuWCommaLambdaCMAFltVecOp.hpp "Beagle/CMA/MuWCommaLambdaCMAFltVecOp.hpp"
 *  \brief CMA-ES (\f$\mu_W\f$, \f$\lambda\f$) replacement strategy: samples children around the weighted mean and adapts the distribution.
 *  \ingroup CMA
 *  \ingroup Op
 *
 *  This operator is the core of the CMA library. It is a
 *  Beagle::EC::MuCommaLambdaOp whose breeder tree is fed with one individual,
 *  the mean of the search distribution, instead of the parents, and which, after
 *  selecting the \f$\mu\f$ best children, updates the strategy state of the deme
 *  (Beagle::CMA::CMAValues, kept in the Beagle::CMA::CMAHolder component). The
 *  breeder tree must sample the children from that state, which is what
 *  Beagle::CMA::MutationCMAFltVecOp and Beagle::CMA::MutationQRCMAFltVecOp do:
 *  \f$x_k = m + \sigma B D z_k\f$, \f$z_k \sim N(0, I)\f$. Between generations
 *  the deme holds the \f$\mu\f$ parents, best first.
 *
 *  \par Algorithm
 *  At each generation \e g, for each deme, operate() does the following, with
 *  \f$\mu\f$ = `ec.pop.size` (the deme's entry), \e n = `fltvec.init.vectorsize`
 *  and \f$\lambda = \lceil r \mu \rceil\f$, \e r = `cma.mulambdaratio`:
 *  -# Gets the deme's state. At generation 0 or 1, or if the deme has no entry
 *     yet, it is reset: \f$B = I\f$, \f$D = 1\f$, \f$p_c = p_\sigma = 0\f$ and
 *     \f$\sigma\f$ = `cma.sigma`.
 *  -# Computes the recombination weights and the variance effective selection
 *     mass,
 *     \f[ w_i = \frac{\ln(\mu + 1) - \ln i}{\sum_{j=1}^{\mu} (\ln(\mu + 1) - \ln j)}, \quad i = 1, \ldots, \mu,
 *         \qquad \mu_{\mathrm{eff}} = \frac{1}{\sum_i w_i^2}. \f]
 *     For \f$\mu = 1\f$, \f$w_1 = 1\f$ and \f$\mu_{\mathrm{eff}} = 1\f$.
 *  -# If the operator has a breeder tree (generateChildren()): sorts the deme,
 *     best first, and computes the mean \f$m = \sum_i w_i x_{i}\f$ of its
 *     individuals (or takes the individual itself when the deme holds one, as
 *     after Beagle::CMA::InitCMAFltVecOp), stored in the state's `mXmean`.
 *     The `ec.elite.keepsize` best individuals of the deme are kept, the others
 *     discarded, and \f$\lambda\f$ children are bred, each by a breeder branch
 *     drawn in proportion to its breeding probability, from a pool holding only
 *     a new individual with the mean. If a child's fitness is missing or
 *     invalid, operate() returns here (see "Without evaluation in the breeder
 *     tree" below).
 *  -# Sorts the deme (the kept individuals and the children), best first, and
 *     keeps the \f$\mu\f$ best, \f$x_{1:\lambda}, \ldots, x_{\mu:\lambda}\f$.
 *  -# Updates the state (updateValues()), as in Hansen's tutorial (2004) and
 *     `cmaes.m`, with the constants
 *     \f[ c_c = \frac{4}{n + 4}, \quad c_\sigma = \frac{\mu_{\mathrm{eff}} + 2}{n + \mu_{\mathrm{eff}} + 3}, \quad
 *         d_\sigma = 1 + 2 \max\left(0, \sqrt{\frac{\mu_{\mathrm{eff}} - 1}{n + 1}} - 1\right) + c_\sigma, \f]
 *     \f[ \mu_{\mathrm{cov}} = \mu_{\mathrm{eff}}, \quad
 *         c_{\mathrm{cov}} = \frac{1}{\mu_{\mathrm{cov}}} \frac{2}{(n + 1.414)^2}
 *         + \left(1 - \frac{1}{\mu_{\mathrm{cov}}}\right) \min\left(1, \frac{2 \mu_{\mathrm{eff}} - 1}{(n + 2)^2 + \mu_{\mathrm{eff}}}\right), \quad
 *         \chi_n = \sqrt{n} \left(1 - \frac{1}{4n} + \frac{1}{21 n^2}\right): \f]
 *     \f[ m' = \sum_{i=1}^{\mu} w_i x_{i:\lambda}, \qquad \bar{z} = D^{-1} B^T \frac{m' - m}{\sigma}, \f]
 *     \f[ p_\sigma \leftarrow (1 - c_\sigma) p_\sigma + \sqrt{c_\sigma (2 - c_\sigma) \mu_{\mathrm{eff}}}\, B \bar{z}, \f]
 *     \f[ h_\sigma = 1 \text{ if } \frac{\| p_\sigma \|}{\sqrt{1 - (1 - c_\sigma)^{2g}}} < \left(1.5 + \frac{1}{n - 0.5}\right) \chi_n, \text{ else } 0, \f]
 *     \f[ p_c \leftarrow (1 - c_c) p_c + h_\sigma \sqrt{c_c (2 - c_c) \mu_{\mathrm{eff}}}\, \frac{m' - m}{\sigma}, \f]
 *     \f[ C \leftarrow \left(1 - c_{\mathrm{cov}} + (1 - h_\sigma) \frac{c_{\mathrm{cov}} c_c (2 - c_c)}{\mu_{\mathrm{cov}}}\right) C
 *         + \frac{c_{\mathrm{cov}}}{\mu_{\mathrm{cov}}} p_c p_c^T
 *         + c_{\mathrm{cov}} \left(1 - \frac{1}{\mu_{\mathrm{cov}}}\right) \sum_{i=1}^{\mu} w_i y_i y_i^T,
 *         \quad y_i = \frac{x_{i:\lambda} - m}{\sigma}, \f]
 *     \f[ \sigma \leftarrow \sigma \exp\left(\frac{c_\sigma}{d_\sigma} \left(\frac{\| p_\sigma \|}{\chi_n} - 1\right)\right), \f]
 *     with \f$C = B D^2 B^T\f$ before the update and the old \f$\sigma\f$ in
 *     \f$\bar{z}\f$, \f$p_c\f$ and \f$y_i\f$. \f$C\f$ is made symmetric and
 *     decomposed again into \f$B\f$ and \f$D\f$ (Beagle::CMA::CMAValues::decompose()).
 *
 *  \par
 *  The new mean \f$m'\f$ is not stored: the next generation computes it again
 *  from the deme, which holds the same \f$\mu\f$ individuals in the same order.
 *  The generation number \e g in \f$h_\sigma\f$ counts the updates, since the
 *  first one happens at generation 1.
 *
 *  \par Departures from the reference
 *  - **Elitism.** None by default: since 4.0.0 this operator registers
 *    `ec.elite.keepsize` with a default of 0 (pure comma selection, as in the
 *    reference). A configuration can still set it: the best parents then
 *    compete with the children for the \f$\mu\f$ places, and one that survives
 *    is weighted in \f$m'\f$ and in the covariance update like a child. Before
 *    4.0.0 the default was the 1 of Beagle::EC::MuCommaLambdaOp, so the shipped
 *    configurations kept the best parent.
 *  - **Bounds.** The mutation clamps the children to [`fltvec.float.minvalue`,
 *    `fltvec.float.maxvalue`], and the update uses the clamped vectors.
 *  - **Population size.** \f$\lambda\f$ follows from \f$\mu\f$ and the ratio,
 *    not the reverse; see Beagle::CMA::PackageCMAES for the defaults.
 *  - **Starting mean.** With an initial deme of several individuals, the first
 *    mean is their weighted mean, ranked by fitness, which requires a deme of
 *    \f$\mu\f$ individuals (the weights are indexed by rank).
 *
 *  \par Without evaluation in the breeder tree
 *  The usual breeder tree (see the XML example) evaluates each child as it is
 *  bred. The operator can also be split in two, as in
 *  `maxfctfloat-cmaes-non-breeder.conf`: a first instance with a breeder tree
 *  that only selects and mutates, an evaluation operator, then a second
 *  instance with no breeder tree. The first one breeds and returns at step 3,
 *  since the children have no valid fitness; the second one skips step 3 and
 *  does the selection and the update. At generation 1 both instances reset the
 *  state at step 1, which is harmless since nothing changes it in between.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `cma.sigma` | Double | 0.5 | Initial step size \f$\sigma_0\f$, applied when the state is reset. |
 *  | `fltvec.float.maxvalue` | DoubleArray | DBL_MAX | Upper bounds of the vector elements, used by the CMA mutation (not by this operator). |
 *  | `fltvec.float.minvalue` | DoubleArray | -DBL_MAX | Lower bounds, likewise. |
 *  | `ec.elite.keepsize` | UInt | 0 | Number of best parents that compete with the children; at most the deme size. |
 *  The default of `ec.elite.keepsize` is the one of the first operator that
 *  registers the key: 0 when this operator comes first, 1 when a
 *  Beagle::EC::GenerationalOp, Beagle::EC::SteadyStateOp or
 *  Beagle::EC::MuCommaLambdaOp registered it before (for example from a
 *  `beagle.conf` read before the configuration file), and 0 for such an
 *  operator registered after this one in the same system. A value set in a
 *  configuration file or on the command line applies in every case.
 *  Beagle::EC::MuCommaLambdaOp registers the
 *  ratio \f$\lambda / \mu\f$ under the name given to the constructor,
 *  `cma.mulambdaratio` by default (Float, 7.0; 2.0 when Beagle::CMA::PackageCMAES
 *  is used); the ratio must be at least 1, and the elitism size at most the
 *  deme size. The operator also reads `ec.pop.size` and
 *  `fltvec.init.vectorsize`, which other operators register.
 *
 *  \par XML
 *  The element holds the breeder tree, read the Beagle::ReplacementStrategyOp
 *  way; the optional attribute `ratio_name` gives the register key of the ratio
 *  (default `cma.mulambdaratio`):
 *  \code{.xml}
 *  <CMA-MuWCommaLambdaCMAFltVecOp>
 *    <MaxFctFloatEvalOp>
 *      <CMA-MutationCMAFltVecOp>
 *        <SelectRandomOp/>
 *      </CMA-MutationCMAFltVecOp>
 *    </MaxFctFloatEvalOp>
 *  </CMA-MuWCommaLambdaCMAFltVecOp>
 *  \endcode
 *  The selection operator at the leaf always draws the mean, the only
 *  individual of its pool.
 *
 *  \par Threading and life cycle
 *  Children are bred with Beagle::ReplacementStrategyOp::breedOffspring(): one
 *  after the other, on the thread that processes the deme, without OpenMP; in
 *  parallel in an OpenMP build whose breeder tree allows it (not when it holds
 *  Beagle::ES::AdaptOneFifthRuleOp, which updates shared counters). The strategy state lives in the CMAHolder component, which milestones
 *  save; a restart after generation 1 continues with the saved state.
 *
 *  \par Reference
 *  Hansen, N. and Ostermeier, A. (2001). Completely Derandomized Self-Adaptation
 *  in Evolution Strategies. Evolutionary Computation, 9(2), pp. 159-195.
 *  Hansen, N. (2004). The CMA Evolution Strategy: A Tutorial, and the Matlab code
 *  `cmaes.m` of the same period.
 *
 *  \sa Beagle::CMA::MutationCMAFltVecOp, Beagle::CMA::CMAHolder,
 *      Beagle::CMA::TermCMAOp, Beagle::EC::MuCommaLambdaOp
 */
class MuWCommaLambdaCMAFltVecOp : public EC::MuCommaLambdaOp
{

public:

	//! MuWCommaLambdaCMAFltVecOp allocator type.
	typedef AllocatorT<MuWCommaLambdaCMAFltVecOp, EC::MuCommaLambdaOp::Alloc>
		Alloc;
	//! MuWCommaLambdaCMAFltVecOp handle type.
	typedef PointerT<MuWCommaLambdaCMAFltVecOp, EC::MuCommaLambdaOp::Handle>
		Handle;
	//! MuWCommaLambdaCMAFltVecOp bag type.
	typedef ContainerT<MuWCommaLambdaCMAFltVecOp, EC::MuCommaLambdaOp::Bag>
		Bag;

	explicit MuWCommaLambdaCMAFltVecOp(std::string inLMRatioName = "cma.mulambdaratio",
	                                   std::string inName = "CMA-MuWCommaLambdaCMAFltVecOp");
	//! Destructor.
	virtual ~MuWCommaLambdaCMAFltVecOp()
	{ }

	virtual void registerParams(System& ioSystem);
	virtual void operate(Deme& ioDeme, Context& ioContext);

protected:

	virtual void       generateChildren(Deme&         ioDeme,
	                                    Context&      ioContext,
	                                    unsigned int  inNbChildren,
	                                    unsigned int  inN,
	                                    CMAValues&    ioCMAValues,
	                                    const Vector& inSelectionWeights) const;
	virtual double     generateSelectionWeights(unsigned int inPopSize,
	                                            Vector&      outSelectionWeights) const;
	virtual CMAValues& getCMAValues(unsigned int inIndex,
	                                unsigned int inN,
	                                Context&     ioContext) const;
	virtual void       updateValues(Deme&         ioDeme,
	                                Context&      ioContext,
	                                unsigned int  inN,
	                                double        inMuEff,
	                                const Vector& inSelectionWeights,
	                                CMAValues&    ioCMAValues) const;

	Double::Handle      mSigma;       //!< Initial step size (`cma.sigma`).
	DoubleArray::Handle mMaxValue;    //!< Upper bounds (`fltvec.float.maxvalue`); registered, not used here.
	DoubleArray::Handle mMinValue;    //!< Lower bounds (`fltvec.float.minvalue`); registered, not used here.
};

}
}

#endif // Beagle_GA_MuWCommaLambdaCMAFltVecOp_hpp
