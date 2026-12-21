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
 *  \file   Beagle/Core/BreederOp.hpp
 *  \brief  Definition of the class BreederOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::BreederOp, the interface of the operators that can be nodes of
 *  a breeder tree.
 */

#ifndef Beagle_Core_BreederOp_hpp
#define Beagle_Core_BreederOp_hpp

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
#include "Beagle/Core/Individual.hpp"
#include "Beagle/Core/BreederNode.hpp"
#include "Beagle/Core/Double.hpp"

#include <vector>


namespace Beagle
{

class Context;
class Deme;
class EvaluationOp;
class History;
class ReplacementStrategyOp;
class System;

/*!
 *  \class BreederOp Beagle/Core/BreederOp.hpp "Beagle/Core/BreederOp.hpp"
 *  \brief Operator that can work one individual at a time, as a node of a breeder tree.
 *  \ingroup Core
 *  \ingroup Op
 *
 *  A breeder operator can be used in two ways:
 *  - as an ordinary Beagle::Operator in an operator set of the evolver, where
 *    operate() applies it to a whole deme in place (a crossover operator
 *    mates individuals of the deme with the crossover probability, for instance);
 *  - as a node of the breeder tree of a replacement strategy
 *    (Beagle::ReplacementStrategyOp), where breed() produces one individual at a
 *    time from a breeding pool, by calling the operators of its child nodes.
 *  The tree, its structure and the way it is walked are described in
 *  Beagle::BreederNode.
 *
 *  A subclass implements:
 *  - breed(): obtain individuals from the child nodes (or, for a selection
 *    operator, from the pool), apply the operation, return one individual. The
 *    returned individual is a new one or a copy: breed() does not modify the
 *    individuals of the pool, which the replacement strategy may still be using
 *    (Beagle::EC::GenerationalOp replaces the deme once all the new individuals
 *    are produced, Beagle::EC::SteadyStateOp one individual at a time);
 *  - getBreedingProba(): the weight of the operator when it is a top-level node,
 *    used by the replacement strategy to choose which top-level node produces each
 *    new individual. Operators usually return the value of a register parameter
 *    (`ec.repro.prob` for selection operators, the crossover or mutation
 *    probability for variation operators); pass-through operators, such as the
 *    evaluation operators, return the probability of their child;
 *  - operate(), for the use as an ordinary operator.
 *
 *  \par XML
 *  A breeder operator is written as an element named after its type, whose
 *  attributes (such as the names of the register keys it uses) are written by
 *  writeContent(). Inside a breeder tree, Beagle::BreederNode::write() writes the
 *  element and puts the elements of the child nodes inside it.
 *
 *  \par Threading: parallel breeding
 *  In an OpenMP build, a replacement strategy breeds its offspring in parallel
 *  (Beagle::ReplacementStrategyOp::breedOffspring()) when every operator of its
 *  breeder tree answers true to isBreedParallelSafe(), when the System has no
 *  History component, and when `ec.omp.breed` is true. breed() is then called
 *  concurrently from several threads, on the same operator objects, each thread
 *  with its own context (cloned from the strategy's context) and its own
 *  randomizer (Beagle::System::getRandomizer()). The breeding pool is not
 *  modified while the offspring are bred. An operator is safe when its breed(),
 *  and the methods breed() calls (mate(), mutate(), evaluate(),
 *  selectOneIndividual()...), write no state shared between calls: no member, no
 *  register value, no component, only the context, the randomizer and the
 *  individuals it creates. The default is false, so that an operator the library
 *  does not know keeps the serial loop; the selection, crossover, mutation,
 *  evaluation and fitness invalidation operators of the library answer true. A
 *  subclass of one of them that overrides breed() (or one of the methods above)
 *  with shared state must override isBreedParallelSafe() to return false.
 *  Before the loop, prepareParallelBreeding() is called on every operator of the
 *  tree, outside any parallel region, so that an operator can write its shared
 *  state once (Beagle::EvaluationOp prepares the deme statistics, and
 *  Beagle::GP::EvaluationOp sizes the per-thread values of the primitives).
 *  After the loop and the deferred hall-of-fame updates,
 *  finishParallelBreeding() is called on the same operators, also when the loop
 *  threw, so that an operator can release that state.
 *  Inside the parallel loop, isBreedingInParallel() is true on the breeding
 *  thread; Beagle::EvaluationOp then defers its hall-of-fame updates, which the
 *  strategy applies in offspring order after the loop.
 *
 *  \par Breeding state
 *  A breeding loop gives each of its threads a BreedState, read by the
 *  operators through the protected static members: the parallel loop of
 *  Beagle::ReplacementStrategyOp::breedOffspring() one per thread, and a serial
 *  loop one for the calling thread through a SerialBreedScope (the serial loop
 *  of breedOffspring() and Beagle::EC::SteadyStateOp). The state resolves the
 *  History component once for the loop (getBreedHistory()), and lends reusable
 *  copies of the context (acquireScratchContext()), so that a crossover does
 *  not allocate a context per offspring. Outside of any loop, these members
 *  fall back to the per-call behaviour (a History lookup, a new context).
 */
class BreederOp : public Operator
{

public:

