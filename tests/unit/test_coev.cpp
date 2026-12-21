/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2026 by Christian Gagne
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

// Co-evolution on std threads (Open BEAGLE 4.0, Phase 7): Coev::Exchange holds
// the state the populations share (pending evaluation sets, termination
// rendezvous), the sets reach evaluateSets sorted by ID, and two exchanges in
// one process do not see each other's sets.
//
// Every wait on a worker thread is bounded: on a timeout the exchange is
// aborted, which releases the workers, and the test fails instead of hanging.
// If they are still not released, the program stops (CTest also has a timeout).

#include "doctest.h"

#include "Beagle/Coev.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <future>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace
{

using Beagle::Coev::EvaluationOp;
using Beagle::Coev::Exchange;

const std::chrono::seconds gTimeout(10);

// What the evaluation operators saw: one entry per evaluateSets call.
struct Record
{
	std::mutex                             mMutex;
	std::vector<std::vector<unsigned int>> mCalls;      // IDs given to each call
	std::vector<std::thread::id>           mThreads;    // thread of each call
	std::vector<std::string>               mEvaluators; // operator of each call
	std::vector<std::string>               mErrors;     // messages caught in evaluateSets

	std::size_t calls()
	{
		std::lock_guard<std::mutex> lLock(mMutex);
		return mCalls.size();
	}
};

// Minimal co-evolution evaluation operator. makeSets is not used.
class TestEvalOp : public EvaluationOp
{
public:
	enum Mode
	{
		eRecord,
		eThrow,
		eAddSet
	};

	TestEvalOp(Record& ioRecord, std::string inName, Mode inMode = eRecord) :
		EvaluationOp(inName),
		mRecord(ioRecord),
		mMode(inMode)
	{ }

	virtual void evaluateSets(EvalSetVector& ioSets)
	{
		{
			std::lock_guard<std::mutex> lLock(mRecord.mMutex);
			std::vector<unsigned int>   lIDs;
			for(const EvalSet& lSet : ioSets) lIDs.push_back(lSet.mID);
			mRecord.mCalls.push_back(lIDs);
			mRecord.mThreads.push_back(std::this_thread::get_id());
			mRecord.mEvaluators.push_back(getName());
		}
		if(mMode == eThrow) throw Beagle_RunTimeExceptionM("evaluateSets failed on purpose");
		if(mMode == eAddSet) {
			EvalSet lExtra;
			lExtra.mID = 99;
			try {
				addSet(lExtra, false);
			} catch(Beagle::RunTimeException& inException) {
				std::lock_guard<std::mutex> lLock(mRecord.mMutex);
				mRecord.mErrors.push_back(inException.getMessage());
			}
		}
	}

	virtual void makeSets(Beagle::Individual::Bag&, Beagle::Context::Handle)
	{ }

private:
	Record& mRecord;
	Mode    mMode;
};

EvaluationOp::EvalSet makeSet(unsigned int inID)
{
	EvaluationOp::EvalSet lSet;
	lSet.mID = inID;
	return lSet;
}

// A System holding the shared exchange.
Beagle::System::Handle makeSystem(Exchange::Handle inExchange)
{
	Beagle::System::Handle lSystem = new Beagle::System;
	if(inExchange != NULL) lSystem->addComponent(inExchange);
	return lSystem;
}

// Worker threads whose results (or exceptions) come back through futures.
class Workers
{
public:
	~Workers()
	{
		for(std::thread& lThread : mThreads) {
			if(lThread.joinable()) lThread.join();
		}
	}

	void start(std::function<void()> inFunction)
	{
		std::packaged_task<void()> lTask(inFunction);
		mFutures.push_back(lTask.get_future());
		mThreads.emplace_back(std::move(lTask));
	}

	// Wait for every worker. On a timeout, abort the exchanges (which releases
	// the workers) and return false; stop the program if that does not help.
	bool waitAll(const std::vector<Exchange*>& inExchanges)
	{
		bool lInTime = true;
		for(std::future<void>& lFuture : mFutures) {
			if(lFuture.wait_for(gTimeout) != std::future_status::ready) {
				lInTime = false;
				break;
			}
		}
		if(!lInTime) {
			for(Exchange* lExchange : inExchanges) lExchange->abort();
			for(std::future<void>& lFuture : mFutures) {
				if(lFuture.wait_for(gTimeout) != std::future_status::ready) {
					std::fprintf(stderr, "test_coev: worker threads still blocked after abort\n");
					std::fflush(stderr);
					std::_Exit(EXIT_FAILURE);
				}
			}
		}
		for(std::thread& lThread : mThreads) lThread.join();
		return lInTime;
	}

	// Message of the exception thrown by worker inIndex, "" if none.
	std::string error(std::size_t inIndex)
	{
		try {
			mFutures[inIndex].get();
		} catch(Beagle::Exception& inException) {
			return inException.getMessage();
		} catch(std::exception& inException) {
			return inException.what();
		}
		return "";
	}

	std::size_t size() const
	{
		return mFutures.size();
	}

private:
	std::vector<std::thread>       mThreads;
	std::vector<std::future<void>> mFutures;
};

} // namespace


