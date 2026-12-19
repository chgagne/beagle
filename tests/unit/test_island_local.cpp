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

// In-process island model (Open BEAGLE 4.0, Phase 8): Island::LocalNetwork and
// Island::CommunicationsLocal, with the island operators driven on std::threads
// (one System, Context and deme per island, as in a program running one
// evolver per thread): synchronous migration in a ring, the order in which
// immigrants are processed, termination, and every way a wait can end
// (message, empty message, Terminate, detach, timeout, abort).
//
// Every wait on a worker thread is bounded: on a timeout the network is
// aborted, which releases the workers, and the test fails instead of hanging.
// If they are still not released, the program stops (CTest also has a timeout).

#include "doctest.h"

#include "Beagle/BitStr.hpp"
#include "Beagle/Island.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <future>
#include <map>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace
{

using Beagle::Island::Communications;
using Beagle::Island::CommunicationsLocal;
using Beagle::Island::LocalNetwork;

const std::chrono::seconds gTimeout(10);
const char* const          kTransportRecipient = "Island-TransportReceiveOp";

// Individual with a 4-bit genotype (its identity) and a fitness.
Beagle::Individual::Handle makeIndividual(const std::string& inBits, double inFitness)
{
	Beagle::BitStr::BitString::Handle lBits = new Beagle::BitStr::BitString((unsigned int)inBits.size());
	for(std::size_t i = 0; i < inBits.size(); ++i) (*lBits)[i] = (inBits[i] == '1');
	Beagle::Individual::Handle lIndividual = new Beagle::Individual;
	lIndividual->push_back(lBits);
	lIndividual->setFitness(new Beagle::EC::FitnessSimple(inFitness));
	return lIndividual;
}

std::string bitsOf(const Beagle::Individual& inIndividual)
{
	REQUIRE(inIndividual.size() == 1);
	const Beagle::BitStr::BitString* lBits =
		dynamic_cast<const Beagle::BitStr::BitString*>(inIndividual[0].getPointer());
	REQUIRE(lBits != nullptr);
	std::string lResult;
	for(bool lBit : *lBits) lResult += (lBit ? '1' : '0');
	return lResult;
}

std::vector<std::string> bitsOf(const Beagle::Individual::Bag& inBag)
{
	std::vector<std::string> lResult;
	for(unsigned int i = 0; i < inBag.size(); ++i) lResult.push_back(bitsOf(*inBag[i]));
	return lResult;
}

// Selection operator that selects the given indices of the deme, in order.
class SelectGivenOp : public Beagle::EC::SelectionOp
{
public:
	explicit SelectGivenOp(std::vector<unsigned int> inIndices) :
		Beagle::EC::SelectionOp("SelectGivenOp"),
		mIndices(inIndices)
	{ }
	unsigned int selectOneIndividual(Beagle::Individual::Bag&, Beagle::Context&) override { return mIndices[0]; }
	void         selectManyIndividuals(unsigned int inN, Beagle::Individual::Bag& ioPool, Beagle::Context&,
	                                   std::vector<unsigned int>& outSelections) override
	{
		outSelections.assign(ioPool.size(), 0);
		for(unsigned int i = 0; (i < inN) && (i < mIndices.size()); ++i) ++outSelections[mIndices[i]];
	}
private:
	std::vector<unsigned int> mIndices;
};

// One island: a System with the BitStr and Island packages and the in-process
// transport, a Context and a deme. Its operators are created by the test.
struct TestIsland
{
	Beagle::System::Handle                     mSystem;
	CommunicationsLocal::Handle                mComms;
	Beagle::Context::Handle                    mContext;
	Beagle::Deme::Handle                       mDeme;
	Beagle::Island::TransportSendOp::Handle    mSend;
	Beagle::Island::TransportReceiveOp::Handle mRecv;
	Beagle::Island::TermSendOp::Handle         mTermSend;
	Beagle::Island::TermReceiveOp::Handle      mTermRecv;

	template <class T>
	void set(const std::string& inKey, const T& inValue)
	{
		Beagle::Object::Handle lEntry = mSystem->getRegister().getEntry(inKey);
		Beagle::castHandleT<Beagle::WrapperT<T>>(lEntry)->setWrappedValue(inValue);
	}

	std::vector<Beagle::Operator::Handle> ops() const
	{
		std::vector<Beagle::Operator::Handle> lOps;
		if(mSend != NULL) lOps.push_back(mSend);
		if(mRecv != NULL) lOps.push_back(mRecv);
		if(mTermSend != NULL) lOps.push_back(mTermSend);
		if(mTermRecv != NULL) lOps.push_back(mTermRecv);
		return lOps;
	}

	// Register the operators' parameters (the caller then sets the register).
	void registerOps()
	{
		for(Beagle::Operator::Handle lOp : ops()) lOp->registerParams(*mSystem);
	}

	// Initialize the components (CommunicationsLocal checks the migration
	// mode) and the operators (they check their islands), as Evolver::initialize.
	void init()
	{
		mSystem->initComponents();
		for(Beagle::Operator::Handle lOp : ops()) lOp->init(*mSystem);
	}
};

// An island attached to inNetwork, whose deme holds inDemeSize individuals
// with genotype inBits and fitness 1. No operator yet.
TestIsland makeIsland(LocalNetwork::Handle inNetwork, const std::string& inName,
                      const std::string& inBits, unsigned int inDemeSize = 1)
{
	TestIsland lIsland;
	lIsland.mSystem = new Beagle::System;
	lIsland.mSystem->addPackage(new Beagle::BitStr::Package(4));
	lIsland.mSystem->addPackage(new Beagle::Island::Package);
	lIsland.mComms = new CommunicationsLocal(inNetwork, inName);
	lIsland.mSystem->addComponent(lIsland.mComms);
	lIsland.mSystem->registerComponentParams();
	lIsland.set<std::string>("lg.file.name", "");
	lIsland.set<unsigned int>("lg.console.level", 0);
	lIsland.mDeme = new Beagle::Deme;
	for(unsigned int i = 0; i < inDemeSize; ++i) lIsland.mDeme->push_back(makeIndividual(inBits, 1.0));
	lIsland.mContext = new Beagle::Context;
	lIsland.mContext->setSystemHandle(lIsland.mSystem);
	lIsland.mContext->setDemeHandle(lIsland.mDeme);
	lIsland.mContext->setDemeIndex(0);
	lIsland.mContext->setGeneration(1);
	return lIsland;
}

// Worker threads whose results (or exceptions) come back through futures.
class Workers
{
public:
	explicit Workers(LocalNetwork::Handle inNetwork) :
		mNetwork(inNetwork)
	{ }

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

	// Wait for every worker. On a timeout, abort the network (which releases
	// the workers) and return false; stop the program if that does not help.
	bool waitAll()
	{
		bool lInTime = true;
		for(std::future<void>& lFuture : mFutures) {
			if(lFuture.wait_for(gTimeout) != std::future_status::ready) {
				lInTime = false;
				break;
			}
		}
		if(!lInTime) release();
		for(std::thread& lThread : mThreads) lThread.join();
		return lInTime;
	}

	// Abort the network and wait for the workers, or stop the program.
	void release()
	{
		mNetwork->abort();
		for(std::future<void>& lFuture : mFutures) {
			if(lFuture.wait_for(gTimeout) != std::future_status::ready) {
				std::fprintf(stderr, "test_island_local: worker threads still blocked after abort\n");
				std::fflush(stderr);
				std::_Exit(EXIT_FAILURE);
			}
		}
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

private:
	LocalNetwork::Handle           mNetwork;
	std::vector<std::thread>       mThreads;
	std::vector<std::future<void>> mFutures;
};

// Wait on a future from a worker; throw (ending the worker) if it does not come.
void waitGate(std::shared_future<void> inGate)
{
	if(inGate.wait_for(gTimeout) != std::future_status::ready) {
		throw Beagle_RunTimeExceptionM("test gate not opened in time");
	}
}

bool contains(const std::string& inText, const std::string& inPart)
{
	return inText.find(inPart) != std::string::npos;
}

} // namespace


TEST_CASE("LocalNetwork gives the messages of a sender to a recipient oldest first and keeps the others")
{
	LocalNetwork::Handle lNet = new LocalNetwork;
	lNet->attach("a");
	lNet->attach("b");
	lNet->attach("x");
	lNet->post("a", "b", "R", "1");
	lNet->post("x", "b", "R", "x");
	lNet->post("a", "b", "Other", "o");
	lNet->post("a", "b", "R", "2");

	std::string lBody;
	CHECK(lNet->waitFor("b", "a", "R", std::chrono::milliseconds(0), lBody));
	CHECK(lBody == "1");
	CHECK(lNet->waitFor("b", "a", "R", std::chrono::milliseconds(0), lBody));
	CHECK(lBody == "2");

	Communications::MessageQueue lQueue;
	lQueue.push_back(Communications::Message{"z", "Kept", "k"});
	lNet->drain("b", lQueue);
	REQUIRE(lQueue.size() == 3);
	CHECK(lQueue[0].mBody == "k");
	CHECK(lQueue[1].mSender == "x");
	CHECK(lQueue[1].mRecipient == "R");
	CHECK(lQueue[1].mBody == "x");
	CHECK(lQueue[2].mSender == "a");
	CHECK(lQueue[2].mRecipient == "Other");
	CHECK(lQueue[2].mBody == "o");
	lNet->drain("b", lQueue);
	CHECK(lQueue.size() == 3);

	// Errors: unknown islands, a name attached twice.
	CHECK_THROWS_AS(lNet->post("a", "nowhere", "R", "1"), Beagle::RunTimeException);
	CHECK_THROWS_AS(lNet->waitFor("b", "nowhere", "R", std::chrono::milliseconds(0), lBody),
	                Beagle::RunTimeException);
	CHECK_THROWS_AS(lNet->drain("nowhere", lQueue), Beagle::RunTimeException);
	CHECK_THROWS_AS(lNet->attach("a"), Beagle::RunTimeException);
	CHECK_THROWS_AS(lNet->attach(""), Beagle::RunTimeException);
}

TEST_CASE("Three islands in a ring exchange one round in synchronous mode, each processing its immigrants in ReceiveFrom order")
{
	// Each island sends its individual to the two others and receives from
	// both. The islands send one after the other (c, then b, then a), so that
	// every island gets its two messages in the reverse of its ReceiveFrom
	// order; b even waits for a with c's message already in its mailbox. All
	// immigrants have the same fitness, so the processing order is kept in the
	// received bag (sorted best first with a stable sort).
	LocalNetwork::Handle                                  lNet = new LocalNetwork;
	const std::vector<std::string>                        lNames = {"a", "b", "c"};
	const std::map<std::string, std::string>              lBits = {{"a", "1000"}, {"b", "0100"}, {"c", "0010"}};
	const std::map<std::string, std::vector<std::string>> lReceiveFrom = {
		{"a", {"b", "c"}}, {"b", {"a", "c"}}, {"c", {"a", "b"}}};
	std::vector<TestIsland> lIslands;
	for(const std::string& lName : lNames) lIslands.push_back(makeIsland(lNet, lName, lBits.at(lName)));
	for(std::size_t i = 0; i < lIslands.size(); ++i) {
		TestIsland& lIsland = lIslands[i];
		lIsland.mSend = new Beagle::Island::TransportSendOp(new SelectGivenOp({0}));
		lIsland.mRecv = new Beagle::Island::TransportReceiveOp;
		for(const std::string& lOther : lNames) {
			if(lOther != lNames[i]) lIsland.mSend->addAddress(lOther);
		}
		for(const std::string& lFrom : lReceiveFrom.at(lNames[i])) lIsland.mRecv->addReceiveFrom(lFrom);
		lIsland.registerOps();
		lIsland.set<double>("ec.transport.timeout", 30.0);
	}
	for(TestIsland& lIsland : lIslands) lIsland.init();

	std::vector<std::promise<void>>       lGates(3), lSent(3);
	std::vector<std::shared_future<void>> lGateFutures;
	for(std::promise<void>& lGate : lGates) lGateFutures.push_back(lGate.get_future().share());
	std::vector<Beagle::Individual::Bag> lReceived(3);
	Workers                              lWorkers(lNet);
	for(std::size_t i = 0; i < 3; ++i) {
		lWorkers.start([&, i]() {
			TestIsland& lIsland = lIslands[i];
			waitGate(lGateFutures[i]);
			lIsland.mSend->operate(*lIsland.mDeme, *lIsland.mContext);
			lSent[i].set_value();
			lIsland.mRecv->receive(lReceived[i], *lIsland.mContext);
		});
	}
	bool lOrdered = true;
	for(std::size_t i : {2, 1, 0}) {
		lGates[i].set_value();
		if(lSent[i].get_future().wait_for(gTimeout) != std::future_status::ready) {
			lOrdered = false;
			break;
		}
	}
	if(!lOrdered) lWorkers.release();
	REQUIRE(lOrdered);
	REQUIRE(lWorkers.waitAll());
	for(std::size_t i = 0; i < 3; ++i) CHECK(lWorkers.error(i) == "");

	CHECK(bitsOf(lReceived[0]) == std::vector<std::string>({"0100", "0010"}));   // a: b, c
	CHECK(bitsOf(lReceived[1]) == std::vector<std::string>({"1000", "0010"}));   // b: a, c
	CHECK(bitsOf(lReceived[2]) == std::vector<std::string>({"1000", "0100"}));   // c: a, b
	for(const std::string& lName : lNames) {
		Communications::MessageQueue lLeft;
		lNet->drain(lName, lLeft);
		CHECK(lLeft.empty());
	}
}

TEST_CASE("A message with no individual releases a synchronous receiver")
{
	LocalNetwork::Handle lNet = new LocalNetwork;
	TestIsland           lA = makeIsland(lNet, "a", "1000");
	TestIsland           lB = makeIsland(lNet, "b", "0100");
	lA.mSend = new Beagle::Island::TransportSendOp;
	lA.mSend->addAddress("b");
	lA.registerOps();
	lA.set<float>("ec.transport.send", 0.0f);
	lB.mRecv = new Beagle::Island::TransportReceiveOp;
	lB.mRecv->addReceiveFrom("a");
	lB.registerOps();
	lB.set<double>("ec.transport.timeout", 30.0);
	lA.init();
	lB.init();

	Beagle::Individual::Bag lReceived;
	lReceived.push_back(makeIndividual("1111", 1.0));
	Workers lWorkers(lNet);
	lWorkers.start([&]() {
		lB.mRecv->receive(lReceived, *lB.mContext);
	});
	std::this_thread::sleep_for(std::chrono::milliseconds(50));   // b is waiting (most of the time)
	lA.mSend->operate(*lA.mDeme, *lA.mContext);
	REQUIRE(lWorkers.waitAll());
	CHECK(lWorkers.error(0) == "");
	CHECK(lReceived.empty());
	CHECK_FALSE(lB.mComms->isStopped("a"));
}

TEST_CASE("An island that stops sends Terminate, and its neighbour stops at that step without waiting for the timeout")
{
	// Ring a -> b -> c -> a; each generation an island sends, receives, then
	// checks termination (its own criterion, or TermReceiveOp) and, if it
	// stops, runs TermSendOp. a stops at generation 2 after its send. b gets
	// a's generation-2 message, then Terminate in place of the generation-3
	// one, and stops at 3; c, in turn, stops at 4. The timeout (30 s) is never
	// reached.
	LocalNetwork::Handle           lNet = new LocalNetwork;
	const std::vector<std::string> lNames = {"a", "b", "c"};
	std::vector<TestIsland>        lIslands;
	for(const std::string& lName : lNames) lIslands.push_back(makeIsland(lNet, lName, "1010", 5));
	for(std::size_t i = 0; i < 3; ++i) {
		TestIsland& lIsland = lIslands[i];
		lIsland.mSend = new Beagle::Island::TransportSendOp;
		lIsland.mSend->addAddress(lNames[(i + 1) % 3]);
		lIsland.mRecv = new Beagle::Island::TransportReceiveOp;
		lIsland.mRecv->addReceiveFrom(lNames[(i + 2) % 3]);
		lIsland.mTermSend = new Beagle::Island::TermSendOp;
		lIsland.mTermSend->addAddress(lNames[(i + 1) % 3]);
		lIsland.mTermRecv = new Beagle::Island::TermReceiveOp;
		lIsland.registerOps();
		lIsland.set<double>("ec.transport.timeout", 30.0);
		lIsland.set<float>("ec.transport.send", 0.4f);
	}
	for(TestIsland& lIsland : lIslands) lIsland.init();

	std::vector<unsigned int>                   lStopped(3, 0);
	const std::chrono::steady_clock::time_point lStart = std::chrono::steady_clock::now();
	Workers                                     lWorkers(lNet);
	for(std::size_t i = 0; i < 3; ++i) {
		lWorkers.start([&, i]() {
			TestIsland&      lIsland = lIslands[i];
			Beagle::Context& lContext = *lIsland.mContext;
			for(unsigned int lGen = 1; lGen <= 10; ++lGen) {
				lContext.setGeneration(lGen);
				lIsland.mSend->operate(*lIsland.mDeme, lContext);
				lIsland.mRecv->operate(*lIsland.mDeme, lContext);
				const bool lOwnCriterion = (i == 0) && (lGen == 2);
				if(lIsland.mTermRecv->terminate(*lIsland.mDeme, lContext) || lOwnCriterion) {
					lContext.setContinueFlag(false);
					lContext.setTerminationSuccessful(lOwnCriterion);
					lIsland.mTermSend->operate(*lIsland.mDeme, lContext);
					lStopped[i] = lGen;
					return;
				}
			}
		});
	}
	REQUIRE(lWorkers.waitAll());
	const double lElapsed =
		std::chrono::duration<double>(std::chrono::steady_clock::now() - lStart).count();
	for(std::size_t i = 0; i < 3; ++i) CHECK(lWorkers.error(i) == "");
	CHECK(lStopped == std::vector<unsigned int>({2, 3, 4}));
	CHECK(lIslands[1].mComms->isStopped("a"));
	CHECK(lIslands[2].mComms->isStopped("b"));
	CHECK(lElapsed < 10.0);
}

TEST_CASE("An island that leaves the network is no longer waited for, once its last messages are taken")
{
	LocalNetwork::Handle lNet = new LocalNetwork;
	TestIsland           lA = makeIsland(lNet, "a", "1000");
	TestIsland           lB = makeIsland(lNet, "b", "0100");
	lA.mSend = new Beagle::Island::TransportSendOp(new SelectGivenOp({0}));
	lA.mSend->addAddress("b");
	lA.registerOps();
	lB.mRecv = new Beagle::Island::TransportReceiveOp;
	lB.mRecv->addReceiveFrom("a");
	lB.mTermRecv = new Beagle::Island::TermReceiveOp;
	lB.registerOps();
	lB.set<double>("ec.transport.timeout", 30.0);
	lA.init();
	lB.init();

	lA.mSend->operate(*lA.mDeme, *lA.mContext);   // a's generation-1 message
	std::vector<Beagle::Individual::Bag> lReceived(2);
	bool                                 lTerminate = false;
	Workers                              lWorkers(lNet);
	lWorkers.start([&]() {
		lB.mRecv->receive(lReceived[0], *lB.mContext);   // takes a's message
		lB.mContext->setGeneration(2);
		lB.mRecv->receive(lReceived[1], *lB.mContext);   // waits until a leaves
		lTerminate = lB.mTermRecv->terminate(*lB.mDeme, *lB.mContext);
	});
	std::this_thread::sleep_for(std::chrono::milliseconds(50));
	lNet->detach("a");
	REQUIRE(lWorkers.waitAll());
	CHECK(lWorkers.error(0) == "");
	CHECK(bitsOf(lReceived[0]) == std::vector<std::string>({"1000"}));
	CHECK(lReceived[1].empty());
	CHECK(lB.mComms->isStopped("a"));
	CHECK(lTerminate);

	// Messages to an island that left are dropped; it can attach again.
	CHECK_NOTHROW(lNet->post("b", "a", kTransportRecipient, "dropped"));
	CHECK_FALSE(lNet->isAttached("a"));
	CHECK(lNet->isKnown("a"));

	// The CommunicationsLocal destructor detaches its island.
	{
		CommunicationsLocal::Handle lComms = new CommunicationsLocal(lNet, "d");
		CHECK(lNet->isAttached("d"));
		CHECK(lComms->getAddress() == "d");
		CHECK(lComms->getName() == "Island-Communications");
	}
	CHECK_FALSE(lNet->isAttached("d"));
	CommunicationsLocal::Handle lAgain = new CommunicationsLocal(lNet, "d");
	CHECK(lNet->isAttached("d"));
}

TEST_CASE("A send to or a receive from an island that does not exist fails at init")
{
	LocalNetwork::Handle lNet = new LocalNetwork;
	TestIsland           lA = makeIsland(lNet, "a", "1000");   // kept alive: its destructor detaches it
	SUBCASE("ReceiveFrom")
	{
		TestIsland lB = makeIsland(lNet, "b", "0100");
		lB.mRecv = new Beagle::Island::TransportReceiveOp;
		lB.mRecv->addReceiveFrom("a");
		lB.mRecv->addReceiveFrom("nowhere");
		lB.registerOps();
		try {
			lB.init();
			FAIL("init did not throw");
		} catch(Beagle::RunTimeException& inException) {
			CHECK(contains(inException.getMessage(), "of island 'b' receives from island 'nowhere'"));
		}
	}
	SUBCASE("SendTo")
	{
		TestIsland lB = makeIsland(lNet, "b", "0100");
		lB.mSend = new Beagle::Island::TransportSendOp;
		lB.mSend->addAddress("a");
		lB.mSend->addAddress("nowhere");
		lB.registerOps();
		try {
			lB.init();
			FAIL("init did not throw");
		} catch(Beagle::RunTimeException& inException) {
			CHECK(contains(inException.getMessage(), "of island 'b' sends to island 'nowhere'"));
		}
	}
}

TEST_CASE("Synchronous migration with unequal intervals fails at init")
{
	LocalNetwork::Handle lNet = new LocalNetwork;
	// An island whose own intervals differ.
	SUBCASE("send and receive intervals of one island")
	{
		TestIsland lA = makeIsland(lNet, "a", "1000");
		lA.mSend = new Beagle::Island::TransportSendOp;
		lA.mRecv = new Beagle::Island::TransportReceiveOp;
		lA.registerOps();
		lA.set<unsigned int>("ec.transport.sendinterval", 2);
		CHECK_THROWS_AS(lA.init(), Beagle::RunTimeException);
	}
	// Two islands with different intervals, or modes: the island initialized second fails.
	struct Case
	{
		bool         mSyncA;
		unsigned int mIntervalA;
		bool         mSyncB;
		unsigned int mIntervalB;
		const char*  mError;
	};
	const Case lCases[] = {
		{true, 1, true, 2, "island 'b' migrates every 2 generations and island 'a' every 1"},
		{true, 1, false, 1, "island 'b' uses asynchronous migration but island 'a' uses synchronous"},
		{false, 1, true, 1, "island 'b' uses synchronous migration but island 'a' uses asynchronous"},
		{false, 1, false, 2, ""},
		{true, 3, true, 3, ""},
	};
	for(const Case& lCase : lCases) {
		CAPTURE(lCase.mError);
		LocalNetwork::Handle lNet2 = new LocalNetwork;
		TestIsland           lA = makeIsland(lNet2, "a", "1000");
		TestIsland           lB = makeIsland(lNet2, "b", "0100");
		lA.mSend = new Beagle::Island::TransportSendOp;
		lA.mSend->addAddress("b");
		lA.mRecv = new Beagle::Island::TransportReceiveOp;
		lA.mRecv->addReceiveFrom("b");
		lB.mSend = new Beagle::Island::TransportSendOp;
		lB.mSend->addAddress("a");
		lB.mRecv = new Beagle::Island::TransportReceiveOp;
		lB.mRecv->addReceiveFrom("a");
		lA.registerOps();
		lB.registerOps();
		lA.set<bool>("ec.transport.sync", lCase.mSyncA);
		lA.set<unsigned int>("ec.transport.sendinterval", lCase.mIntervalA);
		lA.set<unsigned int>("ec.transport.recvinterval", lCase.mIntervalA);
		lB.set<bool>("ec.transport.sync", lCase.mSyncB);
		lB.set<unsigned int>("ec.transport.sendinterval", lCase.mIntervalB);
		lB.set<unsigned int>("ec.transport.recvinterval", lCase.mIntervalB);
		CHECK_NOTHROW(lA.init());
		if(std::string(lCase.mError).empty()) {
			CHECK_NOTHROW(lB.init());
		} else {
			try {
				lB.init();
				FAIL("init did not throw");
			} catch(Beagle::RunTimeException& inException) {
				CHECK(contains(inException.getMessage(), lCase.mError));
			}
		}
	}
}

TEST_CASE("Synchronous migration with different numbers of demes fails at init")
{
	// Deme i of an island migrates to deme i of the next, so a synchronous
	// island with two demes and one with one deme would pair the wrong
	// messages. The number of demes is the size of ec.pop.size.
	struct Case
	{
		bool         mSync;
		unsigned int mDemesA;
		unsigned int mDemesB;
		const char*  mError;
	};
	const Case lCases[] = {
		{true, 2, 1, "island 'b' has 1 deme(s) and island 'a' has 2 (ec.pop.size)"},
		{true, 2, 2, ""},
		{false, 2, 1, ""},
	};
	for(const Case& lCase : lCases) {
		CAPTURE(lCase.mError);
		LocalNetwork::Handle lNet = new LocalNetwork;
		TestIsland           lA = makeIsland(lNet, "a", "1000");
		TestIsland           lB = makeIsland(lNet, "b", "0100");
		lA.mSend = new Beagle::Island::TransportSendOp;
		lA.mSend->addAddress("b");
		lA.mRecv = new Beagle::Island::TransportReceiveOp;
		lA.mRecv->addReceiveFrom("b");
		lB.mSend = new Beagle::Island::TransportSendOp;
		lB.mSend->addAddress("a");
		lB.mRecv = new Beagle::Island::TransportReceiveOp;
		lB.mRecv->addReceiveFrom("a");
		lA.registerOps();
		lB.registerOps();
		// ec.pop.size is registered by the Evolver; here by the test.
		lA.mSystem->getRegister().insertEntry("ec.pop.size", new Beagle::UIntArray(lCase.mDemesA, 10),
		                                      Beagle::Register::Description());
		lB.mSystem->getRegister().insertEntry("ec.pop.size", new Beagle::UIntArray(lCase.mDemesB, 10),
		                                      Beagle::Register::Description());
		lA.set<bool>("ec.transport.sync", lCase.mSync);
		lB.set<bool>("ec.transport.sync", lCase.mSync);
		CHECK_NOTHROW(lA.init());
		if(std::string(lCase.mError).empty()) {
			CHECK_NOTHROW(lB.init());
		} else {
			try {
				lB.init();
				FAIL("init did not throw");
			} catch(Beagle::RunTimeException& inException) {
				CHECK(contains(inException.getMessage(), lCase.mError));
				CHECK(contains(inException.getMessage(), "same number of demes"));
			}
		}
	}
}

TEST_CASE("A synchronous receive that times out throws an exception naming the islands")
{
	LocalNetwork::Handle lNet = new LocalNetwork;
	TestIsland           lA = makeIsland(lNet, "a", "1000");   // kept alive: its destructor detaches it
	TestIsland           lB = makeIsland(lNet, "b", "0100");
	lB.mRecv = new Beagle::Island::TransportReceiveOp;
	lB.mRecv->addReceiveFrom("a");
	lB.registerOps();
	lB.set<double>("ec.transport.timeout", 0.2);
	lB.init();
	Beagle::Individual::Bag                     lReceived;
	const std::chrono::steady_clock::time_point lStart = std::chrono::steady_clock::now();
	try {
		lB.mRecv->receive(lReceived, *lB.mContext);
		FAIL("receive did not throw");
	} catch(Beagle::RunTimeException& inException) {
		CHECK(contains(inException.getMessage(),
		               "island 'b' waited 0.2 s for a message from island 'a' to 'Island-TransportReceiveOp'"));
	}
	const double lElapsed =
		std::chrono::duration<double>(std::chrono::steady_clock::now() - lStart).count();
	CHECK(lElapsed >= 0.2);
	CHECK(lElapsed < 5.0);
}

TEST_CASE("LocalNetwork::abort releases the waiting islands, and later calls throw")
{
	LocalNetwork::Handle    lNet = new LocalNetwork;
	TestIsland              lA = makeIsland(lNet, "a", "1000");
	std::vector<TestIsland> lWaiting;
	for(const char* lName : {"b", "c"}) {
		lWaiting.push_back(makeIsland(lNet, lName, "0100"));
		lWaiting.back().mRecv = new Beagle::Island::TransportReceiveOp;
		lWaiting.back().mRecv->addReceiveFrom("a");
		lWaiting.back().registerOps();
		lWaiting.back().set<double>("ec.transport.timeout", 60.0);
		lWaiting.back().init();
	}
	const std::chrono::steady_clock::time_point lStart = std::chrono::steady_clock::now();
	Workers                                     lWorkers(lNet);
	for(std::size_t i = 0; i < lWaiting.size(); ++i) {
		lWorkers.start([&, i]() {
			Beagle::Individual::Bag lBag;
			lWaiting[i].mRecv->receive(lBag, *lWaiting[i].mContext);
		});
	}
	std::this_thread::sleep_for(std::chrono::milliseconds(50));
	CHECK_FALSE(lNet->isAborted());
	lNet->abort();
	REQUIRE(lWorkers.waitAll());
	const double lElapsed =
		std::chrono::duration<double>(std::chrono::steady_clock::now() - lStart).count();
	CHECK(contains(lWorkers.error(0), "network was aborted while island 'b' was waiting for a message from island 'a'"));
	CHECK(contains(lWorkers.error(1), "network was aborted while island 'c' was waiting for a message from island 'a'"));
	CHECK(lElapsed < 10.0);
	CHECK(lNet->isAborted());

	Communications::MessageQueue lQueue;
	std::string                  lBody;
	CHECK_THROWS_AS(lNet->post("a", "b", kTransportRecipient, "late"), Beagle::RunTimeException);
	CHECK_THROWS_AS(lNet->drain("b", lQueue), Beagle::RunTimeException);
	CHECK_THROWS_AS(lNet->waitFor("b", "a", kTransportRecipient, std::chrono::milliseconds(0), lBody),
	                Beagle::RunTimeException);
}

TEST_CASE("CommunicationsLocal reads, writes and checks its addresses")
{
	LocalNetwork::Handle lNet = new LocalNetwork;
	TestIsland           lA = makeIsland(lNet, "a", "1000");
	TestIsland           lB = makeIsland(lNet, "b", "0100");
	CHECK(lA.mComms->haveAddress("b"));
	CHECK_FALSE(lA.mComms->haveAddress("nowhere"));
	CHECK(lA.mComms->getNetwork() == lNet);

	const std::string lXML =
		"<Island-Communications><Address name=\"b\"/><Address name=\"c\"/></Island-Communications>";
	std::istringstream    lStream(lXML);
	Beagle::XML::Document lDocument(lStream);
	lA.mComms->readWithSystem(lDocument.getFirstDataTag(), *lA.mSystem);
	CHECK(lA.mComms->getAddresses() == std::vector<std::string>({"b", "c"}));
	CHECK(lA.mComms->serialize() == lXML);
	// Read again (as from a milestone): the addresses are replaced, not appended.
	lA.mComms->readWithSystem(lDocument.getFirstDataTag(), *lA.mSystem);
	CHECK(lA.mComms->serialize() == lXML);

	std::istringstream    lBad("<Island-Communications><Address/></Island-Communications>");
	Beagle::XML::Document lBadDocument(lBad);
	CHECK_THROWS_AS(lA.mComms->readWithSystem(lBadDocument.getFirstDataTag(), *lA.mSystem),
	                Beagle::IOException);

	// Messages through the component: sender stamped, recipient kept.
	lA.mComms->sendMessage("b", "R", "hello", *lA.mContext);
	Communications::MessageQueue lQueue;
	lNet->drain("b", lQueue);
	REQUIRE(lQueue.size() == 1);
	CHECK(lQueue[0].mSender == "a");
	CHECK(lQueue[0].mRecipient == "R");
	CHECK(lQueue[0].mBody == "hello");
}

TEST_CASE("CommunicationsLocal gives the number of attached islands as its hint of concurrent Systems (V6)")
{
	LocalNetwork::Handle lNet = new LocalNetwork;
	CHECK(lNet->getNumberAttached() == 0);
	TestIsland lA = makeIsland(lNet, "a", "1000");
	CHECK(lNet->getNumberAttached() == 1);
	TestIsland lB = makeIsland(lNet, "b", "0100");
	TestIsland lC = makeIsland(lNet, "c", "0010");
	CHECK(lNet->getNumberAttached() == 3);
	CHECK(lA.mComms->getConcurrentSystems() == 3);
	CHECK(Beagle::ConcurrentSystemsHint::findConcurrentSystems(*lB.mSystem) == 3);
	lNet->detach("c");
	CHECK(lNet->getNumberAttached() == 2);
	CHECK(lB.mComms->getConcurrentSystems() == 2);
	lNet->attach("c");
	CHECK(lNet->getNumberAttached() == 3);
}