	//! BreederOp allocator type.
	typedef AbstractAllocT<BreederOp, Operator::Alloc>
		Alloc;
	//! BreederOp handle type.
	typedef PointerT<BreederOp, Operator::Handle>
		Handle;
	//! BreederOp bag type.
	typedef ContainerT<BreederOp, Operator::Bag>
		Bag;

	BreederOp(std::string inName = "Unnamed");
	//! Destroys the operator.
	virtual ~BreederOp()
	{ }

	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Produces one individual, using the operators of the child nodes.
	 *  \param inBreedingPool Individuals to breed from, usually the current deme;
	 *    its individuals are not modified.
	 *  \param inChild First child of this operator's node in the breeder tree (the
	 *    other children are its siblings); NULL for a leaf.
	 *  \param ioContext Evolutionary context; implementations may set its individual
	 *    handle and index.
	 *  \return The bred individual, which the replacement strategy puts in the new
	 *    deme.
	 *
	 *  The child node is passed by const reference (since 4.1.0; 4.0.0 passed the
	 *  handle by value), so that walking the tree from several breeding threads
	 *  writes no reference count. Mark an override `override`: one written with
	 *  the 4.0.0 signature still compiles, but hides this method instead of
	 *  overriding it, and is never called by the breeder tree.
	 */
	virtual Individual::Handle breed(Individual::Bag&           inBreedingPool,
	                                 const BreederNode::Handle& inChild,
	                                 Context&                   ioContext) = 0;

	/*!
	 *  \brief Returns the weight of this operator when its node is chosen among the
	 *    top-level nodes of a breeder tree.
	 *  \param inChild First child of this operator's node, for operators that return
	 *    the probability of their child; NULL for a leaf.
	 *  \return Breeding probability, in [0,1] for the built-in operators; the
	 *    replacement strategy logs a message when the top-level weights do not sum
	 *    to 1.
	 *
	 *  The child node is passed by const reference since 4.1.0, as in breed():
	 *  mark an override `override`, so that one with the 4.0.0 signature (a
	 *  handle by value) is a compile error instead of a method never called.
	 */
	virtual double getBreedingProba(const BreederNode::Handle& inChild) = 0;

	/*!
	 *  \brief Applies the operator to a whole deme, as an ordinary operator.
	 *  \param ioDeme Deme modified.
	 *  \param ioContext Evolutionary context of the operation.
	 */
	virtual void operate(Deme& ioDeme, Context& ioContext) = 0;

	virtual bool isBreedParallelSafe() const;
	virtual void prepareParallelBreeding(unsigned int inNumThreads, Context& ioContext);
	virtual void finishParallelBreeding(Context& ioContext);

protected:

	/*!
	 *  \brief Hall-of-fame update of an evaluation operator, deferred during a
	 *    parallel breeding (see Beagle::EvaluationOp::breed()).
	 *
	 *  An update without individual is a marker: it stands for an offspring that
	 *  the hall-of-fame filter of the operator found unable to enter any hall,
	 *  and is replayed with the operator's rejection probe (see
	 *  Beagle::EvaluationOp::HallOfFameFilter).
	 */
	struct DeferredHallOfFameUpdate
	{
		EvaluationOp*      mOperator;    //!< Evaluation operator whose updateHallOfFameWithIndividual() is called.
		Individual::Handle mIndividual;  //!< Individual evaluated, or a copy of it taken at the evaluation; NULL for a marker.
		unsigned int       mOffspring;   //!< Index of the offspring being bred when the individual was evaluated.
	};

