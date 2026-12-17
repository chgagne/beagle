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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/EC/SteadyStateOp.hpp
 *  \brief  Definition of the class SteadyStateOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::SteadyStateOp, the steady-state replacement strategy.
 */

#ifndef Beagle_EC_SteadyStateOp_hpp
#define Beagle_EC_SteadyStateOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class SteadyStateOp Beagle/EC/SteadyStateOp.hpp "Beagle/EC/SteadyStateOp.hpp"
 *  \brief Steady-state replacement strategy: children replace individuals of the
 *    deme one at a time.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  A replacement strategy (Beagle::ReplacementStrategyOp) in which each child is
 *  put into the deme as soon as it is bred, so that it can be selected as a parent
 *  of the next children of the same generation. A "generation" is the breeding of
 *  as many children as there are non-elite individuals. It is the main-loop
 *  operator of the AlgoSteadyState algorithm and of the shipped *-steadystate
 *  configurations.
 *
 *  \par Algorithm
 *  With \e N individuals in the deme and \e k = `ec.elite.keepsize`:
 *  -# **Elitism.** If \f$k > 0\f$, the deme is made a heap ordered by fitness and
 *     the \e k best individuals are moved, one by one, to the last \e k positions
 *     (std::make_heap and std::pop_heap with Beagle::IsLessPointerPredicate), the
 *     best one last. With a History component each of them is traced with the
 *     action "elitism".
 *  -# The first \f$N - k\f$ positions are shuffled with the system's randomizer.
 *  -# For \f$i = 0, \ldots, N - k - 1\f$: a child breeder is drawn with the
 *     probabilities of the replacement strategy
 *     (Beagle::ReplacementStrategyOp::buildRoulette()), it breeds one individual
 *     from the deme as it is now, and the child replaces position \e i.
 *
 *  Because of the shuffle, the \f$N - k\f$ children replace the non-elite
 *  individuals in a random order, and a parent selected late in the generation
 *  can be a child bred earlier. The \e k elites are never replaced, but they stay
 *  in the deme and can be selected as parents. For a child to compete when it is
 *  selected, it must be evaluated as soon as it is bred: the breeder trees have
 *  an evaluation operator at their root, as in the example below.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.elite.keepsize` | UInt | 1 | Number of best individuals kept as they are; must not exceed the deme size (checked at each call). |
 *  The key is shared with Beagle::EC::GenerationalOp and Beagle::EC::MuCommaLambdaOp.
 *
 *  \par XML
 *  The element holds the breeder trees, one per kind of child, with the breeding
 *  probability of each tree given by its root's breeder (from
 *  onemax-steadystate.conf):
 *  \code{.xml}
 *  <SteadyStateOp>
 *    <OneMaxEvalOp>
 *      <BitStr-CrossoverOnePointOp>
 *        <SelectTournamentOp/>
 *        <SelectTournamentOp/>
 *      </BitStr-CrossoverOnePointOp>
 *    </OneMaxEvalOp>
 *    <OneMaxEvalOp>
 *      <BitStr-MutationFlipBitOp>
 *        <SelectTournamentOp/>
 *      </BitStr-MutationFlipBitOp>
 *    </OneMaxEvalOp>
 *    <SelectTournamentOp/>
 *  </SteadyStateOp>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  operate() runs in the evolver's thread; the breeding is sequential by nature.
 *
 *  \sa Beagle::ReplacementStrategyOp, Beagle::EC::GenerationalOp,
 *      Beagle::EC::AlgoSteadyState
 */
class SteadyStateOp : public Beagle::ReplacementStrategyOp
{

public:

	//! SteadyStateOp allocator type
	typedef Beagle::AllocatorT<SteadyStateOp, Beagle::ReplacementStrategyOp::Alloc> Alloc;
	//! SteadyStateOp handle type.
	typedef Beagle::PointerT<SteadyStateOp, Beagle::ReplacementStrategyOp::Handle> Handle;
	//! SteadyStateOp bag type.
	typedef Beagle::ContainerT<SteadyStateOp, Beagle::ReplacementStrategyOp::Bag> Bag;

	explicit SteadyStateOp(std::string inName = "SteadyStateOp");
	//! Destructor.
	virtual ~SteadyStateOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);

protected:

	Beagle::UInt::Handle mElitismKeepSize;      //!< Number of elites (`ec.elite.keepsize`).
};

}

}

#endif // Beagle_EC_SteadyStateOp_hpp