TEST_CASE("Coev::Exchange: three blocking sets, given out of order, are evaluated once sorted by ID")
{
	Record           lRecord;
	Exchange::Handle lExchange = new Exchange(3);
	CHECK(lExchange->getTrigger() == 3);
	CHECK(lExchange->getName() == "Coev-Exchange");

	// One System and one operator per population, as in a co-evolution.
	const unsigned int                  lIDs[3] = {2, 0, 1};
	std::vector<Beagle::System::Handle> lSystems;
	std::vector<EvaluationOp::Handle>   lOps;
	for(unsigned int i = 0; i < 3; ++i) {
		lSystems.push_back(makeSystem(lExchange));
		lOps.push_back(new TestEvalOp(lRecord, "op" + std::to_string(lIDs[i])));
		lOps.back()->init(*lSystems.back());
	}

	std::vector<std::thread::id> lWorkerThreads(3);
	Workers                      lWorkers;
	for(unsigned int i = 0; i < 3; ++i) {
		lWorkers.start([&, i]() {
			lWorkerThreads[i] = std::this_thread::get_id();
			EvaluationOp::EvalSet lSet = makeSet(lIDs[i]);
			lOps[i]->addSet(lSet, true);
		});
		// Let the sets arrive in the order 2, 0, 1 (most of the time).
		std::this_thread::sleep_for(std::chrono::milliseconds(5));
	}
	REQUIRE(lWorkers.waitAll({lExchange.getPointer()}));
	for(std::size_t i = 0; i < lWorkers.size(); ++i) CHECK(lWorkers.error(i) == "");

	REQUIRE(lRecord.calls() == 1);
	CHECK(lRecord.mCalls[0] == std::vector<unsigned int>({0, 1, 2}));
	CHECK(std::find(lWorkerThreads.begin(), lWorkerThreads.end(), lRecord.mThreads[0]) != lWorkerThreads.end());
}

TEST_CASE("Coev::Exchange: a non-blocking set returns at once; the last set triggers the evaluation")
{
	Record           lRecord;
	Exchange::Handle lExchange = new Exchange(3);
	TestEvalOp       lFirst(lRecord, "first"), lSecond(lRecord, "second"), lLast(lRecord, "last");

	// Deterministic arrival order 2, 0, 1 from one thread.
	EvaluationOp::EvalSet lSet2 = makeSet(2), lSet0 = makeSet(0), lSet1 = makeSet(1);
	lExchange->addSet(lFirst, lSet2, false);
	CHECK(lRecord.calls() == 0);
	lExchange->addSet(lSecond, lSet0, false);
	CHECK(lRecord.calls() == 0);
	lExchange->addSet(lLast, lSet1, true);
	REQUIRE(lRecord.calls() == 1);
	CHECK(lRecord.mCalls[0] == std::vector<unsigned int>({0, 1, 2}));
	CHECK(lRecord.mEvaluators[0] == "last");
	CHECK(lRecord.mThreads[0] == std::this_thread::get_id());

	// Equal IDs keep their arrival order (stable sort), and the next round starts empty.
	EvaluationOp::EvalSet lA = makeSet(5), lB = makeSet(1), lC = makeSet(5);
	lA.mIndividuals.resize(1);
	lC.mIndividuals.resize(2);
	struct OrderOp : public EvaluationOp
	{
		std::vector<std::size_t> mSizes;
		virtual void             evaluateSets(EvalSetVector& ioSets)
		{
			for(const EvalSet& lSet : ioSets) mSizes.push_back(lSet.mIndividuals.size());
		}
		virtual void makeSets(Beagle::Individual::Bag&, Beagle::Context::Handle) { }
	} lOrderOp;
	lExchange->addSet(lOrderOp, lA, false);
	lExchange->addSet(lOrderOp, lB, false);
	lExchange->addSet(lOrderOp, lC, false);
	CHECK(lOrderOp.mSizes == std::vector<std::size_t>({0, 1, 2}));
}

TEST_CASE("Coev::Exchange: a set added while the pending count equals the trigger throws")
{
	Record                 lRecord;
	Exchange::Handle       lExchange = new Exchange(3);
	Beagle::System::Handle lSystem = makeSystem(lExchange);
	TestEvalOp             lAdder(lRecord, "adder", TestEvalOp::eAddSet);
	lAdder.init(*lSystem);
	TestEvalOp lOther(lRecord, "other");

	EvaluationOp::EvalSet lSet0 = makeSet(0), lSet1 = makeSet(1), lSet2 = makeSet(2);
	lExchange->addSet(lOther, lSet0, false);
	lExchange->addSet(lOther, lSet1, false);
	// The third set starts the evaluation, in which the operator adds a fourth.
	lExchange->addSet(lAdder, lSet2, true);
	REQUIRE(lRecord.calls() == 1);
	REQUIRE(lRecord.mErrors.size() == 1);
	CHECK(lRecord.mErrors[0].find("(3) is equal or bigger than the trigger value (3)") != std::string::npos);

	// The exchange still works afterwards.
	lExchange->addSet(lOther, lSet0, false);
	lExchange->addSet(lOther, lSet1, false);
	lExchange->addSet(lOther, lSet2, false);
	CHECK(lRecord.calls() == 2);
}

