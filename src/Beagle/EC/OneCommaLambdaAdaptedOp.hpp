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
 *  \file   Beagle/EC/OneCommaLambdaAdaptedOp.hpp
 *  \brief  Definition of the class OneCommaLambdaAdaptedOp.
 *  \author Christian Gagne
 *
 *  Declares Beagle::EC::OneCommaLambdaAdaptedOp, the (1, lambda) replacement
 *  strategy whose lambda adapts to the success rate.
 */


#ifndef Beagle_EC_OneCommaLambdaAdaptedOp_hpp
#define Beagle_EC_OneCommaLambdaAdaptedOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{


/*!
 *  \class OneCommaLambdaAdaptedOp Beagle/EC/OneCommaLambdaAdaptedOp.hpp "Beagle/EC/OneCommaLambdaAdaptedOp.hpp"
 *  \brief \f$(1, \lambda)\f$ replacement strategy whose number of children
 *    \f$\lambda\f$ adapts to the success rate.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  A replacement strategy (Beagle::ReplacementStrategyOp) for a deme of a single
 *  individual, the parent. At each generation it breeds \f$\lambda\f$ children
 *  from the parent and replaces the parent by the best child, even when that child
 *  is worse than the parent (a comma strategy). It then adapts \f$\lambda\f$ so
 *  that about one child per generation beats its parent: more children when none
 *  did, fewer when several did.
 *
 *  \par Algorithm
 *  At each call of operate(), with \f$\alpha\f$ = `ec.1cladp.adaptfactor`:
 *  -# At generation 1, on the first deme, \f$\lambda\f$ is set to
 *     `ec.1cladp.lambdainit`, clamped to [`ec.1cladp.minlambda`,
 *     `ec.1cladp.maxlambda`].
 *  -# \f$\lambda\f$ children are bred: for each, a child breeder is drawn with the
 *     probabilities of the replacement strategy
 *     (Beagle::ReplacementStrategyOp::buildRoulette()) and asked for one individual from the deme. Each child must come back with a
 *     valid fitness, so the breeder trees have an evaluation operator at their
 *     root; otherwise a Beagle::RunTimeException is thrown.
 *  -# The best child (the first one on a tie) and the number \e s of children
 *     strictly better than the parent are recorded.
 *  -# \f$\lambda\f$ is adapted, then clamped to [`ec.1cladp.minlambda`,
 *     `ec.1cladp.maxlambda`]:
 *     - \f$s > 1\f$: \f$\lambda \leftarrow \lfloor \alpha \lambda \rfloor\f$, and at
 *       least one less than before;
 *     - \f$s = 0\f$: \f$\lambda \leftarrow \lceil \lambda / \alpha \rceil\f$, and at
 *       least one more than before;
 *     - \f$s = 1\f$: unchanged.
 *  -# The best child replaces the parent.
 *
 *  For example, with \f$\alpha = 0.9\f$ and \f$\lambda = 10\f$: no successful
 *  child gives \f$\lceil 11.1 \rceil = 12\f$, two or more give
 *  \f$\lfloor 9 \rfloor = 9\f$. The factor is expected in (0, 1); it is not
 *  checked.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.1cladp.adaptfactor` | Float | 0.9 | Adaptation factor \f$\alpha\f$, greater than 0 and less than 1 (checked by init()). |
 *  | `ec.1cladp.lambda` | UInt | 5 | Current \f$\lambda\f$, updated by the operator at each generation. |
 *  | `ec.1cladp.lambdainit` | UInt | 5 | \f$\lambda\f$ at generation 1. |
 *  | `ec.1cladp.minlambda` | UInt | 2 | Smallest \f$\lambda\f$; must be at least 1 (checked by init()). |
 *  | `ec.1cladp.maxlambda` | UInt | 200 | Largest \f$\lambda\f$; must be at least `ec.1cladp.minlambda` (checked by init()). |
 *  The deme size is set by `ec.pop.size`, which must be 1 (asserted in Debug
 *  builds only).
 *
 *  \par XML
 *  The element holds the breeder trees, one per kind of child, as any replacement
 *  strategy; for example (tests/data/ec/maxfct-1cladapt.conf):
 *  \code{.xml}
 *  <OneCommaLambdaAdaptedOp>
 *    <MaxFctEvalOp>
 *      <BitStr-MutationFlipBitOp>
 *        <SelectRandomOp/>
 *      </BitStr-MutationFlipBitOp>
 *    </MaxFctEvalOp>
 *  </OneCommaLambdaAdaptedOp>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  \f$\lambda\f$ lives in the register (`ec.1cladp.lambda`), so it is written in
 *  the milestones and restored when a run restarts from one; the reset to
 *  `ec.1cladp.lambdainit` is done in operate() at generation 1 rather than in
 *  init() for that reason (before 4.0, a restart reset it). The value is shared
 *  by all the demes of the vivarium, which adapt it in turn. operate() runs in the
 *  evolver's thread; in an OpenMP build it may breed the \f$\lambda\f$ offspring
 *  in parallel (Beagle::ReplacementStrategyOp::breedOffspring()), then compares them in offspring order, so that
 *  the first of equally good offspring is kept.
 *
 *  \sa Beagle::ReplacementStrategyOp, Beagle::EC::MuCommaLambdaOp
 */
class OneCommaLambdaAdaptedOp : public Beagle::ReplacementStrategyOp
{

public:

	//! OneCommaLambdaAdaptedOp allocator type.
	typedef Beagle::AllocatorT<OneCommaLambdaAdaptedOp, Beagle::ReplacementStrategyOp::Alloc>
		Alloc;
	//! OneCommaLambdaAdaptedOp handle type.
	typedef Beagle::PointerT<OneCommaLambdaAdaptedOp, Beagle::ReplacementStrategyOp::Handle>
		Handle;
	//! OneCommaLambdaAdaptedOp bag type.
	typedef Beagle::ContainerT<OneCommaLambdaAdaptedOp, Beagle::ReplacementStrategyOp::Bag>
		Bag;

	explicit OneCommaLambdaAdaptedOp(std::string inName = "OneCommaLambdaAdaptedOp");
	//! Destructor.
	virtual ~OneCommaLambdaAdaptedOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);
	virtual void init(Beagle::System& ioSystem);

protected:

	Beagle::Float::Handle mLambdaFactorAdapt;        //!< Factor used to adapt lambda value.
	Beagle::UInt::Handle  mLambda;                   //!< Adapted value of lambda.
	Beagle::UInt::Handle  mLambdaInit;               //!< Initial lambda value.
	Beagle::UInt::Handle  mMaxLambda;                //!< Maximum value of lambda.
	Beagle::UInt::Handle  mMinLambda;                //!< Minimum value of lambda.
};

}

}

#endif // Beagle_EC_OneCommaLambdaAdaptedOp_hpp
