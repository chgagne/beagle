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
 *  \file   Beagle/EC/AdaptBreedingProbaOp.hpp
 *  \brief  Definition of class AdaptBreedingProbaOp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::EC::AdaptBreedingProbaOp, a breeder operator that chooses
 *  between its child variation operators with probabilities it adapts during the
 *  run.
 */


#ifndef Beagle_EC_AdaptBreedingProbaOp_hpp
#define Beagle_EC_AdaptBreedingProbaOp_hpp

#include <string>

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class AdaptBreedingProbaOp Beagle/EC/AdaptBreedingProbaOp.hpp "Beagle/EC/AdaptBreedingProbaOp.hpp"
 *  \brief Breeder that chooses among its child variation operators with adapted probabilities.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  AdaptBreedingProbaOp sits in a breeder tree above two or more variation
 *  branches (typically several mutation operators). Each call to breed() picks
 *  one child branch at random and returns the individual it breeds; the
 *  probabilities of the choice start from the children's own breeding
 *  probabilities and then move towards the branches whose offspring improve on
 *  their parent more often. It is a breeder only: operate() throws.
 *
 *  \par Algorithm
 *  Let the children be numbered \e i = 0, 1, ... in sibling order, with
 *  probability \f$p_i\f$, variation count \f$n_i\f$ and success count \f$s_i\f$.
 *  -# **Initialization.** On the first call (when `ec.adaptbreed.proba` is
 *     empty), \f$p_i\f$ is set to the child's getBreedingProba(), divided by
 *     the sum over all children so that the \f$p_i\f$ sum to 1, and every
 *     \f$n_i\f$ and \f$s_i\f$ is set to 0.
 *  -# **Choice.** A number \e u is drawn uniformly in [0, 1); the chosen child is
 *     the first \e i with \f$u \le p_0 + \dots + p_i\f$, or the last child if
 *     rounding leaves the sum of all the \f$p_i\f$ below \e u. It breeds the
 *     individual that is returned.
 *  -# **Success.** \f$n_i\f$ is incremented; \f$s_i\f$ is incremented too if the
 *     parent's fitness is less than the offspring's (Beagle::Fitness::isLess(),
 *     so "better" follows the fitness type). The parent is the individual of the
 *     breeding pool at the context's individual index, which the last selection
 *     operator under the chosen branch has set (for a crossover, the first
 *     parent). A simple fitness that is invalid compares as neither less nor
 *     greater, so the offspring must be evaluated inside the branch, for
 *     example with an evaluation operator between this operator and the
 *     variation operator; otherwise no variation ever counts as a success. An
 *     offspring or a parent with no fitness counts as no success.
 *  -# **Adaptation.** When \f$n_i \ge\f$ `ec.adaptbreed.period`, the first other
 *     child \e j (lowest index) with \f$n_j \ge\f$ `ec.adaptbreed.period` is
 *     looked for. If there is one, the success rates \f$r_i = s_i / n_i\f$ and
 *     \f$r_j = s_j / n_j\f$ are compared, the four counters of \e i and \e j are
 *     reset to 0, and, with \e c the factor `ec.adaptbreed.factor`:
 *     - if \f$r_i > r_j\f$: \f$p_i \leftarrow p_i / c\f$ and \f$p_j \leftarrow p_j \times c\f$;
 *     - if \f$r_i < r_j\f$: \f$p_i \leftarrow p_i \times c\f$ and \f$p_j \leftarrow p_j / c\f$;
 *     - if the rates are equal, the larger of \f$p_i\f$ and \f$p_j\f$ is
 *       multiplied by \e c (nothing changes if they are equal too), which moves
 *       the two probabilities towards each other.
 *     .
 *     All the probabilities are then divided by their sum. With \e c < 1 (0.9 by
 *     default) the branch with the higher success rate gains probability; the
 *     factor is not checked.
 *
 *  \par
 *  For example, with two mutation branches of initial probabilities 0.5 and 0.5,
 *  a period of 20 and \e c = 0.9: once both have been used 20 times, if the
 *  first improved its parent 6 times and the second 2 times, the probabilities
 *  become 0.5/0.9 = 0.556 and 0.5 x 0.9 = 0.45 before normalization, that is
 *  0.552 and 0.448.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.adaptbreed.period` | UInt | 20 | Number of variations by each of two children before their probabilities are adapted. |
 *  | `ec.adaptbreed.factor` | Double | 0.9 | Adaptation factor \e c. |
 *  | `ec.adaptbreed.proba` | DoubleArray | empty | Current probabilities \f$p_i\f$, one per child. |
 *  | `ec.adaptbreed.successcount` | UIntArray | empty | Success counts \f$s_i\f$ since the last adaptation of child \e i. |
 *  | `ec.adaptbreed.varcount` | UIntArray | empty | Variation counts \f$n_i\f$ since the last adaptation of child \e i. |
 *  The last three entries hold the operator's state. Because they live in the
 *  register, they are written in milestones and read back on a restart, so the
 *  adaptation continues where it stopped. They are also shared: every
 *  AdaptBreedingProbaOp of a System, in every deme, reads and updates the same
 *  arrays. `ec.adaptbreed.proba` must have one element per child, or breed()
 *  throws a Beagle::ValidationException. If the two counters do not have
 *  that size too (for example, when `ec.adaptbreed.proba` is given in a
 *  configuration file without them), they start from zero.
 *
 *  \par XML
 *  The element has the operator's name and contains the child branches:
 *  \code{.xml}
 *  <AdaptBreedingProbaOp>
 *    <MyEvalOp>
 *      <BitStr-MutationFlipBitOp><SelectTournamentOp/></BitStr-MutationFlipBitOp>
 *    </MyEvalOp>
 *    <MyEvalOp>
 *      <MyOtherMutationOp><SelectTournamentOp/></MyOtherMutationOp>
 *    </MyEvalOp>
 *  </AdaptBreedingProbaOp>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() runs once per instance, when the evolver is initialized;
 *  the instances share the register entries. The probabilities are initialized at
 *  the first breed(), not at init(). The operator keeps the default
 *  Beagle::BreederOp::isBreedParallelSafe() (false): a replacement strategy whose
 *  breeder tree holds it breeds sequentially, so the shared arrays are updated by
 *  one thread at a time.
 *
 *  \sa Beagle::BreederOp, Beagle::ReplacementStrategyOp, Beagle::EC::MutationOp
 */
class AdaptBreedingProbaOp : public Beagle::BreederOp
{

public:

	//! AdaptBreedingProbaOp allocator type.
	typedef Beagle::AllocatorT<AdaptBreedingProbaOp, Beagle::BreederOp::Alloc>
		Alloc;
	//! AdaptBreedingProbaOp handle type.
	typedef Beagle::PointerT<AdaptBreedingProbaOp, Beagle::BreederOp::Handle>
		Handle;
	//! AdaptBreedingProbaOp bag type.
	typedef Beagle::ContainerT<AdaptBreedingProbaOp, Beagle::BreederOp::Bag>
		Bag;

	explicit AdaptBreedingProbaOp(std::string inName = "AdaptBreedingProbaOp");
	//! Destructor.
	virtual ~AdaptBreedingProbaOp()
	{ }

	virtual Beagle::Individual::Handle breed(Beagle::Individual::Bag&           inBreedingPool,
	                                         const Beagle::BreederNode::Handle& inChild,
	                                         Beagle::Context&                   ioContext) override;
	virtual double                     getBreedingProba(const Beagle::BreederNode::Handle& inChild) override;
	virtual void                       operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext) override;
	virtual void                       registerParams(Beagle::System& ioSystem) override;

protected:

	Beagle::DoubleArray::Handle mAdaptedProbas;     //!< Probability of choosing each child (`ec.adaptbreed.proba`).
	Beagle::UIntArray::Handle   mSuccessCount;      //!< Successes of each child since its last adaptation (`ec.adaptbreed.successcount`).
	Beagle::UIntArray::Handle   mVariationCount;    //!< Uses of each child since its last adaptation (`ec.adaptbreed.varcount`).
	Beagle::UInt::Handle        mAdaptationPeriod;  //!< Uses needed before an adaptation (`ec.adaptbreed.period`).
	Beagle::Double::Handle      mAdaptationFactor;  //!< Adaptation factor \e c (`ec.adaptbreed.factor`).
};

}

}

#endif // Beagle_EC_AdaptBreedingProbaOp_hpp