TEST_CASE("Coev::Exchange: evaluateSets throwing makes the waiting threads throw, and the evaluator gets the exception")
{
	Record                            lRecord;
	Exchange::Handle                  lExchange = new Exchange(3);
	std::vector<EvaluationOp::Handle> lOps;
	for(unsigned int i = 0; i < 3; ++i) {
		lOps.push_back(new TestEvalOp(lRecord, "op" + std::to_string(i), TestEvalOp::eThrow));
	}
	Workers lWorkers;
	for(unsigned int i = 0; i < 3; ++i) {
		lWorkers.start([&, i]() {
			EvaluationOp::EvalSet lSet = makeSet(i);
			lExchange->addSet(*lOps[i], lSet, true);
		});
	}
	REQUIRE(lWorkers.waitAll({lExchange.getPointer()}));
	REQUIRE(lRecord.calls() == 1);
	unsigned int lFailed = 0, lReleased = 0;
	for(std::size_t i = 0; i < lWorkers.size(); ++i) {
		const std::string lError = lWorkers.error(i);
		if(lError.find("evaluateSets failed on purpose") != std::string::npos) {
			++lFailed;
			CHECK(lRecord.mEvaluators[0] == "op" + std::to_string(i));
		} else if(lError.find("evaluation failed in another population of exchange 'Coev-Exchange'") != std::string::npos) {
			++lReleased;
		} else {
			FAIL_CHECK("unexpected result of worker ", i, ": '", lError, "'");
		}
	}
	CHECK(lFailed == 1);
	CHECK(lReleased == 2);

	// A non-blocking caller of a failed round already returned: it gets the
	// abort at its next call.
	{
		Exchange::Handle      lOther = new Exchange(2);
		TestEvalOp            lQuiet(lRecord, "quiet"), lThrower(lRecord, "thrower", TestEvalOp::eThrow);
		EvaluationOp::EvalSet lSetA = makeSet(0), lSetB = makeSet(1);
		lOther->addSet(lQuiet, lSetA, false);
		CHECK_THROWS_WITH_AS(lOther->addSet(lThrower, lSetB, true),
		                     doctest::Contains("evaluateSets failed on purpose"), Beagle::RunTimeException);
		CHECK_THROWS_WITH_AS(lOther->addSet(lQuiet, lSetA, false),
		                     doctest::Contains("was aborted"), Beagle::RunTimeException);
	}

	// The co-evolution is aborted: later calls throw instead of waiting forever.
	EvaluationOp::EvalSet lSet = makeSet(0);
	CHECK_THROWS_AS(lExchange->addSet(*lOps[0], lSet, true), Beagle::RunTimeException);
	Beagle::System::Handle lSystem = makeSystem(nullptr);
	lExchange->registerSystem(*lSystem);
	CHECK_THROWS_AS(lExchange->broadcastTermination(false), Beagle::RunTimeException);
}

TEST_CASE("Coev::Exchange: termination is broadcast to every registered System")
{
	Exchange::Handle                    lExchange = new Exchange(3);
	std::vector<Beagle::System::Handle> lSystems;
	for(unsigned int i = 0; i < 3; ++i) lSystems.push_back(makeSystem(lExchange));
	// Registering is idempotent (init may run more than once per System).
	for(unsigned int i = 0; i < 3; ++i) {
		lExchange->registerSystem(*lSystems[i]);
		lExchange->registerSystem(*lSystems[i]);
	}

	// Round k: population k%3 reaches its criterion when k%4 == 0.
	const unsigned int            lRounds = 200;
	std::vector<std::vector<int>> lResults(3, std::vector<int>(lRounds, -1));
	Workers                       lWorkers;
	for(unsigned int i = 0; i < 3; ++i) {
		lWorkers.start([&, i]() {
			for(unsigned int k = 0; k < lRounds; ++k) {
				const bool lMine = (k % 4 == 0) && (k % 3 == i);
				lResults[i][k] = lExchange->broadcastTermination(lMine) ? 1 : 0;
			}
		});
	}
	REQUIRE(lWorkers.waitAll({lExchange.getPointer()}));
	for(std::size_t i = 0; i < lWorkers.size(); ++i) CHECK(lWorkers.error(i) == "");
	unsigned int lWrong = 0;
	for(unsigned int i = 0; i < 3; ++i) {
		for(unsigned int k = 0; k < lRounds; ++k) {
			if(lResults[i][k] != ((k % 4 == 0) ? 1 : 0)) ++lWrong;
		}
	}
	CHECK(lWrong == 0);
	// Rounds 0 and 1 as in the plan: one true makes all true, then all false.
	CHECK(lResults[0][0] == 1);
	CHECK(lResults[1][0] == 1);
	CHECK(lResults[2][0] == 1);
	CHECK(lResults[0][1] == 0);
	CHECK(lResults[1][1] == 0);
	CHECK(lResults[2][1] == 0);
}

TEST_CASE("Coev::Exchange: two exchanges used at the same time do not mix their sets")
{
	Record                            lRecordA, lRecordB;
	Exchange::Handle                  lExchangeA = new Exchange(2);
	Exchange::Handle                  lExchangeB = new Exchange(2);
	const unsigned int                lRounds = 300;
	std::vector<EvaluationOp::Handle> lOps = {
		new TestEvalOp(lRecordA, "A0"), new TestEvalOp(lRecordA, "A1"),
		new TestEvalOp(lRecordB, "B0"), new TestEvalOp(lRecordB, "B1")};
	std::vector<Beagle::System::Handle> lSystems = {
		makeSystem(lExchangeA), makeSystem(lExchangeA), makeSystem(lExchangeB), makeSystem(lExchangeB)};
	for(unsigned int i = 0; i < 4; ++i) lOps[i]->init(*lSystems[i]);

	Workers lWorkers;
	for(unsigned int i = 0; i < 4; ++i) {
		// Pair A uses IDs 1 and 0, pair B IDs 11 and 10.
		const unsigned int lID = (i < 2 ? 0 : 10) + (1 - i % 2);
		lWorkers.start([&, i, lID]() {
			for(unsigned int k = 0; k < lRounds; ++k) {
				EvaluationOp::EvalSet lSet = makeSet(lID);
				lOps[i]->addSet(lSet, true);
			}
		});
	}
	REQUIRE(lWorkers.waitAll({lExchangeA.getPointer(), lExchangeB.getPointer()}));
	for(std::size_t i = 0; i < lWorkers.size(); ++i) CHECK(lWorkers.error(i) == "");

	REQUIRE(lRecordA.calls() == lRounds);
	REQUIRE(lRecordB.calls() == lRounds);
	unsigned int lWrongA = 0, lWrongB = 0;
	for(unsigned int k = 0; k < lRounds; ++k) {
		if(lRecordA.mCalls[k] != std::vector<unsigned int>({0, 1})) ++lWrongA;
		if(lRecordB.mCalls[k] != std::vector<unsigned int>({10, 11})) ++lWrongB;
		if(lRecordA.mEvaluators[k][0] != 'A') ++lWrongA;
		if(lRecordB.mEvaluators[k][0] != 'B') ++lWrongB;
	}
	CHECK(lWrongA == 0);
	CHECK(lWrongB == 0);
}

