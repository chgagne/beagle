/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2010 by Christian Gagne and Marc Parizeau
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
 *  \file   Beagle/Coev/Exchange.hpp
 *  \brief  Definition of the class Coev::Exchange.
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
#include "Beagle/Core/System.hpp"
#include "Beagle/Coev/EvaluationOp.hpp"


namespace Beagle
{
namespace Coev
{

/*!
 *  \class Exchange Beagle/Coev/Exchange.hpp "Beagle/Coev/Exchange.hpp"
 *  \brief State shared by the populations of one co-evolution.
 *  \ingroup COEVF
 *
 *  The user creates one Exchange per co-evolution and adds the same handle to
 *  the System of every population with System::addComponent(), before
 *  Evolver::initialize. Coev::EvaluationOp and Coev::TermBroadcastOp fetch it
 *  from their System in their init method, with find(): the component named
 *  "Coev-Exchange" (the default name), or else the one Exchange of the System
 *  under whatever name it was given.
 *  Several co-evolutions can run in one process, each with its own Exchange.
 *
 *  Evaluation: each population adds its evaluation sets with addSet. When the
 *  number of pending sets reaches the trigger, the sets are sorted by their
 *  ID (EvalSet::mID, stable sort) and given to the evaluateSets method of the
 *  evaluation operator that added the last set, in that operator's thread.
 *  evaluateSets runs with the exchange locked: no other thread can add a set
 *  during the evaluation, and a set added from evaluateSets itself (the
 *  pending count then equals the trigger) throws. If evaluateSets throws, the
 *  threads waiting for that evaluation are released: each throws a
 *  Beagle::RunTimeException, since its sets were not evaluated. The exception
 *  reaches the thread that evaluated, and the exchange is aborted
 *  (see abort()).
 *
 *  Termination: every population's System is registered (registerSystem, done
 *  by Coev::TermBroadcastOp::init), and each population calls
 *  broadcastTermination once per generation. The call returns when every
 *  registered population has made it, and all calls return true if any of
 *  them passed true.
 *
 *  Abort: after abort() (or a failed evaluation), every thread waiting in
 *  addSet or broadcastTermination, and every later call to them, throws a
 *  Beagle::RunTimeException. A population that stops on an error can call
 *  abort() so that the others stop too instead of waiting for it. A
 *  population that ends normally can call it too: it releases the others, so a
 *  misconfigured run ends with an error instead of hanging.
 *
 *  Limits: use one Exchange per co-evolution run. Registered Systems are
 *  never removed, so an Exchange reused after its Systems are gone would
 *  wait for them at the next termination rendezvous. abort() called from
 *  another thread blocks while an evaluateSets is running, since that
 *  evaluation holds the lock. The first evaluation of each population must
 *  be blocking, and it must not be able to complete without sets from every
 *  population (the trigger is the number of sets all populations add per
 *  round, as in coev_symbreg: 4 sets from 2 populations): otherwise the
 *  termination rendezvous can complete before all Systems have registered.
 *
 *  One deme per population: the evaluation trigger and the termination
 *  rendezvous count one round per generation, while the operators run once per
 *  deme. A population with several demes would add several sets and make several
 *  termination calls per generation and fall out of step with the others, so
 *  the operators check at init (checkOneDeme) that ec.pop.size has one entry.
 *
 *  The Exchange has no parameters and no state worth saving: it writes an
 *  empty element in milestones and reads it back.
 */
class Exchange : public Beagle::Component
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
	virtual ~Exchange()
	{ }

	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	//! Return the number of evaluation sets that start an evaluation.
	unsigned int getTrigger() const
	{
		return mTrigger;
	}

	static Handle find(System& ioSystem, const std::string& inOperatorName);
	static void   checkOneDeme(System& ioSystem, const std::string& inOperatorName);

	void abort();
	void addSet(EvaluationOp& inEvaluator, EvaluationOp::EvalSet& inSet, bool inBlocking);
	bool broadcastTermination(bool inTermReached);
	void registerSystem(const System& inSystem);

protected:

	unsigned int                 mTrigger;          //!< Number of sets that start an evaluation.
	std::mutex                   mMutex;            //!< Protects every member below.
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
