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
 *  \file   Beagle/Coev/Exchange.cpp
 *  \brief  Source code of class Coev::Exchange.
 *
 *  The evaluation and termination protocols are described in the class
 *  description, in Beagle/Coev/Exchange.hpp.
 */

#include "Beagle/Coev.hpp"

#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

using namespace Beagle;


/*!
 *  \brief Constructs a co-evolution exchange.
 *  \param inTrigger Number of evaluation sets that start an evaluation: the
 *    total number of sets that all the populations add in one generation (the
 *    number of populations when each adds one set). Must be greater than zero.
 *  \param inName Name of the component, which is also the name of its milestone
 *    element. Operators find an Exchange under any name when it is the only one
 *    of its System (see find()).
 *  \throw Beagle::RunTimeException If \p inTrigger is zero.
 *
 *  The exchange has nothing to register or initialize, and the same handle is
 *  added to several Systems, possibly initialized in different threads: it is
 *  marked registered and initialized here, so that no System writes its flags.
 */
Coev::Exchange::Exchange(unsigned int inTrigger, std::string inName) :
	Beagle::Component(inName),
	mTrigger(inTrigger),
	mPopulations(0),
	mEvalGeneration(0),
	mFailedGeneration(0),
	mTermCount(0),
	mTermReached(false),
	mTermResult(false),
	mTermGeneration(0),
	mAborted(false),
	mEvaluatingThread(std::thread::id())
{
	Beagle_StackTraceBeginM();
	if(inTrigger == 0) {
		throw Beagle_RunTimeExceptionM("the trigger of a Coev::Exchange (number of evaluation sets "
		                               "that start an evaluation) must be greater than zero!");
	}
	mRegistered = true;
	mInitialized = true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Constructs a co-evolution exchange that knows its number of populations.
 *  \param inTrigger Number of evaluation sets that start an evaluation, as in
 *    Exchange(unsigned int, std::string).
 *  \param inPopulations Number of populations (Systems) that share the
 *    exchange and evolve at the same time; returned by getConcurrentSystems().
 *    Must be from 1 to \p inTrigger, since every population adds at least one
 *    set per evaluation.
 *  \param inName Name of the component, as in Exchange(unsigned int, std::string).
 *  \throw Beagle::RunTimeException If \p inTrigger is zero, or \p inPopulations
 *    is zero or greater than \p inTrigger.
 *
 *  In an OpenMP STATIC build, the populations then share the cores by
 *  default; see the class description.
 */
Coev::Exchange::Exchange(unsigned int inTrigger, unsigned int inPopulations, std::string inName) :
	Exchange(inTrigger, inName)
{
	Beagle_StackTraceBeginM();
	if((inPopulations == 0) || (inPopulations > inTrigger)) {
		throw Beagle_RunTimeExceptionM("the number of populations of a Coev::Exchange (" + uint2str(inPopulations) +
		                               ") must be from 1 to the trigger (" + uint2str(inTrigger) + ")!");
	}
	mPopulations = inPopulations;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Finds the Coev::Exchange of a System.
 *  \param ioSystem System of a population; its components are searched.
 *  \param inOperatorName Name of the operator that looks for it, used in the messages.
 *  \return The component named "Coev-Exchange" if there is one, or else the
 *    only Coev::Exchange component of the System, whatever its name.
 *  \throw Beagle::RunTimeException If the System has no Coev::Exchange, or
 *    several and none named "Coev-Exchange".
 */
Coev::Exchange::Handle Coev::Exchange::find(System& ioSystem, const std::string& inOperatorName)
{
	Beagle_StackTraceBeginM();
	Component::Handle lDefault = ioSystem.haveComponent("Coev-Exchange");
	if(dynamic_cast<Exchange*>(lDefault.getPointer()) != NULL) return castHandleT<Exchange>(lDefault);
	Exchange::Handle         lFound;
	std::vector<std::string> lNames;
	for(System::iterator lItr = ioSystem.begin(); lItr != ioSystem.end(); ++lItr) {
		if(dynamic_cast<Exchange*>(lItr->second.getPointer()) == NULL) continue;
		lFound = castHandleT<Exchange>(lItr->second);
		lNames.push_back(lItr->first);
	}
	if(lNames.empty()) {
		throw Beagle_RunTimeExceptionM(std::string("co-evolution operator '") + inOperatorName +
		                               "' found no Coev::Exchange in its System: "
		                               "add a Coev::Exchange to the System (System::addComponent) "
		                               "of every population before initializing the evolver!");
	}
	if(lNames.size() > 1) {
		std::ostringstream lOSS;
		lOSS << "co-evolution operator '" << inOperatorName << "' found several Coev::Exchange components ";
		lOSS << "in its System (";
		for(unsigned int i = 0; i < lNames.size(); ++i) lOSS << (i == 0 ? "'" : ", '") << lNames[i] << "'";
		lOSS << ") and none named 'Coev-Exchange': add only one Coev::Exchange to the System of a population!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	return lFound;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks that the population of a coevolving System has one deme.
 *  \param ioSystem System of the population; `ec.pop.size` is read from its register.
 *  \param inOperatorName Name of the calling operator, used in the message.
 *  \throw Beagle::RunTimeException If `ec.pop.size` has more than one entry.
 *
 *  The co-evolution rendezvous (evaluation trigger and termination round) is per
 *  generation, but the operators run once per deme: with several demes, a
 *  population would take part several times per generation and fall out of step
 *  with the others. Called by the init method of Coev::EvaluationOp and
 *  Coev::TermBroadcastOp. Nothing is checked if `ec.pop.size` is not
 *  registered or is not a UIntArray.
 */
void Coev::Exchange::checkOneDeme(System& ioSystem, const std::string& inOperatorName)
{
	Beagle_StackTraceBeginM();
	if(ioSystem.getRegister().isRegistered("ec.pop.size") == false) return;
	const UIntArray* lPopSize = dynamic_cast<const UIntArray*>(ioSystem.getRegister()["ec.pop.size"].getPointer());
	if((lPopSize == NULL) || (lPopSize->size() <= 1)) return;
	std::ostringstream lOSS;
	lOSS << "co-evolution operator '" << inOperatorName << "': the population of a coevolving System ";
	lOSS << "must have one deme, but ec.pop.size has " << lPopSize->size() << " entries (";
	for(unsigned int i = 0; i < lPopSize->size(); ++i) lOSS << (i == 0 ? "" : ", ") << (*lPopSize)[i];
	lOSS << "). The co-evolution rendezvous ";
	lOSS << "(evaluation sets and termination) is per generation, and the operators run once per deme: ";
	lOSS << "with several demes, the population would fall out of step with the others. ";
	lOSS << "Give ec.pop.size a single value!";
	throw Beagle_RunTimeExceptionM(lOSS.str());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Aborts the co-evolution.
 *
 *  Threads waiting in addSet or broadcastTermination are released with a
 *  Beagle::RunTimeException, and so are later calls to these methods. Calling
 *  it several times has no further effect.
 *
 *  Called from evaluateSets (in the evaluating thread, which holds the lock),
 *  it only sets the flag: the threads waiting for that evaluation are released
 *  normally when it ends, and those waiting at the termination rendezvous are
 *  then woken and throw. Called from another thread while an evaluateSets
 *  runs, it blocks until that evaluation ends.
 */
void Coev::Exchange::abort()
{
	Beagle_StackTraceBeginM();
	if(mEvaluatingThread.load() == std::this_thread::get_id()) {
		// Called from evaluateSets: this thread already holds the lock, and the
		// waiting threads are released when the evaluation ends.
		mAborted = true;
		return;
	}
	{
		std::lock_guard<std::mutex> lLock(mMutex);
		mAborted = true;
	}
	mEvalCondition.notify_all();
	mTermCondition.notify_all();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds an evaluation set, evaluating the pending sets when the trigger is reached.
 *  \param inEvaluator Evaluation operator whose evaluateSets method is called
 *    (through Coev::EvaluationOp::evaluatePendingSets) if this set reaches the
 *    trigger.
 *  \param inSet Evaluation set to add. The set is copied, but the copy shares
 *    the individuals and the context, which evaluateSets modifies.
 *  \param inBlocking If true, returns only once the set is evaluated. The call
 *    that reaches the trigger always returns after the evaluation.
 *  \throw Beagle::RunTimeException If the number of pending sets already equals
 *    the trigger, if the exchange is aborted, or (blocking call) if the
 *    evaluation of this set failed in another thread.
 *
 *  The sets are sorted by ID (stable sort) before evaluateSets is called, with
 *  the exchange locked. A set added from evaluateSets throws (the pending
 *  count equals the trigger) instead of waiting for the lock forever. If
 *  evaluateSets throws, the exchange is aborted, the threads waiting for the
 *  evaluation throw, and the exception is rethrown to the caller; see the
 *  class description.
 */
void Coev::Exchange::addSet(EvaluationOp& inEvaluator, EvaluationOp::EvalSet& inSet, bool inBlocking)
{
	Beagle_StackTraceBeginM();
	if(mEvaluatingThread.load() == std::this_thread::get_id()) {
		// Called from evaluateSets: this thread holds the lock (reading the
		// members is safe), and the pending count equals the trigger.
		std::ostringstream lOSS;
		lOSS << "number of evaluation sets in co-evolution exchange '" << getName() << "' (";
		lOSS << mPendingSets.size() << ") is equal or bigger than the trigger value (";
		lOSS << mTrigger << "): a set cannot be added during an evaluation!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	std::unique_lock<std::mutex> lLock(mMutex);
	if(mAborted) {
		throw Beagle_RunTimeExceptionM(std::string("co-evolution exchange '") + getName() +
		                               "' was aborted: no evaluation set can be added!");
	}
	if(mPendingSets.size() >= mTrigger) {
		std::ostringstream lOSS;
		lOSS << "number of evaluation sets in co-evolution exchange '" << getName() << "' (";
		lOSS << mPendingSets.size() << ") is equal or bigger than the trigger value (";
		lOSS << mTrigger << ")!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	mPendingSets.push_back(inSet);
	if(mPendingSets.size() == mTrigger) {
		std::stable_sort(mPendingSets.begin(), mPendingSets.end(),
		                 [](const EvaluationOp::EvalSet& inLeft, const EvaluationOp::EvalSet& inRight) {
							 return inLeft.mID < inRight.mID;
						 });
		mEvaluatingThread.store(std::this_thread::get_id());
		try {
			inEvaluator.evaluatePendingSets(mPendingSets);
		} catch(...) {
			// Release the waiting threads (they throw: their sets were not
			// evaluated), then stop the co-evolution.
			mEvaluatingThread.store(std::thread::id());
			mPendingSets.clear();
			++mEvalGeneration;
			mFailedGeneration = mEvalGeneration;
			mAborted = true;
			lLock.unlock();
			mEvalCondition.notify_all();
			mTermCondition.notify_all();
			throw;
		}
		mEvaluatingThread.store(std::thread::id());
		mPendingSets.clear();
		++mEvalGeneration;
		const bool lAborted = mAborted;
		lLock.unlock();
		mEvalCondition.notify_all();
		if(lAborted) mTermCondition.notify_all();
	} else if(inBlocking) {
		const unsigned long lGeneration = mEvalGeneration;
		mEvalCondition.wait(lLock, [&]() {
			return (mEvalGeneration != lGeneration) || mAborted;
		});
		if(mEvalGeneration == lGeneration) {
			throw Beagle_RunTimeExceptionM(std::string("co-evolution exchange '") + getName() +
			                               "' was aborted while waiting for an evaluation!");
		}
		if(mFailedGeneration == lGeneration + 1) {
			throw Beagle_RunTimeExceptionM(std::string("evaluation failed in another population of exchange '") +
			                               getName() + "': this population's sets were not evaluated!");
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Waits for every registered System's termination check and combines them.
 *  \param inTermReached Whether the calling population reached its termination criterion.
 *  \return True if any registered population passed true in this round.
 *  \throw Beagle::RunTimeException If no System is registered, if the exchange is aborted,
 *    or if called from evaluateSets.
 *
 *  Each registered System's thread calls this method once per round
 *  (generation); the call returns when all of them have made it. The round is
 *  complete when the number of calls reaches the number of registered Systems,
 *  whichever threads made them; see the class description.
 */
bool Coev::Exchange::broadcastTermination(bool inTermReached)
{
	Beagle_StackTraceBeginM();
	if(mEvaluatingThread.load() == std::this_thread::get_id()) {
		throw Beagle_RunTimeExceptionM(std::string("termination cannot be broadcast from evaluateSets ") +
		                               "(co-evolution exchange '" + getName() + "')!");
	}
	std::unique_lock<std::mutex> lLock(mMutex);
	if(mAborted) {
		throw Beagle_RunTimeExceptionM(std::string("co-evolution exchange '") + getName() +
		                               "' was aborted: termination cannot be broadcast!");
	}
	if(mSystems.empty()) {
		throw Beagle_RunTimeExceptionM(std::string("no System is registered with co-evolution exchange '") +
		                               getName() + "': termination cannot be broadcast!");
	}
	if(inTermReached) mTermReached = true;
	if(++mTermCount >= mSystems.size()) {
		mTermResult = mTermReached;
		mTermReached = false;
		mTermCount = 0;
		++mTermGeneration;
		const bool lResult = mTermResult;
		lLock.unlock();
		mTermCondition.notify_all();
		return lResult;
	}
	const unsigned long lGeneration = mTermGeneration;
	mTermCondition.wait(lLock, [&]() {
		return (mTermGeneration != lGeneration) || mAborted;
	});
	if(mTermGeneration == lGeneration) {
		throw Beagle_RunTimeExceptionM(std::string("co-evolution exchange '") + getName() +
		                               "' was aborted while waiting for the termination broadcast!");
	}
	// No round can complete before this thread calls again, so mTermResult is this round's.
	return mTermResult;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the exchange from a milestone: an empty element.
 *  \param inIter XML iterator on the element.
 *  \param ioSystem Evolutionary system, unused.
 *  \throw Beagle::IOException If the element is not named after the component.
 *
 *  Only the element name is checked (Beagle::Component::readWithSystem); the
 *  exchange keeps its state.
 */
void Coev::Exchange::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle::Component::readWithSystem(inIter, ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers a System in the termination rendezvous.
 *  \param inSystem System of a population taking part in the co-evolution;
 *    only its address is kept.
 *
 *  Registering the same System again has no effect. Called by
 *  Coev::TermBroadcastOp::init.
 */
void Coev::Exchange::registerSystem(const System& inSystem)
{
	Beagle_StackTraceBeginM();
	std::lock_guard<std::mutex> lLock(mMutex);
	mSystems.insert(&inSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the content of the exchange: nothing, its state is not saved.
 *  \param ioStreamer XML streamer, unused.
 *  \param inIndent Whether the output is indented, unused.
 */
void Coev::Exchange::writeContent(Beagle::XML::Streamer&, bool) const
{ }