TEST_CASE("Coev::Exchange: abort releases threads waiting for an evaluation or a termination round")
{
	Record                 lRecord;
	Exchange::Handle       lExchange = new Exchange(2);
	Beagle::System::Handle lSystemA = makeSystem(nullptr), lSystemB = makeSystem(nullptr);
	lExchange->registerSystem(*lSystemA);
	lExchange->registerSystem(*lSystemB);
	TestEvalOp       lOp(lRecord, "op");
	std::atomic<int> lStarted(0);
	Workers          lWorkers;
	lWorkers.start([&]() {
		++lStarted;
		EvaluationOp::EvalSet lSet = makeSet(0);
		lExchange->addSet(lOp, lSet, true);       // waits for a second set
	});
	lWorkers.start([&]() {
		++lStarted;
		lExchange->broadcastTermination(false);  // waits for the second System
	});
	while(lStarted.load() < 2) std::this_thread::yield();
	std::this_thread::sleep_for(std::chrono::milliseconds(20));
	lExchange->abort();
	REQUIRE(lWorkers.waitAll({}));
	CHECK(lWorkers.error(0).find("aborted") != std::string::npos);
	CHECK(lWorkers.error(1).find("aborted") != std::string::npos);
	CHECK(lRecord.calls() == 0);
}

TEST_CASE("Coev::Exchange: setup errors")
{
	CHECK_THROWS_AS(Exchange(0), Beagle::RunTimeException);

	// Operators in a System without the exchange fail at init, naming it.
	Record                 lRecord;
	Beagle::System::Handle lSystem = makeSystem(nullptr);
	TestEvalOp             lOp(lRecord, "op");
	std::string            lMessage;
	try {
		lOp.init(*lSystem);
	} catch(Beagle::RunTimeException& inException) {
		lMessage = inException.getMessage();
	}
	CHECK(lMessage.find("Coev::Exchange") != std::string::npos);
	CHECK(lMessage.find("add a Coev::Exchange to the System") != std::string::npos);

	Beagle::Coev::TermBroadcastOp lTermOp;
	lMessage.clear();
	try {
		lTermOp.init(*lSystem);
	} catch(Beagle::RunTimeException& inException) {
		lMessage = inException.getMessage();
	}
	CHECK(lMessage.find("add a Coev::Exchange to the System") != std::string::npos);

	// An operator that was not initialized cannot add a set.
	EvaluationOp::EvalSet lSet = makeSet(0);
	CHECK_THROWS_AS(lOp.addSet(lSet), Beagle::RunTimeException);

	// With no registered System, termination cannot be broadcast.
	Exchange lExchange(1);
	CHECK_THROWS_AS(lExchange.broadcastTermination(false), Beagle::RunTimeException);
}

TEST_CASE("Coev::Exchange: one handle in several Systems, registered and initialized once, read and written as an empty element")
{
	Exchange::Handle lExchange = new Exchange(2);
	// Marked registered and initialized at construction: Systems initialized in
	// different threads never write the flags of the shared component.
	CHECK(lExchange->hasRegisteredParams());
	CHECK(lExchange->isInitialized());

	Beagle::System::Handle lSystemA = makeSystem(lExchange);
	Beagle::System::Handle lSystemB = makeSystem(lExchange);
	CHECK(lSystemA->getComponent("Coev-Exchange").getPointer() == lExchange.getPointer());
	CHECK(lSystemB->getComponent("Coev-Exchange").getPointer() == lExchange.getPointer());

	// TermBroadcastOp::init registers its System with the exchange.
	Beagle::Coev::TermBroadcastOp lTermA, lTermB;
	lTermA.init(*lSystemA);
	lTermB.init(*lSystemB);
	Workers          lWorkers;
	std::vector<int> lResults(2, -1);
	lWorkers.start([&]() { lResults[0] = lExchange->broadcastTermination(true) ? 1 : 0; });
	lWorkers.start([&]() { lResults[1] = lExchange->broadcastTermination(false) ? 1 : 0; });
	REQUIRE(lWorkers.waitAll({lExchange.getPointer()}));
	CHECK(lResults == std::vector<int>({1, 1}));

	std::ostringstream lOSS;
	{
		Beagle::XML::Streamer lStreamer(lOSS);
		lExchange->write(lStreamer, false);
	}
	std::string lWritten = lOSS.str();
	while(!lWritten.empty() && (lWritten.back() == '\n')) lWritten.pop_back();
	CHECK(lWritten == "<Coev-Exchange/>");

	std::istringstream    lIn(lOSS.str());
	Beagle::XML::Document lDocument(lIn);
	CHECK_NOTHROW(lExchange->readWithSystem(lDocument.getFirstDataTag(), *lSystemA));
	CHECK(lExchange->getTrigger() == 2);

	std::istringstream    lWrongIn("<Other/>");
	Beagle::XML::Document lWrong(lWrongIn);
	CHECK_THROWS_AS(lExchange->readWithSystem(lWrong.getFirstDataTag(), *lSystemA), Beagle::IOException);
}

