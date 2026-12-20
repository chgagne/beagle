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
 *  \file   Beagle/EC/GenerationalOp.hpp
 *  \brief  Definition of the class Beagle::EC::GenerationalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::GenerationalOp, the generational replacement strategy.
 */


#ifndef Beagle_EC_GenerationalOp_hpp
#define Beagle_EC_GenerationalOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class GenerationalOp Beagle/EC/GenerationalOp.hpp "Beagle/EC/GenerationalOp.hpp"
 *  \brief Generational replacement: the whole deme is replaced by offspring of the previous generation.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  GenerationalOp is a replacement strategy (Beagle::ReplacementStrategyOp): it
 *  sits in the main-loop set and holds a breeder tree whose root branches are
 *  its children. At each generation it builds a new population from the current
 *  deme and then replaces the deme by it. Because every offspring is bred from
 *  the old deme, which does not change while breeding, an offspring of this
 *  generation is never the parent of another one; this is the difference with
 *  Beagle::EC::SteadyStateOp.
 *
 *  \par Algorithm
 *  For a deme of \e n individuals and an elitism size \e e
 *  (`ec.elite.keepsize`):
 *  -# The root branches are put in a roulette, each weighted by its breeding
 *     probability (Beagle::BreederOp::getBreedingProba()); the weights need not
 *     sum to 1, and an info message is logged when they do not.
 *  -# If \e e > 0, the \e e best individuals of the deme (by
 *     Beagle::Individual::isLess(), so by fitness) are copied, unchanged and with
 *     their fitness, into the new population. Finding them reorders the deme
 *     into a heap, so the breeding pool is not in its previous order.
 *  -# Each of the other \e n - \e e places is filled by choosing a branch with the
 *     roulette and calling its breed() with the deme as the breeding pool.
 *  -# The deme's individuals are replaced, in order, by the new population: the
 *     elite first, then the offspring.
 *
 *  \par
 *  For example, in the onemax-generational configuration below, the branch
 *  weights are the crossover probability 0.3 (`bitstr.cx1p.prob`), the mutation
 *  probability (`bitstr.mutflip.indpb`, 0.1) and the reproduction probability
 *  0.6 (`ec.repro.prob`): each offspring comes from a crossover with
 *  probability 0.3, a mutation with probability 0.1 and a plain copy with
 *  probability 0.6. A crossover branch gives one offspring per call (see
 *  Beagle::EC::CrossoverOp::breed()).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.elite.keepsize` | UInt | 1 | Number of best individuals copied unchanged into the next generation; must not exceed the deme size (checked). |
 *  The breeding probabilities belong to the operators of the tree.
 *
 *  \par XML
 *  The element contains the root branches of the breeder tree, each a breeder
 *  operator with its own children (from onemax-generational.conf):
 *  \code{.xml}
 *  <GenerationalOp>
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
 *  </GenerationalOp>
 *  \endcode
 *  The evaluation operators above the variation operators evaluate each
 *  offspring as it is bred; the reproduction branch copies a selected
 *  individual with its fitness.
 *
 *  \par Threading and life cycle
 *  registerParams() runs once per instance, when the evolver is initialized.
 *  operate() runs once per deme and generation. The elites are copied in the
 *  calling thread; the offspring are bred with
 *  Beagle::ReplacementStrategyOp::breedOffspring(): serially with the randomizer
 *  of the calling thread without OpenMP, and in parallel, one randomizer per
 *  thread, in an OpenMP build whose breeder tree allows it.
 *
 *  \sa Beagle::ReplacementStrategyOp, Beagle::EC::SteadyStateOp,
 *      Beagle::EC::AlgoGenerational
 */
class GenerationalOp : public Beagle::ReplacementStrategyOp
{

public:

	//! GenerationalOp allocator type.
	typedef Beagle::AllocatorT<GenerationalOp, Beagle::ReplacementStrategyOp::Alloc>
		Alloc;
	//! GenerationalOp handle type.
	typedef Beagle::PointerT<GenerationalOp, Beagle::ReplacementStrategyOp::Handle>
		Handle;
	//! GenerationalOp bag type.
	typedef Beagle::ContainerT<GenerationalOp, Beagle::ReplacementStrategyOp::Bag>
		Bag;

	GenerationalOp(std::string inName = "GenerationalOp");
	//! Destructor.
	virtual ~GenerationalOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);

protected:

	Beagle::UInt::Handle mElitismKeepSize;      //!< Number of best individuals kept unchanged (`ec.elite.keepsize`).
};

}

}

#endif // Beagle_EC_GenerationalOp_hpp
