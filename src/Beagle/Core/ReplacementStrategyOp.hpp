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
 *  \file   Beagle/Core/ReplacementStrategyOp.hpp
 *  \brief  Definition of the class ReplacementStrategyOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::ReplacementStrategyOp, the abstract base of the operators that
 *  build the next deme with a breeder tree.
 */

#ifndef Beagle_Core_ReplacementStrategyOp_hpp
#define Beagle_Core_ReplacementStrategyOp_hpp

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
#include "Beagle/Core/BreederNode.hpp"
#include "Beagle/Core/BreederOp.hpp"
#include "Beagle/Core/ParallelLoop.hpp"

namespace Beagle
{


/*!
 *  \class ReplacementStrategyOp Beagle/Core/ReplacementStrategyOp.hpp "Beagle/Core/ReplacementStrategyOp.hpp"
 *  \brief Abstract replacement strategy: an operator that breeds a deme's offspring with a breeder tree.
 *  \ingroup Core
 *  \ingroup Op
 *
 *  A replacement strategy is the main-loop operator that produces the next
 *  content of a deme: generational replacement (Beagle::EC::GenerationalOp),
 *  steady state, \f$(\mu+\lambda)\f$, \f$(\mu,\lambda)\f$, NSGA-II and others.
 *  Each offspring comes from a **breeder tree** of Beagle::BreederOp operators
 *  (selection, crossover, mutation, evaluation operators used as breeders): the
 *  operator at a node asks its children for individuals, transforms them and
 *  returns one. This class holds the breeder trees, reads and writes them, and
 *  passes the registerParams() and init() calls to their operators; subclasses
 *  implement operate(), which decides how many offspring to breed and how they
 *  replace the deme.
 *
 *  \par Breeder trees
 *  The trees are linked Beagle::BreederNode objects, each with a breeder
 *  operator, a first child and a next sibling. The root node and its siblings
 *  are the **alternatives**: for each offspring, operate() picks one of them at
 *  random, and calls its operator's breed() with the alternative's first child.
 *  The configuration of the onemax example (the XML below) has three
 *  alternatives:
 *  \verbatim
    GenerationalOp
    +- OneMaxEvalOp                    alternative 0, weight bitstr.cx1p.prob (0.3)
    |  +- BitStr-CrossoverOnePointOp
    |     +- SelectTournamentOp
    |     +- SelectTournamentOp
    +- OneMaxEvalOp                    alternative 1, weight bitstr.mutflip.indpb (0.1)
    |  +- BitStr-MutationFlipBitOp
    |     +- SelectTournamentOp
    +- SelectTournamentOp              alternative 2, weight ec.repro.prob (0.6)
    \endverbatim
 *  The children of a node are its first child and that child's chain of next
 *  siblings; the alternatives are the root node mBreederRoot and its siblings.
 *  The weight of an alternative is its operator's
 *  Beagle::BreederOp::getBreedingProba(), given the alternative's first child: a
 *  selection operator returns the reproduction probability, a crossover or
 *  mutation its own probability, and an evaluation operator passes the question
 *  to its child. buildRoulette() turns these weights into a roulette wheel for
 *  operate().
 *
 *  \par XML
 *  The element has the operator's name, and each child element is the root of
 *  one alternative, written as nested elements:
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
 *  Each element name must be the name of a breeder operator known to the
 *  factory; reading replaces the trees held.
 *
 *  \par Breeding the offspring, serially or in parallel
 *  Subclasses breed their offspring with breedOffspring(), which picks an
 *  alternative with the roulette of buildRoulette() and calls its breed(), once
 *  per offspring. Without OpenMP, and in the cases listed in breedOffspring(), it
 *  is the serial loop of 4.0.0: the draws, the offspring and every side effect
 *  are those of 4.0.0. In an OpenMP build with more than one thread, the
 *  offspring are bred in parallel: each thread breeds a block of offspring with
 *  its own context and randomizer, so that a run is reproduced for a given seed
 *  and thread count (STATIC mode) but differs from a serial run. A strategy that
 *  needs each offspring before breeding the next (Beagle::EC::SteadyStateOp,
 *  which replaces individuals of the breeding pool as it goes) keeps its own
 *  serial loop.
 *
 *  \par Recycled individuals
 *  Most offspring start as a copy of an individual of the breeding pool
 *  (Beagle::EC::SelectionOp::breed()), and each generation replaces as many
 *  individuals as it breeds. Rather than freeing the replaced individuals and
 *  allocating the copies anew, a strategy hands the individuals it replaces to
 *  recycle(), which keeps those that nothing else holds as spares of the deme;
 *  the next breeding loop of the deme (breedOffspring(), or a
 *  Beagle::BreederOp::SerialBreedScope given the deme) lends them to the
 *  selection operators, which copy into them (Beagle::Individual::copy()
 *  overwrites the fitness and genotypes in place), and to the crossover
 *  operators, which give back the second offspring they drop. An individual
 *  becomes a spare only once it has left the breeding pool: the strategies
 *  that replace the deme after breeding (GenerationalOp, the
 *  \f$(\mu,\lambda)\f$ and \f$(\mu+\lambda)\f$ strategies, NSGA-II) recycle
 *  it for the next loop, which costs one generation of replaced individuals in
 *  memory, and Beagle::EC::SteadyStateOp, which takes each replaced individual
 *  out of the deme at once, for the next offspring of the same loop. A deme
 *  keeps at most as many spares as its last breeding loop asked for (the
 *  spares given back beyond that are freed at the end of every loop and by
 *  recycle()), and none for a loop that copies nothing. Under OpenMP, each thread of a parallel loop gets its own share of
 *  the spares, without locks; which spare an offspring gets does not change
 *  any value, so the runs are those without recycling. An individual is
 *  recycled only if its only holder is the strategy, and if it allows it
 *  (Beagle::Individual::isRecyclable(), Beagle::Member::canCopyInPlace()):
 *  every individual, fitness and genotype of the library does, except
 *  Beagle::GP::Tree. GenerationalOp, SteadyStateOp, MuCommaLambdaOp,
 *  MuPlusLambdaOp and EMO::NSGA2Op recycle; a strategy that does not call
 *  recycle() frees its replaced individuals as before.
 *
 *  \par Life cycle
 *  The trees are read with the evolver's configuration, before registerParams()
 *  and init(), which reach every operator of every tree. A replacement strategy
 *  with no tree is accepted by registerParams() and init(), but operate() needs
 *  one. A subclass that defines registerParams() or init() calls this class's
 *  version.
 *
 *  \sa Beagle::BreederNode, Beagle::BreederOp, Beagle::EC::GenerationalOp,
 *      Beagle::EC::SteadyStateOp, Beagle::EC::MuCommaLambdaOp
 */
class ReplacementStrategyOp : public Operator
{

public:

	//! ReplacementStrategyOp allocator type.
	typedef AbstractAllocT<ReplacementStrategyOp, Operator::Alloc> Alloc;
	//! ReplacementStrategyOp handle type.
	typedef PointerT<ReplacementStrategyOp, Operator::Handle> Handle;
	//! ReplacementStrategyOp bag type.
	typedef ContainerT<ReplacementStrategyOp, Operator::Bag> Bag;

	ReplacementStrategyOp(std::string inName = "Unnamed");
	//! Destructor.
	virtual ~ReplacementStrategyOp()
	{ }

	/*!
	 *  \brief Breeds offspring with the breeder trees and replaces individuals of the deme.
	 *  \param ioDeme Deme processed; its content is replaced as the strategy defines.
	 *  \param ioContext Evolutionary context of the operation.
	 */
	virtual void operate(Deme& ioDeme, Context& ioContext) = 0;

	virtual void registerParams(System& ioSystem);
	virtual void init(System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the root node of the breeder trees.
	 *  \return Reference to the handle of the root node of the first breeder
	 *    tree (its siblings are the other alternatives), a null handle if no tree
	 *    is set; valid until setRootNode() or readWithSystem() replaces it. A
	 *    reference rather than a copy, so that the breeding threads do not write
	 *    the node's reference count.
	 */
	inline const BreederNode::Handle& getRootNode() const
	{
		Beagle_StackTraceBeginM();
		return mBreederRoot;
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Sets the root node of the breeder trees.
	 *  \param inRootNode Root node of the first tree, whose sibling chain holds the
	 *    other alternatives; may be null. Parameters are not registered for it.
	 */
	inline void setRootNode(BreederNode::Handle inRootNode)
	{
		Beagle_StackTraceBeginM();
		mBreederRoot = inRootNode;
		Beagle_StackTraceEndM();
	}

protected:

	void buildRoulette(RouletteT<unsigned int>& outRoulette, Context& ioContext) const;
	void breedOffspring(Individual::Bag&               ioPool,
	                    unsigned int                   inCount,
	                    const RouletteT<unsigned int>& inRoulette,
	                    Individual::Bag&               ioOffspring,
	                    Context&                       ioContext) const;
	bool canBreedInParallel(unsigned int inCount, Context& ioContext) const;
	void recycle(Individual::Bag& ioReplaced, Deme& ioDeme) const;

private:

	BreederNode::Handle mBreederRoot;    //!< Root of the first breeder tree; its siblings are the other alternatives.
	//! Measurements of the parallel breeding loop of breedOffspring() (STATIC mode; see Beagle::ParallelLoop).
	mutable ParallelLoop::Site mBreedingLoop;
};

}

#endif // Beagle_Core_ReplacementStrategyOp_hpp