TEST_CASE("Coev operators find a Coev::Exchange added under another name")
{
	Record                 lRecord;
	Exchange::Handle       lExchange = new Exchange(1, "MyExchange");
	Beagle::System::Handle lSystem = makeSystem(lExchange);
	TestEvalOp             lOp(lRecord, "op");
	CHECK_NOTHROW(lOp.init(*lSystem));
	Beagle::Coev::TermBroadcastOp lTermOp;
	CHECK_NOTHROW(lTermOp.init(*lSystem));

	// Two exchanges in one System, neither of them with the default name: which
	// one to use is ambiguous.
	Beagle::System::Handle lTwo = makeSystem(new Exchange(1, "ExchangeA"));
	lTwo->addComponent(new Exchange(1, "ExchangeB"));
	TestEvalOp  lOp2(lRecord, "op2");
	std::string lMessage;
	try {
		lOp2.init(*lTwo);
	} catch(Beagle::RunTimeException& inException) {
		lMessage = inException.getMessage();
	}
	CHECK(lMessage.find("ExchangeA") != std::string::npos);
	CHECK(lMessage.find("ExchangeB") != std::string::npos);
}

TEST_CASE("coev-island-01: Coev operators reject a population with several demes at init")
{
	// The evaluation trigger and the termination rendezvous are per generation,
	// while the operators run once per deme.
	Record                    lRecord;
	Exchange::Handle          lExchange = new Exchange(1);
	Beagle::System::Handle    lSystem = makeSystem(lExchange);
	Beagle::UIntArray::Handle lPopSize = new Beagle::UIntArray(1, 10);
	lSystem->getRegister().insertEntry("ec.pop.size", lPopSize,
	                                   Beagle::Register::Description("Population size", "UIntArray", "10", ""));

	// One deme: accepted.
	TestEvalOp lOp(lRecord, "op");
	CHECK_NOTHROW(lOp.init(*lSystem));

	// Two demes: both operators stop with a message that explains why.
	lPopSize->push_back(10);
	TestEvalOp  lOp2(lRecord, "op2");
	std::string lMessage;
	try {
		lOp2.init(*lSystem);
	} catch(Beagle::RunTimeException& inException) {
		lMessage = inException.getMessage();
	}
	CHECK(lMessage.find("'op2'") != std::string::npos);
	CHECK(lMessage.find("ec.pop.size has 2 entries (10, 10)") != std::string::npos);
	CHECK(lMessage.find("per generation") != std::string::npos);

	Beagle::Coev::TermBroadcastOp lTermOp;
	lMessage.clear();
	try {
		lTermOp.init(*lSystem);
	} catch(Beagle::RunTimeException& inException) {
		lMessage = inException.getMessage();
	}
	CHECK(lMessage.find("must have one deme") != std::string::npos);
}

namespace
{

// An initialized system with the GP package on one set holding X (silent logger).
Beagle::System::Handle makeGPSystemX(Beagle::GP::Primitive::Handle inX)
{
	Beagle::GP::PrimitiveSet::Handle lSet = new Beagle::GP::PrimitiveSet;
	lSet->insert(new Beagle::GP::Add);
	lSet->insert(inX);
	Beagle::GP::PrimitiveSuperSet::Handle lSuperSet = new Beagle::GP::PrimitiveSuperSet;
	lSuperSet->insert(lSet);
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::GP::PackageBase(lSuperSet));
	lSystem->replaceComponentsByConcepts();
	lSystem->registerComponentParams();
	Beagle::castObjectT<Beagle::UInt&>(*lSystem->getRegister()["lg.console.level"]).getWrappedValue() = 0;
	Beagle::castObjectT<Beagle::String&>(*lSystem->getRegister()["lg.file.name"]).getWrappedValue() = "";
	lSystem->initComponents();
	return lSystem;
}

double tokenValue(Beagle::GP::Primitive& ioPrimitive)
{
	Beagle::Double lValue;
	ioPrimitive.getValue(lValue);
	return lValue.getWrappedValue();
}

// Sets X (and, if asked, an unknown name Z) on the context of each set.
class SetValueEvalOp : public Beagle::Coev::GPEvaluationOp
{
public:
	SetValueEvalOp() :
		Beagle::Coev::GPEvaluationOp("SetValueEvalOp")
	{ }

	virtual void evaluateSets(EvalSetVector& ioSets)
	{
		for(EvalSet& lSet : ioSets) {
			Beagle::GP::Context& lContext = Beagle::castObjectT<Beagle::GP::Context&>(*lSet.mContext);
			setValue("X", Beagle::Double(mValue), lContext);
			setValue("X", Beagle::Double(mValue + lSet.mID), lContext);
			if(mSetUnknown) {
				try {
					setValue("Z", Beagle::Double(0.0), lContext);
				} catch(Beagle::RunTimeException& inException) {
					mMessages.push_back(inException.getMessage());
				}
			}
		}
		if(mThrow) throw Beagle_RunTimeExceptionM("evaluateSets failed on purpose");
	}

	virtual void makeSets(Beagle::Individual::Bag&, Beagle::Context::Handle)
	{ }

	double                   mValue = 0.0;
	bool                     mSetUnknown = false;
	bool                     mThrow = false;
	std::vector<std::string> mMessages;
};

} // namespace

