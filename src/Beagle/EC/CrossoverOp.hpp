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
 *  \file   Beagle/EC/CrossoverOp.hpp
 *  \brief  Definition of the class CrossoverOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::CrossoverOp, the abstract base of crossover operators.
 */

#ifndef Beagle_EC_CrossoverOp_hpp
#define Beagle_EC_CrossoverOp_hpp

#include <string>

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class CrossoverOp Beagle/EC/CrossoverOp.hpp "Beagle/EC/CrossoverOp.hpp"
 *  \brief Abstract crossover operator: mates pairs of individuals, as a deme operator or a breeder.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  A crossover operator exchanges genetic material between two individuals.
 *  CrossoverOp holds what does not depend on the representation: choosing the
 *  pairs, invalidating the fitness of the mated individuals, tracing them in the
 *  History, and the mating probability. A subclass implements mate(), which
 *  modifies the two individuals in place and says whether it mated them; the
 *  templates Beagle::EC::CrossoverOnePointOpT, Beagle::EC::CrossoverTwoPointsOpT
 *  and Beagle::EC::CrossoverUniformOpT implement it for vector-like genotypes,
 *  and the GP library has its own subclasses.
 *
 *  The operator works in two ways:
 *  - as a **deme operator** (in a main-loop set, as Beagle::EC::AlgoSequential
 *    uses it), operate() chooses each individual of the deme for mating with the
 *    mating probability and mates the chosen ones by random pairs, in place;
 *  - as a **breeder** (in a breeder tree), breed() asks its two children for one
 *    individual each, mates them and returns the first one. The second offspring
 *    is dropped, so each call produces one individual. The mating probability is
 *    then the weight of the crossover branch in its parent's choice
 *    (getBreedingProba()); once the branch is chosen, mate() is always called.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.cx.prob` | Double | 0.5 | Mating probability: per individual in operate(), branch weight in a breeder tree. Must not be negative (checked in operate()). |
 *  The key is the constructor argument `inMatingPbName`, so each subclass has its
 *  own (`bitstr.cx1p.prob`, `gp.cx.indpb`, ...). The three templates of this
 *  library register their key with a default of 0.3 before calling this class,
 *  so their default prevails.
 *
 *  \par XML
 *  The element has the operator's name and an optional attribute `matingpb`, the
 *  register key of the mating probability (default: the constructor argument).
 *  As a breeder it has two children, the breeders of the two parents:
 *  \code{.xml}
 *  <BitStr-CrossoverOnePointOp matingpb="bitstr.cx1p.prob">
 *    <SelectTournamentOp/>
 *    <SelectTournamentOp/>
 *  </BitStr-CrossoverOnePointOp>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() runs once per instance, when the evolver is initialized;
 *  the probability is read from the
 *  register at each use. As a breeder, the operator runs in the replacement
 *  strategy's thread. In operate(), the pairs are drawn and shuffled with the
 *  calling thread's randomizer; under OpenMP (`BEAGLE_OMP_MODE` STATIC or
 *  DYNAMIC) the pairs are then mated in parallel, each thread with its own two
 *  contexts and, through Beagle::System::getRandomizer(), its own random stream,
 *  and the History is updated inside a critical section. With STATIC each
 *  thread mates one contiguous block of \f$\lfloor P/T \rfloor\f$ or
 *  \f$\lceil P/T \rceil\f$ pairs, \e P the number of pairs and \e T the
 *  number of threads, so that the work is shared evenly and the result is
 *  reproducible for a given seed and thread count; the blocks may run one
 *  after the other in the calling thread, with the same results
 *  (Beagle::ParallelLoop, `ec.omp.serial`).
 *  A replacement strategy that breeds in parallel
 *  (Beagle::ReplacementStrategyOp::breedOffspring()) calls breed() from several
 *  threads at once, each with its own context and randomizer, which
 *  isBreedParallelSafe() allows (true). A subclass that overrides breed(), or a
 *  method it calls, with state shared between calls must override
 *  isBreedParallelSafe() to return false.
 *  In a breeding loop (parallel, or serial with a
 *  Beagle::BreederOp::SerialBreedScope), the second parent's context is a
 *  scratch context of the thread (Beagle::BreederOp::acquireScratchContext()),
 *  assigned rather than cloned at each call.
 *
 *  \sa Beagle::EC::MutationOp, Beagle::EC::SelectionOp, Beagle::BreederOp
 */
class CrossoverOp : public Beagle::BreederOp
{

public:

	//! CrossoverOp allocator type.
	typedef Beagle::AbstractAllocT<CrossoverOp, Beagle::BreederOp::Alloc>
		Alloc;
	//! CrossoverOp handle type.
	typedef Beagle::PointerT<CrossoverOp, Beagle::BreederOp::Handle>
		Handle;
	//! CrossoverOp bag type.
	typedef Beagle::ContainerT<CrossoverOp, Beagle::BreederOp::Bag>
		Bag;

	explicit CrossoverOp(std::string inMatingPbName = "ec.cx.prob",
	                     std::string inName = "CrossoverOp");
	//! Destructor.
	virtual ~CrossoverOp()
	{ }

	/*!
	 *  \brief Mates two individuals in place.
	 *  \param ioIndiv1   First individual, modified.
	 *  \param ioContext1 Context of the first individual; the implementations of
	 *    this library draw from its randomizer.
	 *  \param ioIndiv2   Second individual, modified.
	 *  \param ioContext2 Context of the second individual.
	 *  \return True if the individuals were mated, false if not; on true, the
	 *    caller invalidates both fitnesses and traces the mating.
	 */
	virtual bool mate(Beagle::Individual& ioIndiv1, Beagle::Context& ioContext1,
	                  Beagle::Individual& ioIndiv2, Beagle::Context& ioContext2) = 0;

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

	Beagle::Double::Handle mMatingProba;      //!< Mating probability, from the register.
	std::string            mMatingProbaName;  //!< Register key of the mating probability.
	//! Measurements of the mating loop of operate() (STATIC mode; see Beagle::ParallelLoop).
	Beagle::ParallelLoop::Site mMatingLoop;
};

}

}

#endif // Beagle_EC_CrossoverOp_hpp
