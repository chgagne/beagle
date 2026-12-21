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
 *  \file   Beagle/ES/AdaptOneFifthRuleOp.hpp
 *  \brief  Definition of the class ES::AdaptOneFifthRuleOp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::ES::AdaptOneFifthRuleOp, the breeder operator that adapts the
 *  Gaussian mutation step size with the 1/5th success rule.
 */

#ifndef Beagle_ES_AdaptOneFifthRuleOp_hpp
#define Beagle_ES_AdaptOneFifthRuleOp_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec.hpp"


namespace Beagle
{

namespace ES
{

/*!
 *  \class AdaptOneFifthRuleOp Beagle/ES/AdaptOneFifthRuleOp.hpp "Beagle/ES/AdaptOneFifthRuleOp.hpp"
 *  \brief Breeder operator that adapts the Gaussian mutation step size with the
 *    1/5th success rule.
 *  \ingroup ESF
 *  \ingroup Op
 *
 *  AdaptOneFifthRuleOp produces no individual itself: it sits in a breeder tree
 *  above a subtree that selects a parent, mutates it with
 *  Beagle::FltVec::MutationGaussianOp and evaluates the child, and it watches
 *  the outcome. From the share of mutations that improve on their parent, it
 *  enlarges or shrinks the standard deviation `fltvec.mutgauss.sigma` that the
 *  Gaussian mutation reads from the register. The usual tree, under a
 *  Beagle::EC::MuPlusLambdaOp, is
 *  \verbatim
    MuPlusLambdaOp
      ES-AdaptOneFifthRuleOp        compares the child with its parent, adapts sigma
        (evaluation operator)       evaluates the mutated child
          FltVec-MutationGaussianOp mutates with N(0, sigma) per component
            SelectRandomOp          picks the parent
    \endverbatim
 *  Beagle::ES::AlgoOneFifthRule builds this tree. The operator can only be used
 *  as a breeder: operate() throws.
 *
 *  \par Algorithm
 *  The rule follows Rechenberg (1973) and Schwefel (1981): if more than one
 *  mutation in five succeeds, the step size is too small and grows; if fewer
 *  succeed, it is too large and shrinks. Each call to breed():
 *  -# asks the child subtree for an individual;
 *  -# if the child or the parent has no fitness object (NULL handle), returns
 *     the child without counting anything (since 4.0 for the parent, whose
 *     handle was dereferenced unchecked);
 *  -# otherwise counts one mutation in `es.adapt.count` and, if the child's
 *     fitness is strictly better than the parent's (Beagle::Fitness::isLess() of
 *     the parent against the child), one success in `es.adapt.success`;
 *  -# once `es.adapt.count` reaches `es.adapt.period`, computes the success rate
 *     \f$p_s = \mathrm{success} / \mathrm{count}\f$ of that period and updates
 *     every element of `fltvec.mutgauss.sigma` with the factor
 *     \f$\alpha\f$ = `es.adapt.alpha`:
 *     \f[ \sigma \leftarrow \begin{cases} \sigma / \alpha & \text{if } p_s > 1/5,\\
 *         \sigma \cdot \alpha & \text{if } p_s < 1/5,\\
 *         \sigma & \text{if } p_s = 1/5, \end{cases} \f]
 *     then resets both counters to 0.
 *
 *  \par
 *  The parent is the individual of the breeding pool at
 *  Beagle::Context::getIndividualIndex(), the index that the last selection
 *  operator of the subtree recorded in the context. With a single selection under
 *  a mutation, as above, that is the mutated parent; with several selections (a
 *  recombination in the subtree) it is the last one selected. The child must be
 *  evaluated by the subtree: a mutated child that is not evaluated has an invalid
 *  fitness, which Beagle::EC::FitnessSimple never ranks above a valid one, so
 *  every such mutation counts as a failure. A child equal in fitness to its
 *  parent is a failure too.
 *
 *  \par
 *  With \f$\alpha < 1\f$ (the default 0.85), \f$\sigma/\alpha\f$ enlarges the step.
 *  breed() throws a Beagle::ValidationException if \f$\alpha\f$ is not in ]0,1[
 *  (since 4.0; a value above 1 inverted the rule). Since 4.0.0 the counters reset at every period and sigma can
 *  shrink after a period without success; earlier versions never reset them and
 *  adapted only after a success.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `es.adapt.period` | UInt | 10 | Number of mutations observed before each adaptation. |
 *  | `es.adapt.success` | UInt | 0 | Successes counted in the current period (state of the rule; do not set). |
 *  | `es.adapt.count` | UInt | 0 | Mutations counted in the current period (state of the rule; do not set). |
 *  | `es.adapt.alpha` | Double | 0.85 | Adaptation factor \f$\alpha\f$, in ]0,1[. |
 *  | `fltvec.mutgauss.sigma` | DoubleArray | 0.1 | Standard deviation of the Gaussian mutation, adapted by the operator; the key is a constructor argument. |
 *  `fltvec.mutgauss.sigma` is the entry that Beagle::FltVec::MutationGaussianOp
 *  registers under the same name; whichever operator registers it first sets the
 *  default (both use 0.1). Since the counters and sigma are register entries,
 *  they are written in milestones, and a restarted run continues the current
 *  period with the adapted sigma.
 *
 *  \par XML
 *  The element has an optional attribute `mutgausssigma`, the register key of the
 *  adapted standard deviation (default `fltvec.mutgauss.sigma`), and one child,
 *  the subtree that breeds the child:
 *  \code{.xml}
 *  <ES-AdaptOneFifthRuleOp mutgausssigma="fltvec.mutgauss.sigma">
 *    <MaxFctFloatEvalOp>
 *      <FltVec-MutationGaussianOp>
 *        <SelectRandomOp/>
 *      </FltVec-MutationGaussianOp>
 *    </MaxFctFloatEvalOp>
 *  </ES-AdaptOneFifthRuleOp>
 *  \endcode
 *  The key must match the one the mutation operator of the subtree reads.
 *
 *  \par Threading and life cycle
 *  The counters and sigma are shared register entries, updated without locking.
 *  The operator keeps the default Beagle::BreederOp::isBreedParallelSafe()
 *  (false), so a replacement strategy whose breeder tree holds it breeds its
 *  children one after the other in the calling thread
 *  (Beagle::ReplacementStrategyOp::breedOffspring()), in every
 *  `BEAGLE_OMP_MODE`; breeding them from several threads would race on the
 *  counters.
 *
 *  \sa Beagle::ES::AlgoOneFifthRule, Beagle::FltVec::MutationGaussianOp,
 *      Beagle::EC::MuPlusLambdaOp
 */
class AdaptOneFifthRuleOp : public BreederOp
{

public:

	//! ES::AdaptOneFifthRuleOp allocator type.
	typedef AllocatorT<AdaptOneFifthRuleOp, BreederOp::Alloc>
		Alloc;
	//! ES::AdaptOneFifthRuleOp handle type.
	typedef PointerT<AdaptOneFifthRuleOp, BreederOp::Handle>
		Handle;
	//! ES::AdaptOneFifthRuleOp bag type.
	typedef ContainerT<AdaptOneFifthRuleOp, BreederOp::Bag>
		Bag;

	explicit AdaptOneFifthRuleOp(std::string inSigmaName = "fltvec.mutgauss.sigma",
	                             std::string inName = "ES-AdaptOneFifthRuleOp");
	//! Destructor.
	virtual ~AdaptOneFifthRuleOp()
	{ }

	virtual Individual::Handle breed(Individual::Bag&           inBreedingPool,
	                                 const BreederNode::Handle& inChild,
	                                 Context&                   ioContext) override;
	virtual double             getBreedingProba(const BreederNode::Handle& inChild) override;
	virtual void               operate(Deme& ioDeme, Context& ioContext) override;
	virtual void               readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem) override;
	virtual void               registerParams(System& ioSystem) override;
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const override;

protected:

	UInt::Handle        mAdaptationPeriod;      //!< Adaptation period (`es.adapt.period`).
	UInt::Handle        mSuccessCount;          //!< Successes in the current period (`es.adapt.success`).
	UInt::Handle        mMutationsCount;        //!< Mutations in the current period (`es.adapt.count`).
	Double::Handle      mSigmaAdaptFactor;      //!< Adaptation factor alpha (`es.adapt.alpha`).
	DoubleArray::Handle mMutateGaussSigma;      //!< Adapted standard deviations, shared with the Gaussian mutation.
	std::string         mMutateGaussSigmaName;  //!< Register key of the adapted standard deviations.
};

}
}

#endif // Beagle_ES_AdaptOneFifthRuleOp_hpp