TEST_CASE("Coev::GPEvaluationOp::setValue reaches each System's current primitives and keeps the 4.0.0 message")
{
	// Two populations with their own System, as in a co-evolution.
	Beagle::GP::Primitive::Handle lXA = new Beagle::GP::TokenT<Beagle::Double>("X", Beagle::Double(0.0));
	Beagle::GP::Primitive::Handle lXB = new Beagle::GP::TokenT<Beagle::Double>("X", Beagle::Double(0.0));
	Beagle::System::Handle        lSystemA = makeGPSystemX(lXA);
	Beagle::System::Handle        lSystemB = makeGPSystemX(lXB);
	Beagle::GP::Context::Handle   lContextA = new Beagle::GP::Context;
	Beagle::GP::Context::Handle   lContextB = new Beagle::GP::Context;
	lContextA->setSystemHandle(lSystemA);
	lContextB->setSystemHandle(lSystemB);
	Exchange::Handle lExchange = new Exchange(3);
	SetValueEvalOp   lOp;
	lOp.mSetUnknown = true;

	// Round 1: sets 0 and 2 share context A.
	Beagle::Individual::Bag lNone;
	EvaluationOp::EvalSet   lSet0(lNone, lContextA, 0), lSet1(lNone, lContextB, 1), lSet2(lNone, lContextA, 2);
	lOp.mValue = 10.0;
	lExchange->addSet(lOp, lSet0, false);
	lExchange->addSet(lOp, lSet1, false);
	lExchange->addSet(lOp, lSet2, true);
	CHECK(tokenValue(*lXA) == 12.0);
	CHECK(tokenValue(*lXB) == 11.0);
	REQUIRE(lOp.mMessages.size() == 3);
	for(const std::string& lMessage : lOp.mMessages) {
		CHECK(lMessage == "The primitive named 'Z' was not found in any of the primitive sets. Maybe the primitive "
		                  "was not properly inserted or the name is mispelled.");
	}

	// Round 2 throws: the tables are ended all the same.
	lOp.mSetUnknown = false;
	lOp.mThrow = true;
	lOp.mValue = 15.0;
	Exchange::Handle lFailing = new Exchange(2);
	lFailing->addSet(lOp, lSet0, false);
	CHECK_THROWS_AS(lFailing->addSet(lOp, lSet1, true), Beagle::RunTimeException);
	CHECK(tokenValue(*lXA) == 15.0);
	CHECK(tokenValue(*lXB) == 16.0);
	lOp.mThrow = false;

	// System A's set is read again with a new X object, as at a restart.
	Beagle::GP::Primitive::Handle  lNewXA = new Beagle::GP::TokenT<Beagle::Double>("X", Beagle::Double(0.0));
	Beagle::GP::PrimitiveSuperSet& lSuperSetA =
		Beagle::castObjectT<Beagle::GP::PrimitiveSuperSet&>(*lSystemA->getComponent("GP-PrimitiveSuperSet"));
	lSuperSetA.getPrimitiveMap()["X"] = lNewXA;
	std::istringstream    lISS("<GP-PrimitiveSuperSet><GP-PrimitiveSet><GP-Primitive name=\"X\"/></GP-PrimitiveSet></GP-PrimitiveSuperSet>");
	Beagle::XML::Document lDocument;
	lDocument.parse(lISS, "test");
	lSuperSetA.readWithSystem(lDocument.getFirstDataTag(), *lSystemA);

	lOp.mValue = 20.0;
	lExchange->addSet(lOp, lSet0, false);
	lExchange->addSet(lOp, lSet1, false);
	lExchange->addSet(lOp, lSet2, true);
	CHECK(tokenValue(*lNewXA) == 22.0);
	CHECK(tokenValue(*lXA) == 15.0);
	CHECK(tokenValue(*lXB) == 21.0);
}

TEST_CASE("Coev::Exchange: the number of populations is a hint of concurrent Systems (V6)")
{
	// The 4.0.0 constructor does not know it: no share of the threads.
	Exchange lUnknown(4);
	CHECK(lUnknown.getConcurrentSystems() == 0);
	Exchange lKnown(4, 2);
	CHECK(lKnown.getConcurrentSystems() == 2);
	CHECK(lKnown.getTrigger() == 4);
	CHECK(lKnown.getName() == "Coev-Exchange");
	Exchange lNamed(2, 2, "Other-Exchange");
	CHECK(lNamed.getName() == "Other-Exchange");
	CHECK(lNamed.getConcurrentSystems() == 2);
	// Every population adds at least one set per evaluation.
	CHECK_THROWS_AS(Exchange(2, 0), Beagle::RunTimeException);
	CHECK_THROWS_AS(Exchange(2, 3), Beagle::RunTimeException);
	CHECK_THROWS_AS(Exchange(0, 1), Beagle::RunTimeException);

	// Found among the components of a System.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addComponent(new Exchange(4, 2));
	CHECK(Beagle::ConcurrentSystemsHint::findConcurrentSystems(*lSystem) == 2);
}

namespace
{

// A tree that adds inLeaves copies of X: ADD(X, ADD(X, ... X)), on primitive set 0.
Beagle::GP::Tree::Handle makeSumOfX(Beagle::GP::PrimitiveSet& ioSet, unsigned int inLeaves)
{
	Beagle::GP::Tree::Handle lTree = new Beagle::GP::Tree;
	lTree->setPrimitiveSetIndex(0);
	for(unsigned int i = inLeaves; i > 1; --i) {
		lTree->push_back(Beagle::GP::Node(ioSet.getPrimitiveByName("ADD"), 2 * i - 1));
		lTree->push_back(Beagle::GP::Node(ioSet.getPrimitiveByName("X"), 1));
	}
	lTree->push_back(Beagle::GP::Node(ioSet.getPrimitiveByName("X"), 1));
	return lTree;
}

// Evaluates its first set with evaluateSetParallel: each fitness is the sum of
// the tree's results for X = 0.25, 0.5, ..., 5 (20 cases), so a tree of k
// leaves scores k x 52.5 exactly. Records the OpenMP thread numbers seen.
class ParallelEvalOp : public Beagle::Coev::GPEvaluationOp
{
public:
	ParallelEvalOp() :
		Beagle::Coev::GPEvaluationOp("ParallelEvalOp")
	{ }

	virtual void evaluateSets(EvalSetVector& ioSets)
	{
		evaluateSetParallel(ioSets[0], [this](Beagle::Individual& ioIndividual, Beagle::Context& ioContext) {
			return evaluateOne(ioIndividual, ioContext);
		});
	}

