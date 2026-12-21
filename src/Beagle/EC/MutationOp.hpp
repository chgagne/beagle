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
 *  \file   Beagle/EC/MutationOp.hpp
 *  \brief  Definition of the class MutationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::MutationOp, the abstract base class of the mutation
 *  operators.
 */

#ifndef Beagle_EC_MutationOp_hpp
#define Beagle_EC_MutationOp_hpp

#include <string>

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class MutationOp Beagle/EC/MutationOp.hpp "Beagle/EC/MutationOp.hpp"
 *  \brief Abstract base class of the mutation operators.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  A mutation operator changes one individual. A subclass implements mutate(),
 *  which modifies the individual in place and says whether it changed it (the
 *  representation libraries provide them: Beagle::BitStr::MutationFlipBitOp,
 *  Beagle::FltVec::MutationGaussianOp, Beagle::GP::MutationStandardOp and others).
 *  MutationOp provides the rest, so that every mutation operator can be used in two
 *  ways:
 *  - as a **breeder**, inside a breeder tree: breed() asks its child breeder (a
 *    selection operator, for example) for one individual and mutates it. The
 *    mutation probability is then the weight with which the replacement strategy
 *    chooses this breeder among its children (getBreedingProba()); once chosen,
 *    the breeder always calls mutate().
 *  - as a **standard operator** in the main-loop set: operate() goes through the
 *    deme and mutates each individual with the mutation probability.
 *
 *  In both cases, when mutate() returns true, the fitness of the individual is
 *  invalidated, so that the next evaluation operator evaluates it again, and, with
 *  a History component, the change is traced with the action "mutation".
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.mut.prob` | Double | 0.1 | Probability that an individual is mutated (standard operator), or weight of this breeder (breeder). |
 *  The key is the name given to the constructor, or by the XML attribute
 *  `mutationpb`; `ec.mut.prob` is only the default of this base class, and each
 *  subclass passes its own key (`bitstr.mutflip.indpb` for
 *  Beagle::BitStr::MutationFlipBitOp, for example). Subclasses register the
 *  parameters of their own mutation.
 *
 *  \par XML
 *  The element has the operator's name and an optional attribute `mutationpb`, the
 *  register key of the mutation probability; write() always writes it. As a
 *  breeder, it holds one child breeder:
 *  \code{.xml}
 *  <BitStr-MutationFlipBitOp mutationpb="bitstr.mutflip.indpb">
 *    <SelectTournamentOp/>
 *  </BitStr-MutationFlipBitOp>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  readWithSystem() runs before registerParams(), so that the key named by
 *  `mutationpb` is the one registered. Under OpenMP, operate() distributes the
 *  individuals of the deme between threads, each with its own copy of the context
 *  and its own randomizer: with STATIC, in one contiguous block per thread, of
 *  \f$\lfloor N/T \rfloor\f$ or \f$\lceil N/T \rceil\f$ individuals (\e N
 *  individuals, \e T threads), so that a run is reproducible for a given seed and
 *  thread count (the blocks may run one after the other in the calling thread,
 *  with the same results: Beagle::ParallelLoop, `ec.omp.serial`); with DYNAMIC,
 *  dynamically, in an order that is not reproducible.
 *  mutate() is then called concurrently on the same operator, on different
 *  individuals, and must not modify shared state without synchronization. The
 *  history trace runs in the critical section `Beagle_History`. An operator whose
 *  isOperateSerial() returns true (the quasi-random mutations) runs the loop in
 *  the calling thread instead, in both modes, and is not parallel-safe in a
 *  breeder tree (isBreedParallelSafe() returns false). breed() runs in the
 *  calling thread unless a replacement strategy breeds in parallel
 *  (Beagle::ReplacementStrategyOp::breedOffspring()): it then calls breed() from
 *  several threads at once, each with its own context and randomizer, which
 *  isBreedParallelSafe() allows (true). A subclass that overrides breed(), or a
 *  method it calls, with state shared between calls must override
 *  isBreedParallelSafe() to return false.
 *
 *  \sa Beagle::BreederOp, Beagle::EC::RecombinationOp, Beagle::EC::SelectionOp
 */
class MutationOp : public Beagle::BreederOp
{

public:

	//! MutationOp allocator type.
	typedef Beagle::AbstractAllocT<MutationOp, Beagle::BreederOp::Alloc>
		Alloc;
	//! MutationOp handle type.
	typedef Beagle::PointerT<MutationOp, Beagle::BreederOp::Handle>
		Handle;
	//! MutationOp bag type.
	typedef Beagle::ContainerT<MutationOp, Beagle::BreederOp::Bag>
		Bag;

	explicit MutationOp(std::string inMutationPbName = "ec.mut.prob",
	                    std::string inName = "MutationOp");
	//! Destructor.
	virtual ~MutationOp()
	{ }

	/*!
	 *  \brief Mutates an individual in place.
	 *  \param ioIndividual Individual to mutate.
	 *  \param ioContext Context of the evolution; its individual index and handle
	 *    designate \p ioIndividual.
	 *  \return True if the individual was changed, false if not. On true, the caller
	 *    invalidates the fitness.
	 *
	 *  Implemented by each mutation operator. It may be called concurrently from
	 *  several threads (see the class description).
	 */
	virtual bool mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext) = 0;

	virtual Beagle::Individual::Handle breed(Beagle::Individual::Bag&           inBreedingPool,
	                                         const Beagle::BreederNode::Handle& inChild,
	                                         Beagle::Context&                   ioContext) override;
	virtual double                     getBreedingProba(const Beagle::BreederNode::Handle& inChild) override;
	virtual bool                       isBreedParallelSafe() const override;
	virtual void                       registerParams(Beagle::System& ioSystem) override;
	virtual void                       operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext) override;
	virtual void                       readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem) override;
	virtual void                       writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const override;

protected:
	/*!
	 *  \brief Tells whether operate() must mutate the deme in the calling thread.
	 *  \return False here: under OpenMP, operate() mutates the individuals in
	 *    parallel. Without OpenMP the value is not used.
	 *
	 *  A subclass whose mutate() draws from state shared by the threads, in an
	 *  order that matters, returns true: the quasi-random mutations do, since the
	 *  point each individual gets from the shared Beagle::QuasiRandom sequence
	 *  would otherwise depend on the order in which the threads reach the critical
	 *  section, and a run would not be reproducible. The loop then runs with a
	 *  team of one thread, the first thread's context and randomizer, in index
	 *  order. isBreedParallelSafe() follows it: such an operator is also bred
	 *  serially by a replacement strategy (the whole breeder tree then breeds in
	 *  the calling thread).
	 */
	virtual bool isOperateSerial() const
	{
		return false;
	}

	Beagle::Double::Handle mMutationProba;   //!< Individual mutation probability.
	std::string            mMutationPbName;  //!< Mutation probability parameter name.
	//! Measurements of the mutation loop of operate() (STATIC mode; see Beagle::ParallelLoop).
	Beagle::ParallelLoop::Site mMutationLoop;
};

}

}

#endif // Beagle_EC_MutationOp_hpp
