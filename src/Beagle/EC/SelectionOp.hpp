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
 *  \file   Beagle/EC/SelectionOp.hpp
 *  \brief  Definition of the class SelectionOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::SelectionOp, the abstract base class of the selection
 *  operators.
 */

#ifndef Beagle_EC_SelectionOp_hpp
#define Beagle_EC_SelectionOp_hpp

#include <string>

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class SelectionOp Beagle/EC/SelectionOp.hpp "Beagle/EC/SelectionOp.hpp"
 *  \brief Abstract base class of the selection operators.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  A selection operator chooses individuals of a pool according to their fitness.
 *  A subclass implements selectOneIndividual(), which returns the index of one
 *  selected individual; it may also override selectManyIndividuals(), when
 *  selecting several individuals at once can be done better than by repeated
 *  single selections (Beagle::EC::SelectBestOp sorts the pool once, for example).
 *  SelectionOp provides the rest, so that every selection operator can be used in
 *  two ways:
 *  - as a **breeder**, the leaf of a breeder tree: breed() selects one individual of
 *    the breeding pool and returns a copy of it, which the breeder above (a
 *    crossover, a mutation, an evaluation operator) then modifies;
 *  - as a **standard operator** in the main-loop set: operate() selects as many
 *    individuals as the deme holds, with replacement, and rebuilds the deme from
 *    them (the generational selection of a canonical genetic algorithm).
 *
 *  \par Algorithm
 *  operate() first calls selectManyIndividuals() with \e N, the deme size, which
 *  gives a selection table: for each individual \e j of the deme, the number of
 *  times \f$c_j\f$ it was selected, with \f$\sum_j c_j = N\f$. The deme is then
 *  rebuilt in place, without allocating a new deme:
 *  -# **Active copies.** Each individual selected more than once is copied
 *     (Beagle::Individual::copy(), a deep copy) into slots whose individual was not
 *     selected, until its count drops to 1. The slots are filled in increasing index
 *     order, the individuals copied in increasing index order.
 *  -# **Passive copies.** An individual selected at least once stays in its own
 *     slot.
 *
 *  For example, with a deme of 5 individuals \c a to \c e:
 *  \verbatim
 index        0  1  2  3  4
 before       a  b  c  d  e
 counts c_j   0  3  1  0  1     (a and d not selected, b three times)
 after        b  b  c  b  e     (b copied into slots 0 and 3)
 \endverbatim
 *  The positions are therefore not random: the copies fill the first free slots.
 *  The standard crossover operators (Beagle::EC::CrossoverOp) shuffle the
 *  individuals they pair, so they do not depend on this order; an operator that
 *  does can be preceded by Beagle::EC::RandomShuffleDemeOp. When a History component
 *  is in the system, each copy and each kept individual receives a new history
 *  identifier, traced with the action "selection".
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.repro.prob` | Double | 0.1 | Probability that this breeder, among the breeders of a replacement strategy, reproduces an individual as is. |
 *  The key is the name given to the constructor (`ec.repro.prob` for every
 *  selection operator of the library) or by the XML attribute `repropb`. It is
 *  only used when the operator is a breeder: getBreedingProba() returns it to the
 *  replacement strategy (Beagle::ReplacementStrategyOp), which draws among its
 *  child breeders with these probabilities. Used as a standard operator, the
 *  operator ignores it (operate() says so in the log when it runs at generation
 *  0).
 *
 *  \par XML
 *  The element has the operator's name and an optional attribute `repropb`, the
 *  register key of the reproduction probability; write() always writes it:
 *  \code{.xml}
 *  <SelectTournamentOp repropb="ec.repro.prob"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  readWithSystem() runs when the evolver's configuration is read, before
 *  registerParams(), so that the key named by `repropb` is the one registered.
 *  Under OpenMP (`BEAGLE_OMP_MODE` STATIC or DYNAMIC), operate() splits the \e N
 *  selections between the threads, unless the operator is deterministic
 *  (isDeterministic(): Beagle::EC::SelectBestOp, Beagle::EC::SelectWorstOp,
 *  Beagle::EC::SelectFirstOp), in which case it makes them in the calling
 *  thread, as without OpenMP; each thread would otherwise select the same
 *  individuals. In the parallel case, each thread makes \f$\lfloor N/T \rfloor\f$
 *  selections, plus one for the first \f$N \bmod T\f$ threads, with \e T the
 *  number of threads, each in its own copy of the context and with its own
 *  randomizer; the counts are summed in a critical section. In STATIC mode the
 *  shares may be made one after the other in the calling thread, with the
 *  same results (Beagle::ParallelLoop, `ec.omp.serial`). selectManyIndividuals()
 *  and selectOneIndividual() are then called concurrently on the same operator,
 *  and must not modify the operator's state. With STATIC the result is
 *  reproducible for a given seed and thread count. breed() runs in the calling
 *  thread, unless a replacement strategy breeds in parallel:
 *  a replacement strategy that breeds in parallel
 *  (Beagle::ReplacementStrategyOp::breedOffspring()) calls breed() from several
 *  threads at once, each with its own context and randomizer, which
 *  isBreedParallelSafe() allows (true). A subclass that overrides breed(), or a
 *  method it calls, with state shared between calls must override
 *  isBreedParallelSafe() to return false.
 *
 *  \sa Beagle::EC::SelectTournamentOp, Beagle::EC::SelectRouletteOp,
 *      Beagle::EC::SelectRandomOp, Beagle::EC::SelectBestOp, Beagle::BreederOp,
 *      Beagle::ReplacementStrategyOp
 */
class SelectionOp : public Beagle::BreederOp
{

public:

	//! SelectionOp allocator type.
	typedef Beagle::AbstractAllocT<SelectionOp, Beagle::BreederOp::Alloc> Alloc;
	//! SelectionOp handle type.
	typedef Beagle::PointerT<SelectionOp, Beagle::BreederOp::Handle> Handle;
	//! SelectionOp bag type.
	typedef Beagle::ContainerT<SelectionOp, Beagle::BreederOp::Bag> Bag;

	explicit SelectionOp(std::string inReproProbaName = "ec.repro.prob",
	                     std::string inName = "EC-SelectionOp");
	//! Destructor.
	virtual ~SelectionOp()
	{ }

	/*!
	 *  \brief Selects one individual of a pool.
	 *  \param ioPool Pool the individual is chosen from; the selection operators of
	 *    the library do not modify it.
	 *  \param ioContext Evolutionary context; its system's randomizer is used by the
	 *    stochastic operators.
	 *  \return Index of the selected individual in \p ioPool.
	 *
	 *  Implemented by each selection operator. It may be called concurrently from
	 *  several threads (see the class description).
	 */
	virtual unsigned int selectOneIndividual(Beagle::Individual::Bag& ioPool,
	                                         Beagle::Context&         ioContext) = 0;

	virtual void selectManyIndividuals(unsigned int               inN,
	                                   Beagle::Individual::Bag&   ioPool,
	                                   Beagle::Context&           ioContext,
	                                   std::vector<unsigned int>& outSelections);

	void convertToList(unsigned int inN, std::vector<unsigned int>& ioSelections);

	virtual Individual::Handle breed(Beagle::Individual::Bag&           inBreedingPool,
	                                 const Beagle::BreederNode::Handle& inChild,
	                                 Beagle::Context&                   ioContext) override;
	virtual double             getBreedingProba(const Beagle::BreederNode::Handle& inChild) override;
	virtual bool               isBreedParallelSafe() const override;
	virtual void               registerParams(Beagle::System& ioSystem) override;
	virtual void               operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext) override;
	virtual void               readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem) override;
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const override;

protected:

	/*!
	 *  \brief Tells whether the selections depend on the pool only, not on random draws.
	 *  \return False here; true for Beagle::EC::SelectBestOp, Beagle::EC::SelectWorstOp
	 *    and Beagle::EC::SelectFirstOp.
	 *
	 *  Under OpenMP, operate() splits the selections between the threads only when
	 *  this returns false: a deterministic operator would make the same
	 *  selections in every thread (see the class description).
	 */
	virtual bool isDeterministic() const
	{
		return false;
	}

	Beagle::Double::Handle mReproductionProba;    //!< Reproduction probability.
	std::string            mReproProbaName;       //!< Reproduction probability name.
	//! Measurements of the selection loop of operate() (STATIC mode; see Beagle::ParallelLoop).
	Beagle::ParallelLoop::Site mSelectionLoop;
};

}

}

#endif // Beagle_EC_SelectionOp_hpp
