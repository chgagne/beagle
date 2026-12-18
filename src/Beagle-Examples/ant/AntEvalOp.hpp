/*
 *  Artifical ant (ant)
 *  Copyright (C) 2006-2026 by Christian Gagne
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
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   ant/AntEvalOp.hpp
 *  \brief  Definition of the class AntEvalOp.
 *  \author Christian Gagne <cgagne@gmail.com>
 *
 *  Declares AntEvalOp, the evaluation operator of the artificial ant example,
 *  and defines the Ant group that documents the example as a whole.
 */

/*!
 *  \defgroup Ant Artificial Ant Example
 *  \brief Artificial ant (ant): GP programs that steer an ant along a food trail.
 *
 *  The artificial ant problem (Koza, 1992, pages 147-161) asks for a program that
 *  controls an ant on a toroidal grid so that it eats as many food pieces as
 *  possible within a budget of actions. The shipped grid, `santafe.trail`, is the
 *  32 by 32 Santa Fe trail with 89 food pieces. The example shows the GP pattern
 *  where the program does not compute a value but acts on an environment: the
 *  primitives are commands and a sensor, and the GP::Datum passed down the tree is
 *  the environment itself.
 *
 *  \par How the program is built
 *  The main routine (AntMain.cpp) follows the usual steps of an Open BEAGLE GP
 *  application:
 *  -# it fills a Beagle::GP::PrimitiveSet with the six primitives of the problem
 *     and hands it to Beagle::GP::PackageBase, which adds the GP types and
 *     operators to the System and, through its dependency Beagle::EC::Package,
 *     the generic ones and the default algorithm;
 *  -# it adds an AntSimulator to the System as a component, so that it is
 *     reachable by name ("AntSimulator"), configurable from a `<System>` element
 *     and written into milestones;
 *  -# it registers AntEvalOp as the evaluation operator
 *     (Beagle::System::setEvaluationOp());
 *  -# it builds a Beagle::Evolver, which reads `beagle.conf` and the command line,
 *     and runs the evolution on a new Beagle::Vivarium;
 *  -# it replays each member of the vivarium's hall-of-fame and logs the
 *     individual and the trail it leaves.
 *
 *  \par Primitives
 *  | Name | Class | Arguments | Effect |
 *  |---|---|---|---|
 *  | `IFA` | IfFoodAhead | 2 | Runs the first argument if the cell ahead holds food, the second otherwise. |
 *  | `P2` | Progn | 2 | Runs both arguments in order. |
 *  | `P3` | Progn | 3 | Runs the three arguments in order. |
 *  | `M` | Move | 0 | Moves the ant one cell forward. |
 *  | `L` | TurnLeft | 0 | Turns the ant 90 degrees counter-clockwise. |
 *  | `R` | TurnRight | 0 | Turns the ant 90 degrees clockwise. |
 *  `M`, `L` and `R` each use one action of the budget; sensing food is free.
 *  Every primitive returns immediately once the budget is spent.
 *
 *  \par Fitness
 *  AntEvalOp resets the simulator, runs the tree again and again until the
 *  action budget is spent, and returns the number of food pieces eaten as a
 *  Beagle::EC::FitnessSimple (to maximize). The budget is the `moves-max`
 *  attribute of the trail file: 600 for `santafe.trail`. The ReadMe gives 400,
 *  the default of the AntSimulator constructor, which the trail file replaces.
 *
 *  \par Configuration
 *  `beagle.conf` replaces the default algorithm with a generational loop:
 *  initialization by GP::InitHalfOp, tournament selection (size 7), GP crossover
 *  and the shrink, swap and insert mutations, evaluation, statistics, and two
 *  termination criteria, `ec.term.maxgen` (100) and `ec.term.maxfitness` (89,
 *  every food piece eaten). It sets `ec.pop.size` to 500 and the trail file
 *  name, `ant.trail.filename` (registered by AntEvalOp), to `santafe.trail`. The
 *  files `correct.xml`, `avoider.xml`, `quilter.xml`, `looks-without-moving.xml`,
 *  `moves-without-turning.xml` and `turns-without-looking.xml` hold hand-written
 *  individuals, each with a comment giving the fitness it should get (for some,
 *  with another action budget); the program does not read them.
 *
 *  \par Reference
 *  John R. Koza, "Genetic Programming: On the Programming of Computers by Means
 *  of Natural Selection", MIT Press, 1992, pages 147-161.
 */


#ifndef AntEvalOp_hpp
#define AntEvalOp_hpp

#include "Beagle/GP.hpp"
#include "AntSimulator.hpp"

#include <string>
#include <vector>