	Beagle::Fitness::Handle evaluateOne(Beagle::Individual& ioIndividual, Beagle::Context& ioContext)
	{
		Beagle::GP::Individual& lIndividual = Beagle::castObjectT<Beagle::GP::Individual&>(ioIndividual);
		Beagle::GP::Context&    lContext = Beagle::castObjectT<Beagle::GP::Context&>(ioContext);
		{
			std::lock_guard<std::mutex> lLock(mMutex);
#if defined(BEAGLE_HAVE_OPENMP)
			mThreads.push_back(omp_get_thread_num());
#else
			mThreads.push_back(0);
#endif
			for(std::size_t i = 0; i < mThrowAt.size(); ++i) {
				if(&ioIndividual == mThrowAt[i]) {
					throw Beagle_RunTimeExceptionM(std::string("failed on purpose at ") + Beagle::uint2str(i));
				}
			}
		}
		if(&ioIndividual == mNullAt) return Beagle::Fitness::Handle(NULL);
		Beagle::GP::Individual::Handle lOld = lContext.getIndividualHandle();
		lContext.setIndividualHandle(&lIndividual);
		double lSum = 0.0;
		for(unsigned int c = 1; c <= 20; ++c) {
			setValue("X", Beagle::Double(0.25 * c), lContext);
			Beagle::Double lResult;
			lIndividual.run(lResult, lContext);
			lSum += lResult.getWrappedValue();
		}
		lContext.setIndividualHandle(lOld);
		return new Beagle::EC::FitnessSimple(lSum);
	}

	virtual void makeSets(Beagle::Individual::Bag&, Beagle::Context::Handle)
	{ }

	std::mutex                       mMutex;
	std::vector<int>                 mThreads;
	std::vector<Beagle::Individual*> mThrowAt;
	Beagle::Individual*              mNullAt = nullptr;
};

// A population of inSize GP individuals over X and ADD, individual i with (i % 5) + 1 leaves.
Beagle::Individual::Bag makeSumPopulation(Beagle::GP::PrimitiveSet& ioSet, unsigned int inSize)
{
	Beagle::Individual::Bag lBag;
	for(unsigned int i = 0; i < inSize; ++i) {
		Beagle::GP::Individual::Handle lIndividual = new Beagle::GP::Individual;
		lIndividual->push_back(makeSumOfX(ioSet, (i % 5) + 1));
		lBag.push_back(lIndividual);
	}
	return lBag;
}

// Runs one round of a one-set exchange with ParallelEvalOp; returns the fitness values.
std::vector<double> runParallelRound(ParallelEvalOp& ioOp, Beagle::Individual::Bag& ioBag, Beagle::Context::Handle ioContext)
{
	for(std::size_t i = 0; i < ioBag.size(); ++i) ioBag[i]->setFitness(NULL);
	Exchange::Handle      lExchange = new Exchange(1);
	EvaluationOp::EvalSet lSet(ioBag, ioContext, 0);
	lExchange->addSet(ioOp, lSet, true);
	std::vector<double> lValues;
	for(std::size_t i = 0; i < ioBag.size(); ++i) {
		REQUIRE(ioBag[i]->getFitness().getPointer() != nullptr);
		CHECK(ioBag[i]->getFitness()->isValid());
		lValues.push_back(Beagle::castObjectT<Beagle::EC::FitnessSimple&>(*ioBag[i]->getFitness()).getValue());
	}
	return lValues;
}

} // namespace

TEST_CASE("Coev::EvaluationOp::evaluateSetParallel gives the serial fitnesses and counters, with per-thread GP contexts")
{
	Beagle::GP::PrimitiveSet::Handle lPrimitives = new Beagle::GP::PrimitiveSet;
	lPrimitives->insert(new Beagle::GP::Add);
	lPrimitives->insert(new Beagle::GP::TokenT<Beagle::Double>("X", Beagle::Double(0.0)));
	Beagle::System::Handle      lSystem = makeGPSystemX(lPrimitives->getPrimitiveByName("X"));
	Beagle::GP::Context::Handle lContext = Beagle::castHandleT<Beagle::GP::Context>(
		lSystem->getFactory().getConceptAllocator("Context")->allocate());
	lContext->setSystemHandle(lSystem);

	const unsigned int      lSize = 64;
	Beagle::Individual::Bag lBag = makeSumPopulation(*lPrimitives, lSize);
	ParallelEvalOp          lOp;

	// The serial reference: the same function called in index order on the set's context.
	std::vector<double> lSerial;
	for(unsigned int i = 0; i < lSize; ++i) {
		Beagle::Fitness::Handle lFitness = lOp.evaluateOne(*lBag[i], *lContext);
		lSerial.push_back(Beagle::castObjectT<Beagle::EC::FitnessSimple&>(*lFitness).getValue());
		CHECK(lSerial.back() == 52.5 * ((i % 5) + 1));
	}

	std::vector<unsigned int> lThreadCounts = {1};
#if defined(BEAGLE_USE_OMP_R)
	lThreadCounts.push_back(4);
#endif
	unsigned int lRounds = 0;
	for(unsigned int lThreads : lThreadCounts) {
		CAPTURE(lThreads);
#if defined(BEAGLE_USE_OMP_R)
		Beagle::castObjectT<Beagle::UInt&>(*lSystem->getRegister()["ec.omp.threads"]).getWrappedValue() = lThreads;
#endif
		lOp.mThreads.clear();
		CHECK(runParallelRound(lOp, lBag, lContext) == lSerial);
		++lRounds;
		CHECK(lContext->getProcessedDeme() == lRounds * lSize);
		CHECK(lContext->getTotalProcessedDeme() == lRounds * lSize);
		CHECK(lContext->getProcessedVivarium() == lRounds * lSize);
		CHECK(lContext->getTotalProcessedVivarium() == lRounds * lSize);
		CHECK(lOp.mThreads.size() == lSize);
		std::set<int> lSeen(lOp.mThreads.begin(), lOp.mThreads.end());
#if defined(BEAGLE_USE_OMP_R)
		if(omp_get_num_procs() >= static_cast<int>(lThreads)) CHECK(lSeen.size() == lThreads);
#elif defined(BEAGLE_USE_OMP_NR)
		// DYNAMIC mode has no ec.omp.threads: the team has the runtime's count
		// (OpenMP::getMaxNumThreads()), and a dynamic schedule does not promise
		// each thread an iteration.
		const unsigned int lMax = Beagle::castHandleT<Beagle::OpenMP>(lSystem->getComponent("OpenMP"))->getMaxNumThreads();
		CHECK(lSeen.size() >= 1);
		CHECK(lSeen.size() <= lMax);
		for(int lThread : lSeen) CHECK(lThread < static_cast<int>(lMax));
#else
		CHECK(lSeen.size() == 1);
#endif
	}
}