	/*!
	 *  \brief State of one thread of a breeding loop (see "Breeding state" in the
	 *    class description).
	 *
	 *  Set by Beagle::ReplacementStrategyOp::breedOffspring() for each thread of
	 *  its parallel loop, and by a SerialBreedScope for a serial loop, for the
	 *  duration of the loop. Only the thread it belongs to reads or writes it.
	 */
	struct BreedState
	{
		bool                                  mParallel = false;           //!< True in the parallel loop of Beagle::ReplacementStrategyOp::breedOffspring(), false in a serial loop.
		const BreederNode*                    mAlternativeChild = NULL;  //!< Parallel loop: first child of the top-level node breeding the current offspring (NULL for a leaf).
		unsigned int                          mOffspring = 0;             //!< Index of the offspring being bred.
		std::vector<DeferredHallOfFameUpdate> mDeferred;                  //!< Parallel loop: hall-of-fame updates of the thread, in the order of the calls.
		std::vector<Pointer>                  mScratchContexts;           //!< Contexts lent by acquireScratchContext(), reused from one offspring to the next.
		unsigned int                          mScratchDepth = 0;          //!< Number of scratch contexts currently lent.
		Pointer                               mContextAlloc;              //!< Allocator of the `Context` concept, found at the first scratch context.
		const System*                         mSystem = NULL;             //!< System of the loop, whose History component is mHistory.
		History*                              mHistory = NULL;            //!< History component of mSystem, resolved when the state is set; always NULL in the parallel loop, which runs only without one.
		Individual::Bag*                      mSpares = NULL;             //!< Spare individuals of the thread (takeSpare(), giveSpare()); NULL when the loop recycles none.
		unsigned int                          mSpareDemand = 0;           //!< Number of takeSpare() calls of the thread with spares available or not.
	};

public:

	/*!
	 *  \brief Gives the calling thread a serial breeding state for the lifetime of
	 *    the object, unless the thread is already in a breeding loop.
	 *
	 *  A replacement strategy that breeds its offspring one after the other
	 *  declares a scope around its loop and calls nextOffspring() before each
	 *  offspring:
	 *  \code
	 *  BreederOp::SerialBreedScope lScope(ioContext.getSystem());
	 *  for(unsigned int i = 0; i < lCount; ++i) {
	 *      lScope.nextOffspring();
	 *      // ... call breed() on the chosen breeder node ...
	 *  }
	 *  \endcode
	 *  The operators of the loop then share one History lookup and reuse their
	 *  scratch contexts, with the same results as without the scope. Given a
	 *  deme, the scope also lends its spare individuals to the loop (see
	 *  "Recycled individuals" in Beagle::ReplacementStrategyOp): the selection
	 *  operators copy into them, the crossover operators give back the
	 *  offspring they drop, and recycle() gives back an individual the strategy
	 *  replaced. When the thread already has a breeding state (a loop nested in
	 *  another), the scope does nothing and the outer loop's state stays in
	 *  place.
	 *
	 *  \par Threading and life cycle
	 *  The state belongs to the calling thread; the scope must be destroyed in
	 *  the thread that built it, before the System it was built with.
	 */
	class SerialBreedScope
	{
	public:
		explicit SerialBreedScope(System& ioSystem, Deme* ioDeme = NULL);
		~SerialBreedScope();
		void nextOffspring();
		void recycle(Individual::Handle& ioIndividual);
		//! Not copyable: the scope owns the state it installed.
		SerialBreedScope(const SerialBreedScope&) = delete;
		//! Not assignable: the scope owns the state it installed.
		SerialBreedScope& operator=(const SerialBreedScope&) = delete;

	private:
		BreedState mState;      //!< State installed on the thread.
		bool       mInstalled;  //!< True if this scope installed mState (the thread had no state).
		Deme*      mDeme;       //!< Deme whose spares the loop uses, NULL if none.
	};

protected:

	static bool               isBreedingInParallel();
	static BreedState*        getBreedState();
	static BreedState*        getParallelBreedState();
	static History*           getBreedHistory(System& ioSystem);
	static Context*           acquireScratchContext(const Context& inOriginal);
	static void               releaseScratchContext();
	static Individual::Handle takeSpare(const Individual& inLike);
	static void               giveSpare(Individual::Handle& ioIndividual);

private:

	// Only ReplacementStrategyOp::breedOffspring() and SerialBreedScope set the thread's state.
	static void setBreedState(BreedState* inState);

	friend class ReplacementStrategyOp;
};

}


#endif // Beagle_Core_BreederOp_hpp