/*!
 *  \class AntEvalOp AntEvalOp.hpp "AntEvalOp.hpp"
 *  \brief Evaluation operator of the artificial ant: food eaten within the action budget.
 *  \ingroup Ant
 *
 *  AntEvalOp derives from Beagle::GP::EvaluationOp, which casts the individual
 *  and the context to their GP types and calls evaluate(GP::Individual&,
 *  GP::Context&). evaluate() is the only method a GP evaluation operator must
 *  write; the others here manage the AntSimulator the trees act on.
 *
 *  \par Algorithm
 *  For each individual: reset the simulator (original trail, ant at its start
 *  cell and direction, counters at 0), then call Beagle::GP::Individual::run()
 *  with the simulator as the datum, as long as the number of actions done is
 *  below the budget (AntSimulator::getMaxMoves()). A tree that finishes before
 *  the budget is spent is therefore run again from its root, with the ant where
 *  it stopped. The fitness is the number of food pieces eaten, as a
 *  Beagle::EC::FitnessSimple. Every terminal (`M`, `L`, `R`) uses one action, so
 *  each run of a tree uses at least one and the loop ends. With a budget of 0
 *  the tree is never run and the fitness is 0.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ant.trail.filename` | String | `santafe.trail` | XML file holding the `<AntSimulator>` element (trail and budget) read by init(). |
 *  The parameters of Beagle::EvaluationOp (halls-of-fame sizes) are also
 *  registered.
 *
 *  \par Threading and life cycle
 *  The trail is not owned by the operator: it is the System component named
 *  "AntSimulator", which the program must add before initialization (init()
 *  throws otherwise). init() takes that component as slot 0 of a
 *  Beagle::PerThreadT and loads the trail file into it, unless it already holds
 *  a trail (one read from a `<System>` element of a configuration file or from a
 *  milestone on restart), in which case the file is not read. Before each deme
 *  is evaluated, Beagle::GP::EvaluationOp::operate() calls
 *  setNumberOfThreads(), which gives every other thread its own copy of the
 *  simulator; evaluate() works on the calling thread's copy
 *  (Beagle::PerThreadT::local()), so that parallel evaluations do not share a
 *  trail. Slot 0 stays the System component: after a run it holds the trail of
 *  the last individual evaluated on thread 0, and that state is what milestones
 *  write.
 *
 *  \sa AntSimulator, IfFoodAhead, Move, Progn, TurnLeft, TurnRight
 */
class AntEvalOp : public Beagle::GP::EvaluationOp
{

public:

	//! AntEvalOp allocator type.
	typedef Beagle::AllocatorT<AntEvalOp, Beagle::GP::EvaluationOp::Alloc>
		Alloc;
	//! AntEvalOp handle type.
	typedef Beagle::PointerT<AntEvalOp, Beagle::GP::EvaluationOp::Handle>
		Handle;
	//! AntEvalOp bag type.
	typedef Beagle::ContainerT<AntEvalOp, Beagle::GP::EvaluationOp::Bag>
		Bag;

	explicit AntEvalOp();

	virtual Beagle::Fitness::Handle evaluate(Beagle::GP::Individual& inIndividual,
	                                         Beagle::GP::Context&    ioContext);
	virtual void                    init(Beagle::System& ioSystem);
	virtual void                    registerParams(Beagle::System& ioSystem);
	virtual void                    setNumberOfThreads(unsigned int inCount);

	/*!
	 *  \brief Returns the simulator of the calling thread.
	 *  \return Reference to the calling thread's AntSimulator; after evaluate(),
	 *    it holds the trail left by the individual just evaluated.
	 */
	inline AntSimulator& getSimulator()
	{
		return *mSimulator.local();
	}

	/*!
	 *  \brief Sets the simulator of slot 0 and gives the other slots copies of it.
	 *  \param inSimulator Simulator to use; it must already hold a trail.
	 *
	 *  Used by the main routine to evaluate individuals outside of an evolution,
	 *  with an operator that was never initialized: the number of slots is kept,
	 *  slot 0 becomes \p inSimulator, and setNumberOfThreads() fills the others
	 *  with copies.
	 */
	inline void setSimulator(AntSimulator::Handle inSimulator)
	{
		const unsigned int lCount = mSimulator.size();
		mSimulator.resize(1);
		mSimulator[0] = inSimulator;
		setNumberOfThreads(lCount);
	}

protected:

	Beagle::PerThreadT<AntSimulator::Handle> mSimulator;  //!< Ant simulators used to evaluate the fitnesses, one per thread.
	Beagle::String::Handle                   mTrailFileName;  //!< File from which the simulator is initialized.
};

#endif // AntEvalOp_hpp
