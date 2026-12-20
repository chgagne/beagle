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
 *  \file   Beagle/Coev/Exchange.hpp
 *  \brief  Definition of the class Coev::Exchange.
 *
 *  Declares Beagle::Coev::Exchange, the component shared by the populations of
 *  one co-evolution, through which they exchange evaluation sets and their
 *  termination decisions.
 */

#ifndef Beagle_Coev_Exchange_hpp
#define Beagle_Coev_Exchange_hpp

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <set>
#include <string>
#include <thread>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Component.hpp"
#include "Beagle/Core/ConcurrentSystemsHint.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Coev/EvaluationOp.hpp"


namespace Beagle
{
namespace Coev
{

/*!
 *  \class Exchange Beagle/Coev/Exchange.hpp "Beagle/Coev/Exchange.hpp"
 *  \brief State shared by the populations of one co-evolution: evaluation sets and termination rendezvous.
 *  \ingroup COEVF
 *  \ingroup Sys
 *
 *  The program creates one Exchange per co-evolution and adds the same handle
 *  to the System of every population with Beagle::System::addComponent(),
 *  before Beagle::Evolver::initialize. Beagle::Coev::EvaluationOp and
 *  Beagle::Coev::TermBroadcastOp fetch it from their System in their init
 *  method, with find(): the component named "Coev-Exchange" (the default name),
 *  or else the one Exchange of the System under whatever name it was given.
 *  Several co-evolutions can run in one process, each with its own Exchange.
 *  The Exchange is the only object the population threads share; see the
 *  COEVF group page for the whole picture.
 *
 *  \par Evaluation
 *  Each population adds its evaluation sets with addSet. The sets wait in
 *  mPendingSets. The call that brings their number to the trigger sorts them by
 *  ID (EvaluationOp::EvalSet::mID, stable sort) and gives them to the
 *  evaluateSets method of the evaluation operator that made the call, in that
 *  operator's thread; it then empties the pending sets and increments
 *  mEvalGeneration. A blocking call that did not reach the trigger records
 *  mEvalGeneration and waits on mEvalCondition until the counter changes: its
 *  set was then evaluated. evaluateSets runs with the exchange locked: no other
 *  thread can add a set during the evaluation, and a set added from
 *  evaluateSets itself (the pending count then equals the trigger) throws.
 *
 *  \par
 *  If evaluateSets throws, the evaluation counts as done but failed
 *  (mFailedGeneration records it), the pending sets are dropped and the
 *  exchange is aborted. The threads waiting for that evaluation are released and
 *  each throws a Beagle::RunTimeException, since its sets were not evaluated;
 *  the original exception reaches the thread that evaluated.
 *
 *  \par Termination
 *  Every population's System is registered (registerSystem, done by
 *  Coev::TermBroadcastOp::init), and each population calls
 *  broadcastTermination once per generation. The calls of one generation form a
 *  round: each call ORs its flag into mTermReached and counts itself in
 *  mTermCount; the call that brings the count to the number of registered
 *  Systems stores the result in mTermResult, resets the round and increments
 *  mTermGeneration, and the other calls, waiting on mTermCondition for that
 *  counter to change, all return the stored result. So every population
 *  returns true if any of them passed true. A thread cannot start the next
 *  round before it has returned from this one, so mTermResult is still this
 *  round's result when the waiting threads read it.
 *
 *  \par Abort
 *  After abort() (or a failed evaluation), every thread waiting in addSet or
 *  broadcastTermination, and every later call to them, throws a
 *  Beagle::RunTimeException. A population that stops on an error can call
 *  abort() so that the others stop too instead of waiting for it. A
 *  population that ends normally can call it too: it releases the others, so a
 *  misconfigured run ends with an error instead of hanging.
 *
 *  \par Limits
 *  Use one Exchange per co-evolution run. Registered Systems are never
 *  removed, so an Exchange reused after its Systems are gone would wait for
 *  them at the next termination rendezvous. abort() called from another thread
 *  blocks while an evaluateSets is running, since that evaluation holds the
 *  lock. The first evaluation of each population must be blocking, and it must
 *  not be able to complete without sets from every population (the trigger is
 *  the number of sets all populations add per round, as in coev_symbreg: 4 sets
 *  from 2 populations): otherwise the termination rendezvous can complete
 *  before all Systems have registered.
 *
 *  \par
 *  One deme per population: the evaluation trigger and the termination
 *  rendezvous count one round per generation, while the operators run once per
 *  deme. A population with several demes would add several sets and make
 *  several termination calls per generation and fall out of step with the
 *  others, so the operators check at init (checkOneDeme) that `ec.pop.size` has
 *  one entry.
 *
 *  \par XML
 *  The Exchange has no parameters and no state worth saving: it writes an
 *  empty element, named after the component, in milestones and checks the
 *  element name when it reads it back:
 *  \code{.xml}
 *  <Coev-Exchange/>
 *  \endcode
 *  A System without an Exchange cannot read a milestone that holds this
 *  element.
 *
 *  \par Thread count
 *  The Exchange is a Beagle::ConcurrentSystemsHint. Constructed with the
 *  number of populations (Exchange(unsigned int, unsigned int, std::string)),
 *  it returns that number from getConcurrentSystems(), and in an OpenMP
 *  STATIC build with \c OMP_NUM_THREADS not set the default of
 *  `ec.omp.threads` of each population is max(1, omp_get_max_threads() /
 *  populations), so that the populations share the cores (see Beagle::OpenMP).
 *  The trigger counts sets, not populations, and the Systems register only
 *  after their parameters, so the Exchange cannot find the number itself:
 *  constructed with the trigger alone (the 4.0.0 constructor), it returns 0
 *  (unknown) and each population keeps the whole default.
 *
 *  \par Threading and life cycle
 *  Every member is protected by mMutex, except mTrigger and mPopulations (constant) and
 *  mEvaluatingThread (atomic), which tells addSet, abort and
 *  broadcastTermination whether they are called from inside evaluateSets,
 *  where the calling thread already holds the lock. The constructor marks the
 *  component registered and initialized, so that the Systems sharing it, which
 *  may be initialized in different threads at the same time, never write its
 *  flags.
 *  Each System sharing it must be initialized in the thread that evolves it
 *  (see Beagle::ConcurrentSystemsHint).
 *
 *  \sa Beagle::Coev::EvaluationOp, Beagle::Coev::TermBroadcastOp
 */
class Exchange : public Beagle::Component, public Beagle::ConcurrentSystemsHint
{

public:

	//! Coev::Exchange allocator type.
	typedef AbstractAllocT<Exchange, Beagle::Component::Alloc>
		Alloc;
	//! Coev::Exchange handle type.
	typedef PointerT<Exchange, Beagle::Component::Handle>
		Handle;
	//! Coev::Exchange bag type.
	typedef ContainerT<Exchange, Beagle::Component::Bag>
		Bag;

	explicit Exchange(unsigned int inTrigger, std::string inName = "Coev-Exchange");
	Exchange(unsigned int inTrigger, unsigned int inPopulations, std::string inName = "Coev-Exchange");
	//! Destructor.
	virtual ~Exchange()
	{ }

	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the trigger of the exchange.
	 *  \return Number of evaluation sets that start an evaluation.
	 */
	unsigned int getTrigger() const
	{
		return mTrigger;
	}

	/*!
	 *  \brief Returns the number of populations that share the exchange (Beagle::ConcurrentSystemsHint).
	 *  \return The number given to the constructor; 0 (unknown) if the
	 *    exchange was constructed with the trigger alone.
	 */
	virtual unsigned int getConcurrentSystems() const
	{
		return mPopulations;
	}

	static Handle find(System& ioSystem, const std::string& inOperatorName);
	static void   checkOneDeme(System& ioSystem, const std::string& inOperatorName);

	void abort();
	void addSet(EvaluationOp& inEvaluator, EvaluationOp::EvalSet& inSet, bool inBlocking);
	bool broadcastTermination(bool inTermReached);
	void registerSystem(const System& inSystem);

protected:

	unsigned int                 mTrigger;          //!< Number of sets that start an evaluation.
	unsigned int                 mPopulations;      //!< Number of populations sharing the exchange; 0 if unknown.
	std::mutex                   mMutex;            //!< Protects every member below except mEvaluatingThread.
	std::condition_variable      mEvalCondition;    //!< Signals the end of an evaluation, or an abort.
	std::condition_variable      mTermCondition;    //!< Signals the end of a termination round, or an abort.
	EvaluationOp::EvalSetVector  mPendingSets;      //!< Sets waiting for the next evaluation.
	unsigned long                mEvalGeneration;   //!< Number of evaluations done (or failed).
	unsigned long                mFailedGeneration; //!< Value of mEvalGeneration after a failed evaluation, 0 if none.
	std::set<const System*>      mSystems;          //!< Systems taking part in the termination rendezvous.
	unsigned int                 mTermCount;        //!< Calls received in the current termination round.
	bool                         mTermReached;      //!< Termination asked in the current round.
	bool                         mTermResult;       //!< Result of the last completed round.
	unsigned long                mTermGeneration;   //!< Number of termination rounds completed.
	bool                         mAborted;          //!< Whether the exchange was aborted.
	std::atomic<std::thread::id> mEvaluatingThread; //!< Thread running evaluateSets, if any.
};

}
}

#endif // Beagle_Coev_Exchange_hpp