TEST_CASE("Coev::EvaluationOp::evaluateSetParallel rethrows the exception of the lowest index and assigns the fitnesses before it")
{
	Beagle::GP::PrimitiveSet::Handle lPrimitives = new Beagle::GP::PrimitiveSet;
	lPrimitives->insert(new Beagle::GP::Add);
	lPrimitives->insert(new Beagle::GP::TokenT<Beagle::Double>("X", Beagle::Double(0.0)));
	Beagle::System::Handle      lSystem = makeGPSystemX(lPrimitives->getPrimitiveByName("X"));
	Beagle::GP::Context::Handle lContext = Beagle::castHandleT<Beagle::GP::Context>(
		lSystem->getFactory().getConceptAllocator("Context")->allocate());
	lContext->setSystemHandle(lSystem);

	const unsigned int      lSize = 40;
	Beagle::Individual::Bag lBag = makeSumPopulation(*lPrimitives, lSize);
	ParallelEvalOp          lOp;
	lOp.mThrowAt = {lBag[33].getPointer(), lBag[7].getPointer(), lBag[21].getPointer()};
	std::string lMessage;
	try {
		runParallelRound(lOp, lBag, lContext);
	} catch(Beagle::RunTimeException& inException) {
		lMessage = inException.getMessage();
	}
	CHECK(lMessage == "failed on purpose at 1");
	for(unsigned int i = 0; i < lSize; ++i) {
		CAPTURE(i);
		if(i < 7) {
			REQUIRE(lBag[i]->getFitness().getPointer() != nullptr);
			CHECK(Beagle::castObjectT<Beagle::EC::FitnessSimple&>(*lBag[i]->getFitness()).getValue() == 52.5 * ((i % 5) + 1));
		} else {
			CHECK(lBag[i]->getFitness().getPointer() == nullptr);
		}
	}
	CHECK(lContext->getProcessedDeme() == 7);
	CHECK(lContext->getTotalProcessedVivarium() == 7);
}

TEST_CASE("Coev::EvaluationOp::evaluateSetParallel throws for an evaluation that returns NULL")
{
	Beagle::GP::PrimitiveSet::Handle lPrimitives = new Beagle::GP::PrimitiveSet;
	lPrimitives->insert(new Beagle::GP::Add);
	lPrimitives->insert(new Beagle::GP::TokenT<Beagle::Double>("X", Beagle::Double(0.0)));
	Beagle::System::Handle      lSystem = makeGPSystemX(lPrimitives->getPrimitiveByName("X"));
	Beagle::GP::Context::Handle lContext = Beagle::castHandleT<Beagle::GP::Context>(
		lSystem->getFactory().getConceptAllocator("Context")->allocate());
	lContext->setSystemHandle(lSystem);
	Beagle::Individual::Bag lBag = makeSumPopulation(*lPrimitives, 16);
	ParallelEvalOp          lOp;
	lOp.mNullAt = lBag[7].getPointer();
	std::string lMessage;
	try {
		runParallelRound(lOp, lBag, lContext);
	} catch(Beagle::RunTimeException& inException) {
		lMessage = inException.getMessage();
	}
	CHECK(lMessage.find("returned NULL for the 8th individual") != std::string::npos);
	CHECK(lBag[6]->getFitness().getPointer() != nullptr);
	CHECK(lBag[7]->getFitness().getPointer() == nullptr);
}

#if defined(BEAGLE_USE_OMP_R)
TEST_CASE("System::getRandomizer throws for an OpenMP thread beyond the System's randomizers")
{
	Beagle::GP::PrimitiveSet::Handle lPrimitives = new Beagle::GP::PrimitiveSet;
	lPrimitives->insert(new Beagle::GP::TokenT<Beagle::Double>("X", Beagle::Double(0.0)));
	Beagle::System::Handle lSystem = makeGPSystemX(lPrimitives->getPrimitiveByName("X"));
	const unsigned int     lCount = Beagle::castHandleT<Beagle::RandomizerMulti>(lSystem->getComponent("RandomizerMulti"))->size();
	REQUIRE(lCount >= 1);
	std::vector<int> lThrown(lCount + 1, 0);
#pragma omp parallel num_threads(lCount + 1)
	{
		const int lThread = omp_get_thread_num();
		try {
			lSystem->getRandomizer().rollUniform();
		} catch(Beagle::RunTimeException&) {
			lThrown[lThread] = 1;
		}
	}
	if(omp_get_max_active_levels() >= 1) {
		for(unsigned int t = 0; t < lCount; ++t) CHECK(lThrown[t] == 0);
		CHECK(lThrown[lCount] == 1);
	}
}
#endif
