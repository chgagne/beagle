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

// Island model core (Open BEAGLE 4.0, Phase 8): migration semantics of
// TransportSendOp, TransportReceiveOp, TermSendOp and TermReceiveOp, the
// message queue of Island::Communications, and the XML round trip of the
// operators and of TransportComponent.
//
// The transport is a test-only Communications subclass that delivers between
// in-memory islands at once (no threads): waitForMessage returns a message
// that is already there, returns false for an island marked as gone, and
// otherwise throws as a timeout would.

#include "doctest.h"

#include "Beagle/Island.hpp"

#include <algorithm>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace
{

using Beagle::Island::Communications;

// Mailboxes of the test islands.
struct TestNetwork
{
	std::map<std::string, Communications::MessageQueue> mInbox;
	std::set<std::string>                               mGone;   // waitForMessage returns false
};

class TestComms : public Communications
{
public:
	typedef Beagle::PointerT<TestComms, Communications::Handle> Handle;

	TestComms(TestNetwork& ioNetwork, const std::string& inAddress) :
		mNetwork(ioNetwork)
	{
		setAddress(inAddress);
		mNetwork.mInbox[inAddress];
	}

	void readAddress(Beagle::XML::ConstIterator inIter, Beagle::System&) override
	{
		mRead.push_back(inIter->getAttribute("name"));
	}

	bool haveAddress(const std::string& inAddress) override
	{
		return mNetwork.mInbox.count(inAddress) != 0;
	}

	void sendMessage(const std::string& inAddress, const std::string& inRecipient,
	                 const std::string& inMessage, Beagle::Context&) override
	{
		if(!haveAddress(inAddress)) throw Beagle_RunTimeExceptionM("unknown island '" + inAddress + "'");
		Message lMessage;
		lMessage.mSender = getAddress();
		lMessage.mRecipient = inRecipient;
		lMessage.mBody = inMessage;
		mNetwork.mInbox[inAddress].push_back(lMessage);
	}

	void getMessageQueue(MessageQueue& ioQueue) override
	{
		MessageQueue& lInbox = mNetwork.mInbox[getAddress()];
		ioQueue.insert(ioQueue.end(), lInbox.begin(), lInbox.end());
		lInbox.clear();
	}

	bool waitForMessage(const std::string& inFrom, const std::string& inRecipient,
	                    std::string& outBody, Beagle::Context&) override
	{
		mWaits.push_back(inFrom);
		MessageQueue& lInbox = mNetwork.mInbox[getAddress()];
		for(MessageQueue::iterator lItr = lInbox.begin(); lItr != lInbox.end(); ++lItr) {
			if((lItr->mSender == inFrom) && (lItr->mRecipient == inRecipient)) {
				outBody = lItr->mBody;
				lInbox.erase(lItr);
				return true;
			}
		}
		if(mNetwork.mGone.count(inFrom) != 0) return false;
		throw Beagle_RunTimeExceptionM("timeout waiting for island '" + inFrom + "'");
	}

	const MessageQueue& getLocalQueue() const { return mMessageQueue; }

	std::vector<std::string> mRead;   // addresses given to readAddress
	std::vector<std::string> mWaits;  // islands given to waitForMessage, in order

private:
	TestNetwork& mNetwork;
};

// One island: a System with the Island package and a TestComms, one deme.
struct TestIsland
{
	Beagle::System::Handle  mSystem;
	TestComms::Handle       mComms;
	Beagle::Context::Handle mContext;
	Beagle::Deme::Handle    mDeme;

	Beagle::Island::TransportComponent& transport()
	{
		Beagle::Component::Handle lComponent = mSystem->getComponent("Island-TransportComponent");
		return *Beagle::castHandleT<Beagle::Island::TransportComponent>(lComponent);
	}

	template <class T>
	void set(const std::string& inKey, const T& inValue)
	{
		Beagle::Object::Handle lEntry = mSystem->getRegister().getEntry(inKey);
		Beagle::castHandleT<Beagle::WrapperT<T>>(lEntry)->setWrappedValue(inValue);
	}

	// Register the operators' parameters, then (after the caller set the
	// register) initialize the components and the operators.
	void registerOps(const std::vector<Beagle::Operator::Handle>& inOps)
	{
		for(Beagle::Operator::Handle lOp : inOps) lOp->registerParams(*mSystem);
	}
	void initOps(const std::vector<Beagle::Operator::Handle>& inOps)
	{
		mSystem->initComponents();
		for(Beagle::Operator::Handle lOp : inOps) lOp->init(*mSystem);
	}
};

Beagle::Individual::Handle makeIndividual(double inFitness)
{
	Beagle::Individual::Handle lIndividual = new Beagle::Individual;
	lIndividual->setFitness(new Beagle::EC::FitnessSimple(inFitness));
	return lIndividual;
}

// Deme of fitnesses inFirst, inFirst+1, ..., in this order.
TestIsland makeIsland(TestNetwork& ioNetwork, const std::string& inName,
                      unsigned int inDemeSize = 10, double inFirst = 0.0)
{
	TestIsland lIsland;
	lIsland.mSystem = new Beagle::System;
	lIsland.mSystem->addPackage(new Beagle::Island::Package);
	lIsland.mComms = new TestComms(ioNetwork, inName);
	lIsland.mSystem->addComponent(lIsland.mComms);
	lIsland.mSystem->registerComponentParams();
	lIsland.set<std::string>("lg.file.name", "");
	lIsland.set<unsigned int>("lg.console.level", 0);
	lIsland.mDeme = new Beagle::Deme;
	for(unsigned int i = 0; i < inDemeSize; ++i) lIsland.mDeme->push_back(makeIndividual(inFirst + i));
	lIsland.mContext = new Beagle::Context;
	lIsland.mContext->setSystemHandle(lIsland.mSystem);
	lIsland.mContext->setDemeHandle(lIsland.mDeme);
	lIsland.mContext->setDemeIndex(0);
	lIsland.mContext->setGeneration(1);
	return lIsland;
}

double fitnessOf(const Beagle::Individual& inIndividual)
{
	const Beagle::EC::FitnessSimple* lFitness =
		dynamic_cast<const Beagle::EC::FitnessSimple*>(inIndividual.getFitness().getPointer());
	REQUIRE(lFitness != nullptr);
	return lFitness->getValue();
}

// Fitness values of a serialized Individual::Bag (as sent by TransportSendOp).
// A synchronous message (the default mode) starts with its generation/deme stamp.
std::vector<double> bagFitnesses(TestIsland& ioIsland, const std::string& inMessage)
{
	unsigned int lGeneration = 0, lDeme = 0;
	std::string  lBody = inMessage;
	Communications::unstampMessage(inMessage, lGeneration, lDeme, lBody);
	std::istringstream      lStream(lBody);
	Beagle::XML::Document   lDocument(lStream);
	Beagle::Individual::Bag lBag;
	lBag.readWithContext(lDocument.getFirstDataTag(), *ioIsland.mContext);
	std::vector<double> lValues;
	for(unsigned int i = 0; i < lBag.size(); ++i) {
		REQUIRE(lBag[i].getPointer() != nullptr);
		lValues.push_back(fitnessOf(*lBag[i]));
	}
	return lValues;
}

// Serialized bag of individuals of the given fitnesses (a message body).
std::string makeBag(const std::vector<double>& inFitnesses)
{
	Beagle::Individual::Bag lBag;
	for(double lValue : inFitnesses) lBag.push_back(makeIndividual(lValue));
	return lBag.serialize();
}

// The same, stamped as in synchronous migration (generation, deme 0).
std::string syncBag(const std::vector<double>& inFitnesses, unsigned int inGeneration = 1)
{
	return Communications::stampMessage(inGeneration, 0, makeBag(inFitnesses));
}

bool contains(const std::string& inText, const std::string& inPart)
{
	return inText.find(inPart) != std::string::npos;
}

void post(TestNetwork& ioNetwork, const std::string& inFrom, const std::string& inTo,
          const std::string& inRecipient, const std::string& inBody)
{
	Communications::Message lMessage;
	lMessage.mSender = inFrom;
	lMessage.mRecipient = inRecipient;
	lMessage.mBody = inBody;
	ioNetwork.mInbox[inTo].push_back(lMessage);
}

std::vector<double> demeFitnesses(const Beagle::Deme& inDeme)
{
	std::vector<double> lValues;
	for(unsigned int i = 0; i < inDeme.size(); ++i) lValues.push_back(fitnessOf(*inDeme[i]));
	return lValues;
}

std::vector<unsigned int> takeIndices(TestIsland& ioIsland, unsigned int inN, unsigned int inDeme = 0)
{
	std::vector<unsigned int> lIndices;
	ioIsland.transport().getIndices(inN, lIndices, inDeme);
	return lIndices;
}

// Selection operator that selects the given indices of the deme, in order, at
// most as many as requested (fewer if the list is shorter).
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

// Read inXML into inOp (whose name must be the tag) and return its XML.
std::string readAndWrite(Beagle::Operator& ioOp, Beagle::System& ioSystem, const std::string& inXML)
{
	std::istringstream    lStream(inXML);
	Beagle::XML::Document lDocument(lStream);
	ioOp.readWithSystem(lDocument.getFirstDataTag(), ioSystem);
	return ioOp.serialize();
}

const char* const kTransportRecipient = "Island-TransportReceiveOp";

} // namespace


TEST_CASE("TransportSendOp sends ceil(send * deme size) emigrants to every SendTo island and records their slots")
{
	TestNetwork lNet;
	TestIsland  lA = makeIsland(lNet, "a");
	makeIsland(lNet, "b");
	makeIsland(lNet, "c");
	Beagle::Island::TransportSendOp::Handle lSend = new Beagle::Island::TransportSendOp(new SelectGivenOp({9, 7, 8, 0}));
	lSend->addAddress("b");
	lSend->addAddress("c", "Other");
	lA.registerOps({lSend});
	lA.set<float>("ec.transport.send", 0.25f);
	lA.set<unsigned int>("ec.transport.sendinterval", 2);
	lA.initOps({lSend});

	// Not at generation 0, and only every sendinterval generations.
	lA.mContext->setGeneration(0);
	lSend->operate(*lA.mDeme, *lA.mContext);
	lA.mContext->setGeneration(1);
	lSend->operate(*lA.mDeme, *lA.mContext);
	CHECK(lNet.mInbox["b"].empty());

	lA.mContext->setGeneration(2);
	lSend->operate(*lA.mDeme, *lA.mContext);
	REQUIRE(lNet.mInbox["b"].size() == 1);
	REQUIRE(lNet.mInbox["c"].size() == 1);
	CHECK(lNet.mInbox["b"][0].mSender == "a");
	CHECK(lNet.mInbox["b"][0].mRecipient == kTransportRecipient);
	CHECK(lNet.mInbox["c"][0].mRecipient == "Other");
	CHECK(lNet.mInbox["b"][0].mBody == lNet.mInbox["c"][0].mBody);
	// Synchronous mode: stamped with the generation (2) and deme (0) of a.
	CHECK(lNet.mInbox["b"][0].mBody.compare(0, 4, "2/0\n") == 0);

	// ceil(0.25 * 10) = 3 selected; the emigrants stay in the deme.
	std::vector<double> lSent = bagFitnesses(lA, lNet.mInbox["b"][0].mBody);
	std::sort(lSent.begin(), lSent.end());
	CHECK(lSent == std::vector<double>({7.0, 8.0, 9.0}));
	CHECK(lA.mDeme->size() == 10);
	std::vector<unsigned int> lSlots = takeIndices(lA, 10);
	std::sort(lSlots.begin(), lSlots.end());
	CHECK(lSlots == std::vector<unsigned int>({7, 8, 9}));
}

TEST_CASE("TransportSendOp sends only the individuals selected when the selection returns fewer than requested")
{
	TestNetwork lNet;
	TestIsland  lA = makeIsland(lNet, "a");
	makeIsland(lNet, "b");
	Beagle::Island::TransportSendOp::Handle lSend = new Beagle::Island::TransportSendOp(new SelectGivenOp({0}));
	lSend->addAddress("b");
	lA.registerOps({lSend});
	lA.set<float>("ec.transport.send", 0.3f);
	lA.initOps({lSend});
	lSend->operate(*lA.mDeme, *lA.mContext);
	REQUIRE(lNet.mInbox["b"].size() == 1);
	// No NullHandle entry for the two missing individuals.
	CHECK(lNet.mInbox["b"][0].mBody.find("NullHandle") == std::string::npos);
	CHECK(bagFitnesses(lA, lNet.mInbox["b"][0].mBody) == std::vector<double>({0.0}));
	CHECK(takeIndices(lA, 10) == std::vector<unsigned int>({0}));
}

TEST_CASE("TransportSendOp sends one message per SendTo island even with no individual in synchronous mode, and stamps only synchronous messages")
{
	TestNetwork lNet;
	makeIsland(lNet, "b");
	SUBCASE("proportion that rounds to 0")
	{
		TestIsland                              lA = makeIsland(lNet, "a");
		Beagle::Island::TransportSendOp::Handle lSend = new Beagle::Island::TransportSendOp;
		lSend->addAddress("b");
		lA.registerOps({lSend});
		lA.set<float>("ec.transport.send", 0.0f);
		lA.initOps({lSend});
		lSend->operate(*lA.mDeme, *lA.mContext);
		REQUIRE(lNet.mInbox["b"].size() == 1);
		CHECK(bagFitnesses(lA, lNet.mInbox["b"][0].mBody).empty());
	}
	SUBCASE("empty deme, synchronous")
	{
		TestIsland                              lA = makeIsland(lNet, "a", 0);
		Beagle::Island::TransportSendOp::Handle lSend = new Beagle::Island::TransportSendOp;
		lSend->addAddress("b");
		lA.registerOps({lSend});
		lA.initOps({lSend});
		lSend->operate(*lA.mDeme, *lA.mContext);
		REQUIRE(lNet.mInbox["b"].size() == 1);
		CHECK(bagFitnesses(lA, lNet.mInbox["b"][0].mBody).empty());
	}
	SUBCASE("empty deme, asynchronous: nothing sent")
	{
		TestIsland                              lA = makeIsland(lNet, "a", 0);
		Beagle::Island::TransportSendOp::Handle lSend = new Beagle::Island::TransportSendOp;
		lSend->addAddress("b");
		lA.registerOps({lSend});
		lA.set<bool>("ec.transport.sync", false);
		lA.initOps({lSend});
		lSend->operate(*lA.mDeme, *lA.mContext);
		CHECK(lNet.mInbox["b"].empty());
	}
	SUBCASE("asynchronous: no stamp")
	{
		TestIsland                              lA = makeIsland(lNet, "a");
		Beagle::Island::TransportSendOp::Handle lSend = new Beagle::Island::TransportSendOp;
		lSend->addAddress("b");
		lA.registerOps({lSend});
		lA.set<bool>("ec.transport.sync", false);
		lA.initOps({lSend});
		lSend->operate(*lA.mDeme, *lA.mContext);
		REQUIRE(lNet.mInbox["b"].size() == 1);
		CHECK(lNet.mInbox["b"][0].mBody.compare(0, 1, "<") == 0);
	}
}

TEST_CASE("TransportReceiveOp puts the best immigrants into the emigrants' slots, up to maxreplace, with invalid fitness")
{
	TestNetwork lNet;
	TestIsland  lB = makeIsland(lNet, "b");
	makeIsland(lNet, "a");
	Beagle::Island::TransportReceiveOp::Handle lRecv = new Beagle::Island::TransportReceiveOp;
	lRecv->addReceiveFrom("a");
	lB.registerOps({lRecv});
	lB.set<double>("ec.transport.maxreplace", 0.2);
	lB.initOps({lRecv});
	lB.transport().insertIndices({5, 6, 7}, 0);
	post(lNet, "a", "b", kTransportRecipient, syncBag({100.0, 103.0, 101.0, 102.0}));

	lRecv->operate(*lB.mDeme, *lB.mContext);

	// round(0.2 * 10) = 2 replaced: slots 5 and 6 (oldest first) get the two best.
	CHECK(demeFitnesses(*lB.mDeme) ==
	      std::vector<double>({0.0, 1.0, 2.0, 3.0, 4.0, 103.0, 102.0, 7.0, 8.0, 9.0}));
	for(unsigned int i = 0; i < lB.mDeme->size(); ++i) {
		CHECK((*lB.mDeme)[i]->getFitness()->isValid() == ((i != 5) && (i != 6)));
	}
	CHECK(lB.transport().getNumberIndices(0) == 1);
	CHECK(lNet.mInbox["b"].empty());
}

TEST_CASE("TransportReceiveOp fills the slots missing from the TransportComponent with the replacement operator")
{
	// The 2007 code subtracted the slots already found twice, and so replaced
	// fewer individuals than ec.transport.maxreplace allowed.
	TestNetwork lNet;
	TestIsland  lB = makeIsland(lNet, "b");
	makeIsland(lNet, "a");
	Beagle::Island::TransportReceiveOp::Handle lRecv =
		new Beagle::Island::TransportReceiveOp(new SelectGivenOp({0, 1, 2}));
	lRecv->addReceiveFrom("a");
	lB.registerOps({lRecv});
	lB.set<double>("ec.transport.maxreplace", 0.3);
	lB.set<bool>("ec.transport.replaceop", true);
	lB.initOps({lRecv});
	lB.transport().insertIndices({4}, 0);
	post(lNet, "a", "b", kTransportRecipient, syncBag({100.0, 101.0, 102.0, 103.0, 104.0}));

	lRecv->operate(*lB.mDeme, *lB.mContext);

	// 3 replaced: slot 4 gets the best, two slots chosen by the replacement
	// operator (0 and 1, in a shuffled order) the next two.
	const std::vector<double> lFitness = demeFitnesses(*lB.mDeme);
	CHECK(lFitness[4] == 104.0);
	CHECK(std::set<double>({lFitness[0], lFitness[1]}) == std::set<double>({102.0, 103.0}));
	CHECK(std::vector<double>(lFitness.begin() + 2, lFitness.begin() + 4) == std::vector<double>({2.0, 3.0}));
	CHECK(std::vector<double>(lFitness.begin() + 5, lFitness.end()) ==
	      std::vector<double>({5.0, 6.0, 7.0, 8.0, 9.0}));
}

TEST_CASE("TransportReceiveOp replaces only as many individuals as it received")
{
	TestNetwork lNet;
	TestIsland  lB = makeIsland(lNet, "b");
	makeIsland(lNet, "a");
	Beagle::Island::TransportReceiveOp::Handle lRecv =
		new Beagle::Island::TransportReceiveOp(new SelectGivenOp({0, 1, 2}));
	lRecv->addReceiveFrom("a");
	lB.registerOps({lRecv});
	lB.set<double>("ec.transport.maxreplace", 0.5);
	lB.set<bool>("ec.transport.replaceop", true);
	lB.initOps({lRecv});
	lB.transport().insertIndices({9, 8, 7, 6, 5}, 0);
	post(lNet, "a", "b", kTransportRecipient, syncBag({100.0, 101.0}));

	lRecv->operate(*lB.mDeme, *lB.mContext);

	CHECK(demeFitnesses(*lB.mDeme) ==
	      std::vector<double>({0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 100.0, 101.0}));
	CHECK(takeIndices(lB, 10) == std::vector<unsigned int>({7, 6, 5}));
}

TEST_CASE("TransportReceiveOp uses each slot once: repeated emigrant slots and taken replaceop picks are skipped")
{
	// Emigrants selected with replacement record the same slot twice, and a
	// replacement operator with replacement can pick a slot already taken or
	// the same slot twice. Each slot gets one immigrant; the others are
	// discarded, not written over each other.
	TestNetwork lNet;
	TestIsland  lB = makeIsland(lNet, "b");
	makeIsland(lNet, "a");
	Beagle::Island::TransportReceiveOp::Handle lRecv =
		new Beagle::Island::TransportReceiveOp(new SelectGivenOp({4, 0, 0}));
	lRecv->addReceiveFrom("a");
	lB.registerOps({lRecv});
	lB.set<double>("ec.transport.maxreplace", 0.4);
	lB.set<bool>("ec.transport.replaceop", true);
	lB.initOps({lRecv});
	lB.transport().insertIndices({4, 4}, 0);
	post(lNet, "a", "b", kTransportRecipient, syncBag({100.0, 101.0, 102.0, 103.0, 104.0}));

	lRecv->operate(*lB.mDeme, *lB.mContext);

	// round(0.4 * 10) = 4 allowed: slot 4 once (best), then of the picks
	// {4, 0, 0} only 0 is new (second best). Two replaced.
	CHECK(demeFitnesses(*lB.mDeme) ==
	      std::vector<double>({103.0, 1.0, 2.0, 3.0, 104.0, 5.0, 6.0, 7.0, 8.0, 9.0}));
	CHECK_FALSE((*lB.mDeme)[0]->getFitness()->isValid());
	CHECK_FALSE((*lB.mDeme)[4]->getFitness()->isValid());
	CHECK((*lB.mDeme)[1]->getFitness()->isValid());
}

TEST_CASE("TransportReceiveOp without replacesent nor replaceop discards the immigrants")
{
	TestNetwork lNet;
	TestIsland  lB = makeIsland(lNet, "b");
	makeIsland(lNet, "a");
	Beagle::Island::TransportReceiveOp::Handle lRecv = new Beagle::Island::TransportReceiveOp;
	lRecv->addReceiveFrom("a");
	lB.registerOps({lRecv});
	lB.set<bool>("ec.transport.replacesent", false);
	lB.initOps({lRecv});
	lB.transport().insertIndices({3}, 0);
	post(lNet, "a", "b", kTransportRecipient, syncBag({100.0}));
	lRecv->operate(*lB.mDeme, *lB.mContext);
	CHECK(demeFitnesses(*lB.mDeme) ==
	      std::vector<double>({0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0}));
	CHECK(lB.transport().getNumberIndices(0) == 1);
}

TEST_CASE("TransportReceiveOp receives each message once, best first, in asynchronous mode")
{
	TestNetwork                                lNet;
	TestIsland                                 lB = makeIsland(lNet, "b");
	Beagle::Island::TransportReceiveOp::Handle lRecv = new Beagle::Island::TransportReceiveOp;
	lB.registerOps({lRecv});
	lB.set<bool>("ec.transport.sync", false);
	lB.initOps({lRecv});
	post(lNet, "a", "b", kTransportRecipient, makeBag({10.0, 30.0}));
	post(lNet, "c", "b", kTransportRecipient, makeBag({20.0, 40.0}));
	post(lNet, "c", "b", "Other", makeBag({99.0}));
	lB.mComms->getMessages(*lB.mContext);

	Beagle::Individual::Bag lBag;
	lRecv->receive(lBag, *lB.mContext);
	std::vector<double> lValues;
	for(unsigned int i = 0; i < lBag.size(); ++i) lValues.push_back(fitnessOf(*lBag[i]));
	CHECK(lValues == std::vector<double>({40.0, 30.0, 20.0, 10.0}));
	CHECK(lB.mComms->mWaits.empty());

	// Nothing left for it; a second receive returns an empty bag.
	lRecv->receive(lBag, *lB.mContext);
	CHECK(lBag.empty());
	REQUIRE(lB.mComms->getLocalQueue().size() == 1);
	CHECK(lB.mComms->getLocalQueue()[0].mRecipient == "Other");
}

TEST_CASE("TransportReceiveOp in synchronous mode takes one message from each ReceiveFrom island, in ReceiveFrom order")
{
	TestNetwork lNet;
	TestIsland  lB = makeIsland(lNet, "b");
	makeIsland(lNet, "c");
	makeIsland(lNet, "a");
	Beagle::Island::TransportReceiveOp::Handle lRecv = new Beagle::Island::TransportReceiveOp;
	lRecv->addReceiveFrom("c");
	lRecv->addReceiveFrom("a");
	lB.registerOps({lRecv});
	lB.initOps({lRecv});
	// Arrival order a, x, c, a: the second message of a and the one of x
	// (not a ReceiveFrom island) stay for later.
	post(lNet, "a", "b", kTransportRecipient, syncBag({1.0}));
	post(lNet, "x", "b", kTransportRecipient, syncBag({2.0}));
	post(lNet, "c", "b", kTransportRecipient, syncBag({3.0}));
	post(lNet, "a", "b", kTransportRecipient, syncBag({4.0}));

	Beagle::Individual::Bag lBag;
	lRecv->receive(lBag, *lB.mContext);
	CHECK(lB.mComms->mWaits == std::vector<std::string>({"c", "a"}));
	REQUIRE(lBag.size() == 2);
	CHECK(fitnessOf(*lBag[0]) == 3.0);
	CHECK(fitnessOf(*lBag[1]) == 1.0);
	REQUIRE(lNet.mInbox["b"].size() == 2);
	CHECK(lNet.mInbox["b"][0].mSender == "x");
	CHECK(lNet.mInbox["b"][1].mSender == "a");

	// A ReceiveFrom island with no message: the wait times out (an exception).
	CHECK_THROWS_AS(lRecv->receive(lBag, *lB.mContext), Beagle::RunTimeException);
}

TEST_CASE("A synchronous receive takes a message already moved to the local queue before waiting")
{
	TestNetwork lNet;
	TestIsland  lB = makeIsland(lNet, "b");
	makeIsland(lNet, "a");
	Beagle::Island::TransportReceiveOp::Handle lRecv = new Beagle::Island::TransportReceiveOp;
	lRecv->addReceiveFrom("a");
	lB.registerOps({lRecv});
	lB.initOps({lRecv});
	post(lNet, "a", "b", kTransportRecipient, syncBag({5.0}));
	post(lNet, "a", "b", kTransportRecipient, syncBag({6.0}));
	lB.mComms->getMessages(*lB.mContext);   // as CommunicationsOp would
	post(lNet, "a", "b", kTransportRecipient, syncBag({7.0}));

	for(double lExpected : {5.0, 6.0, 7.0}) {
		Beagle::Individual::Bag lBag;
		lRecv->receive(lBag, *lB.mContext);
		REQUIRE(lBag.size() == 1);
		CHECK(fitnessOf(*lBag[0]) == lExpected);
	}
	CHECK(lB.mComms->mWaits == std::vector<std::string>({"a"}));
}

TEST_CASE("TransportReceiveOp with maxreplace 0 still takes the messages in synchronous mode")
{
	TestNetwork lNet;
	TestIsland  lB = makeIsland(lNet, "b");
	makeIsland(lNet, "a");
	Beagle::Island::TransportReceiveOp::Handle lRecv = new Beagle::Island::TransportReceiveOp;
	lRecv->addReceiveFrom("a");
	lB.registerOps({lRecv});
	lB.set<double>("ec.transport.maxreplace", 0.0);
	lB.initOps({lRecv});
	lB.transport().insertIndices({0}, 0);
	post(lNet, "a", "b", kTransportRecipient, syncBag({100.0}));
	lRecv->operate(*lB.mDeme, *lB.mContext);
	CHECK(lNet.mInbox["b"].empty());
	CHECK(fitnessOf(*(*lB.mDeme)[0]) == 0.0);
}

TEST_CASE("Synchronous migration needs equal send and receive intervals")
{
	TestNetwork lNet;
	for(bool lSync : {true, false}) {
		CAPTURE(lSync);
		TestIsland                                 lA = makeIsland(lNet, lSync ? "s" : "t");
		Beagle::Island::TransportSendOp::Handle    lSend = new Beagle::Island::TransportSendOp;
		Beagle::Island::TransportReceiveOp::Handle lRecv = new Beagle::Island::TransportReceiveOp;
		lA.registerOps({lSend, lRecv});
		lA.set<bool>("ec.transport.sync", lSync);
		lA.set<unsigned int>("ec.transport.sendinterval", 2);
		if(lSync)
			CHECK_THROWS_AS(lA.initOps({lSend, lRecv}), Beagle::RunTimeException);
		else
			CHECK_NOTHROW(lA.initOps({lSend, lRecv}));
	}
}

TEST_CASE("TermSendOp sends Terminate on termination; in synchronous mode always, to the transport receiver")
{
	struct Case
	{
		bool        mSync;
		bool        mSuccess;
		bool        mSent;
		const char* mRecipient;
	};
	const Case lCases[] = {
		{true, true, true, "Island-TransportReceiveOp"},
		{true, false, true, "Island-TransportReceiveOp"},
		{false, true, true, "Island-TermReceiveOp"},
		{false, false, false, ""},
	};
	for(const Case& lCase : lCases) {
		CAPTURE(lCase.mSync);
		CAPTURE(lCase.mSuccess);
		TestNetwork lNet;
		TestIsland  lA = makeIsland(lNet, "a");
		makeIsland(lNet, "b");
		Beagle::Island::TermSendOp::Handle lTermSend = new Beagle::Island::TermSendOp;
		lTermSend->addAddress("b");
		lA.registerOps({lTermSend});
		lA.set<bool>("ec.transport.sync", lCase.mSync);
		lA.initOps({lTermSend});

		lTermSend->operate(*lA.mDeme, *lA.mContext);   // continue flag set: nothing
		CHECK(lNet.mInbox["b"].empty());

		lA.mContext->setContinueFlag(false);
		lA.mContext->setTerminationSuccessful(lCase.mSuccess);
		lTermSend->operate(*lA.mDeme, *lA.mContext);
		REQUIRE(lNet.mInbox["b"].size() == (lCase.mSent ? 1u : 0u));
		if(lCase.mSent) {
			// Synchronous: stamped with the generation (1) and deme (0) of a.
			CHECK(lNet.mInbox["b"][0].mBody == (lCase.mSync ? std::string("1/0\nTerminate") : std::string("Terminate")));
			CHECK(lNet.mInbox["b"][0].mSender == "a");
			CHECK(lNet.mInbox["b"][0].mRecipient == lCase.mRecipient);
		}
	}
}

TEST_CASE("In synchronous mode an island that stopped ends the receiver's evolution and is no longer waited for")
{
	TestNetwork lNet;
	TestIsland  lA = makeIsland(lNet, "a");
	TestIsland  lB = makeIsland(lNet, "b");
	makeIsland(lNet, "c");

	Beagle::Island::TermSendOp::Handle lTermSend = new Beagle::Island::TermSendOp;
	lTermSend->addAddress("b");
	lA.registerOps({lTermSend});
	lA.initOps({lTermSend});

	Beagle::Island::TransportReceiveOp::Handle lRecv = new Beagle::Island::TransportReceiveOp;
	lRecv->addReceiveFrom("a");
	lRecv->addReceiveFrom("c");
	Beagle::Island::TermReceiveOp::Handle lTermRecv = new Beagle::Island::TermReceiveOp;
	lB.registerOps({lRecv, lTermRecv});
	lB.initOps({lRecv, lTermRecv});

	// Generation 1: both send individuals.
	post(lNet, "a", "b", kTransportRecipient, syncBag({100.0}));
	post(lNet, "c", "b", kTransportRecipient, syncBag({101.0}));
	lRecv->operate(*lB.mDeme, *lB.mContext);
	CHECK_FALSE(lTermRecv->terminate(*lB.mDeme, *lB.mContext));

	// a stops at generation 1, after its send.
	lA.mContext->setContinueFlag(false);
	lA.mContext->setTerminationSuccessful(false);
	lTermSend->operate(*lA.mDeme, *lA.mContext);

	// Generation 2: Terminate takes the place of a's migration message.
	lB.mContext->setGeneration(2);
	post(lNet, "c", "b", kTransportRecipient, syncBag({102.0}, 2));
	lRecv->operate(*lB.mDeme, *lB.mContext);
	CHECK(lB.mComms->isStopped("a"));
	CHECK_FALSE(lB.mComms->isStopped("c"));
	CHECK(lTermRecv->terminate(*lB.mDeme, *lB.mContext));

	// a is not waited for again (there is no message from it).
	lB.mComms->mWaits.clear();
	lB.mContext->setGeneration(3);
	post(lNet, "c", "b", kTransportRecipient, syncBag({103.0}, 3));
	CHECK_NOTHROW(lRecv->operate(*lB.mDeme, *lB.mContext));
	CHECK(lB.mComms->mWaits == std::vector<std::string>({"c"}));
}

TEST_CASE("A transport that reports an island gone marks it as stopped")
{
	TestNetwork lNet;
	TestIsland  lB = makeIsland(lNet, "b");
	makeIsland(lNet, "a");
	lNet.mGone.insert("a");
	Beagle::Island::TransportReceiveOp::Handle lRecv = new Beagle::Island::TransportReceiveOp;
	lRecv->addReceiveFrom("a");
	Beagle::Island::TermReceiveOp::Handle lTermRecv = new Beagle::Island::TermReceiveOp;
	lB.registerOps({lRecv, lTermRecv});
	lB.initOps({lRecv, lTermRecv});
	Beagle::Individual::Bag lBag;
	lRecv->receive(lBag, *lB.mContext);
	CHECK(lBag.empty());
	CHECK(lB.mComms->isStopped("a"));
	CHECK(lTermRecv->terminate(*lB.mDeme, *lB.mContext));
}

TEST_CASE("TermReceiveOp in asynchronous mode stops on a queued Terminate and leaves the migration messages")
{
	TestNetwork                                lNet;
	TestIsland                                 lB = makeIsland(lNet, "b");
	Beagle::Island::TransportReceiveOp::Handle lRecv = new Beagle::Island::TransportReceiveOp;
	Beagle::Island::TermReceiveOp::Handle      lTermRecv = new Beagle::Island::TermReceiveOp;
	lB.registerOps({lRecv, lTermRecv});
	lB.set<bool>("ec.transport.sync", false);
	lB.initOps({lRecv, lTermRecv});
	post(lNet, "a", "b", kTransportRecipient, makeBag({100.0}));
	lB.mComms->getMessages(*lB.mContext);
	CHECK_FALSE(lTermRecv->terminate(*lB.mDeme, *lB.mContext));
	post(lNet, "c", "b", "Island-TermReceiveOp", "Terminate");
	lB.mComms->getMessages(*lB.mContext);
	CHECK(lTermRecv->terminate(*lB.mDeme, *lB.mContext));
	CHECK(lB.mComms->isStopped("c"));
	Beagle::Individual::Bag lBag;
	lRecv->receive(lBag, *lB.mContext);
	REQUIRE(lBag.size() == 1);
	CHECK(fitnessOf(*lBag[0]) == 100.0);
}

TEST_CASE("getMessages keeps the messages of the do-not-purge recipients and appends the new ones")
{
	TestNetwork                                lNet;
	TestIsland                                 lB = makeIsland(lNet, "b");
	Beagle::Island::TransportReceiveOp::Handle lRecv = new Beagle::Island::TransportReceiveOp;
	Beagle::Island::TermReceiveOp::Handle      lTermRecv = new Beagle::Island::TermReceiveOp;
	lB.registerOps({lRecv, lTermRecv});
	lB.initOps({lRecv, lTermRecv});
	post(lNet, "a", "b", kTransportRecipient, "first");
	post(lNet, "a", "b", "Other", "dropped");
	post(lNet, "a", "b", "Island-TermReceiveOp", "kept");
	lB.mComms->getMessages(*lB.mContext);
	post(lNet, "a", "b", kTransportRecipient, "second");
	lB.mComms->getMessages(*lB.mContext);
	const Communications::MessageQueue& lQueue = lB.mComms->getLocalQueue();
	REQUIRE(lQueue.size() == 3);
	CHECK(lQueue[0].mBody == "first");
	CHECK(lQueue[1].mBody == "kept");
	CHECK(lQueue[2].mBody == "second");

	std::string lBody;
	CHECK(lB.mComms->getNextMessage("Island-TermReceiveOp", lBody, *lB.mContext));
	CHECK(lBody == "kept");
	CHECK(lB.mComms->getNextMessage(kTransportRecipient, lBody, *lB.mContext));
	CHECK(lBody == "first");

	// A complete purge also takes what the transport holds.
	post(lNet, "a", "b", kTransportRecipient, "third");
	lB.mComms->purgeMessages(*lB.mContext, true);
	CHECK(lB.mComms->getLocalQueue().empty());
	CHECK(lNet.mInbox["b"].empty());
}

TEST_CASE("Island operators write and read back their attributes and children")
{
	TestNetwork     lNet;
	TestIsland      lA = makeIsland(lNet, "a");
	Beagle::System& lSystem = *lA.mSystem;

	SUBCASE("TransportSendOp")
	{
		const std::string lXML =
			"<Island-TransportSendOp comms=\"MyComms\" select=\"SelectBestOp\">"
			"<SendTo address=\"b\"/><SendTo address=\"c\" recipient=\"R\"/></Island-TransportSendOp>";
		Beagle::Island::TransportSendOp lOp;
		const std::string               lWritten = readAndWrite(lOp, lSystem, lXML);
		CHECK(lOp.getCommsName() == "MyComms");
		CHECK(lWritten == lXML);
		Beagle::Island::TransportSendOp lOp2;
		CHECK(readAndWrite(lOp2, lSystem, lWritten) == lWritten);
	}
	SUBCASE("TransportReceiveOp")
	{
		const std::string lXML =
			"<Island-TransportReceiveOp comms=\"MyComms\" replace=\"SelectWorstOp\">"
			"<ReceiveFrom address=\"c\"/><ReceiveFrom address=\"a\"/></Island-TransportReceiveOp>";
		Beagle::Island::TransportReceiveOp lOp;
		const std::string                  lWritten = readAndWrite(lOp, lSystem, lXML);
		CHECK(lWritten == lXML);
		CHECK(lOp.getReceiveFrom() == std::vector<std::string>({"c", "a"}));
		Beagle::Island::TransportReceiveOp lOp2;
		CHECK(readAndWrite(lOp2, lSystem, lWritten) == lWritten);
	}
	SUBCASE("TermSendOp")
	{
		const std::string lXML =
			"<Island-TermSendOp comms=\"MyComms\"><SendTo address=\"b\"/></Island-TermSendOp>";
		Beagle::Island::TermSendOp lOp;
		CHECK(readAndWrite(lOp, lSystem, lXML) == lXML);
		CHECK(lOp.getCommsName() == "MyComms");
	}
	SUBCASE("CommunicationsOp")
	{
		const std::string                lXML = "<Island-CommunicationsOp comms=\"MyComms\"/>";
		Beagle::Island::CommunicationsOp lOp;
		CHECK(readAndWrite(lOp, lSystem, lXML) == lXML);
		CHECK(lOp.getCommsName() == "MyComms");
		// The named component is the one used: none here, a clear error.
		try {
			lOp.operate(*lA.mDeme, *lA.mContext);
			FAIL("operate did not throw");
		} catch(Beagle::RunTimeException& inException) {
			CHECK(inException.getMessage().find("named 'MyComms'") != std::string::npos);
		}
	}
	SUBCASE("TermReceiveOp")
	{
		const std::string             lXML = "<Island-TermReceiveOp comms=\"MyComms\"/>";
		Beagle::Island::TermReceiveOp lOp;
		CHECK(readAndWrite(lOp, lSystem, lXML) == lXML);
		CHECK(lOp.getCommsName() == "MyComms");
	}
	SUBCASE("a missing address is an error")
	{
		Beagle::Island::TransportReceiveOp lOp;
		CHECK_THROWS_AS(readAndWrite(lOp, lSystem,
		                             "<Island-TransportReceiveOp><ReceiveFrom/></Island-TransportReceiveOp>"),
		                Beagle::IOException);
	}
}

TEST_CASE("TransportComponent writes and reads back its indices, and gives at most what it holds")
{
	TestNetwork                        lNet;
	TestIsland                         lA = makeIsland(lNet, "a");
	Beagle::Island::TransportComponent lComponent;
	lComponent.insertIndices({3, 7}, 0);
	lComponent.insertIndices({1}, 2);
	const std::string lWritten = lComponent.serialize();

	Beagle::Island::TransportComponent lRead;
	std::istringstream                 lStream(lWritten);
	Beagle::XML::Document              lDocument(lStream);
	lRead.readWithSystem(lDocument.getFirstDataTag(), *lA.mSystem);
	CHECK(lRead.serialize() == lWritten);
	CHECK(lRead.getNumberIndices(0) == 2);
	CHECK(lRead.getNumberIndices(1) == 0);
	CHECK(lRead.getNumberIndices(2) == 1);

	std::vector<unsigned int> lIndices;
	lRead.getIndices(5, lIndices, 0);
	CHECK(lIndices == std::vector<unsigned int>({3, 7}));
	lRead.getIndices(1, lIndices, 2);
	CHECK(lIndices == std::vector<unsigned int>({1}));
	lRead.getIndices(1, lIndices, 9);
	CHECK(lIndices.empty());

	std::istringstream    lBad("<Island-TransportComponent><Deme index=\"0\" size=\"2\"><Index>4</Index></Deme>"
	                           "</Island-TransportComponent>");
	Beagle::XML::Document lBadDocument(lBad);
	CHECK_THROWS_AS(lRead.readWithSystem(lBadDocument.getFirstDataTag(), *lA.mSystem), Beagle::IOException);
}

TEST_CASE("Island package: short and 2007 names, TransportComponent, Communications addresses")
{
	TestNetwork            lNet;
	TestIsland             lA = makeIsland(lNet, "a");
	const Beagle::Factory& lFactory = lA.mSystem->getFactory();
	CHECK(lFactory.getAllocator("Island-TransportSendOp").getPointer() != nullptr);
	CHECK(lFactory.getAllocator("DBIM-TransportSendOp").getPointer() != nullptr);
	CHECK(lFactory.resolveTypeName("DBIM-TransportReceiveOp") == "Island-TransportReceiveOp");
	CHECK(lFactory.resolveTypeName("DBIM-TermReceiveOp") == "Island-TermReceiveOp");
	CHECK(lA.mSystem->haveComponent("Island-TransportComponent").getPointer() != nullptr);
	CHECK(lA.mComms->getName() == "Island-Communications");

	std::istringstream    lStream("<Island-Communications><Address name=\"b\"/><Other/><Address name=\"c\"/>"
	                              "</Island-Communications>");
	Beagle::XML::Document lDocument(lStream);
	lA.mComms->readWithSystem(lDocument.getFirstDataTag(), *lA.mSystem);
	CHECK(lA.mComms->mRead == std::vector<std::string>({"b", "c"}));
}

TEST_CASE("Island operators without a Communications component fail at init with a clear message")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::Island::Package);
	lSystem->registerComponentParams();
	Beagle::Island::TransportReceiveOp lRecv;
	lRecv.registerParams(*lSystem);
	try {
		lRecv.init(*lSystem);
		FAIL("init did not throw");
	} catch(Beagle::RunTimeException& inException) {
		CHECK(inException.getMessage().find("found no Communications component named 'Island-Communications'") != std::string::npos);
	}
}

TEST_CASE("Synchronous message stamps: stampMessage and unstampMessage")
{
	unsigned int lGeneration = 99, lDeme = 99;
	std::string  lBody = "unchanged";
	CHECK(Communications::stampMessage(12, 3, "<Bag/>") == "12/3\n<Bag/>");
	REQUIRE(Communications::unstampMessage("12/3\n<Bag/>", lGeneration, lDeme, lBody));
	CHECK(lGeneration == 12);
	CHECK(lDeme == 3);
	CHECK(lBody == "<Bag/>");
	REQUIRE(Communications::unstampMessage("0/0\n", lGeneration, lDeme, lBody));
	CHECK(lBody.empty());
	// Not a stamp: the outputs are left alone.
	for(const char* lBad : {"Terminate", "<Bag/>\n", "/3\nx", "3/\nx", "3\nx", "a/3\nx", "1/2/3\nx",
	                        "99999999999/0\nx", "<A b=\"1/2\"/>\n"}) {
		CAPTURE(lBad);
		lGeneration = 7;
		lBody = "unchanged";
		CHECK_FALSE(Communications::unstampMessage(lBad, lGeneration, lDeme, lBody));
		CHECK(lGeneration == 7);
		CHECK(lBody == "unchanged");
	}
}

TEST_CASE("A synchronous receive throws on a message from another generation or deme, naming both islands and stamps")
{
	TestNetwork lNet;
	TestIsland  lB = makeIsland(lNet, "b");
	makeIsland(lNet, "a");
	Beagle::Island::TransportReceiveOp::Handle lRecv = new Beagle::Island::TransportReceiveOp;
	lRecv->addReceiveFrom("a");
	lB.registerOps({lRecv});
	lB.initOps({lRecv});
	// b is at generation 1, deme 0 (makeIsland).
	struct Case
	{
		std::string mMessage;
		const char* mError;
	};
	const Case lCases[] = {
		{Communications::stampMessage(2, 0, makeBag({1.0})),
		 "island 'b' at generation 1, deme 0 received from island 'a' the message of generation 2, deme 0"},
		{Communications::stampMessage(1, 1, makeBag({1.0})),
		 "island 'b' at generation 1, deme 0 received from island 'a' the message of generation 1, deme 1"},
		{makeBag({1.0}), "island 'b' (generation 1, deme 0) received from island 'a' a message without a generation/deme stamp"},
		{Communications::stampMessage(2, 0, "Terminate"),
		 "a Terminate sent at generation 2, deme 0, which takes the place of the message for generation 3, deme 0"},
		// Last (a is then stopped): a stopped at generation 0, and its
		// Terminate takes the place of its generation-1 message.
		{Communications::stampMessage(0, 0, "Terminate"), ""},
	};
	for(const Case& lCase : lCases) {
		CAPTURE(lCase.mError);
		lNet.mInbox["b"].clear();
		post(lNet, "a", "b", kTransportRecipient, lCase.mMessage);
		Beagle::Individual::Bag lBag;
		if(std::string(lCase.mError).empty()) {
			CHECK_NOTHROW(lRecv->receive(lBag, *lB.mContext));
			CHECK(lB.mComms->isStopped("a"));
		} else {
			try {
				lRecv->receive(lBag, *lB.mContext);
				FAIL("receive did not throw");
			} catch(Beagle::RunTimeException& inException) {
				CHECK(contains(inException.getMessage(), lCase.mError));
			}
		}
	}
}

TEST_CASE("A synchronous Terminate takes the place of the next message after the sender's deme and generation")
{
	// Two demes, interval 2: the messages are (2,0) (2,1) (4,0) (4,1) ...
	// An island that stops after deme d of generation g sends no more.
	struct Case
	{
		unsigned int mSentGen, mSentDeme, mGen, mDeme;
		bool         mOk;
	};
	const Case lCases[] = {
		{2, 0, 2, 1, true},    // stopped after deme 0 of a migration generation
		{2, 1, 4, 0, true},    // after the last deme
		{3, 0, 4, 0, true},    // at a generation without migration
		{3, 1, 4, 0, true},
		{0, 1, 2, 0, true},    // in the bootstrap
		{2, 0, 4, 0, false},   // deme 1 of generation 2 was skipped
		{2, 1, 2, 1, true},    // same step: TermSendOp before TransportSendOp
		{2, 0, 2, 0, true},
		{2, 1, 2, 0, false},
		{1, 0, 4, 0, false},
	};
	for(const Case& lCase : lCases) {
		CAPTURE(lCase.mSentGen);
		CAPTURE(lCase.mSentDeme);
		CAPTURE(lCase.mGen);
		CAPTURE(lCase.mDeme);
		TestNetwork lNet;
		TestIsland  lB = makeIsland(lNet, "b");
		makeIsland(lNet, "a");
		lB.mContext->setVivariumHandle(new Beagle::Vivarium(2, new Beagle::Deme));
		Beagle::Island::TransportReceiveOp::Handle lRecv = new Beagle::Island::TransportReceiveOp;
		lRecv->addReceiveFrom("a");
		lB.registerOps({lRecv});
		lB.set<unsigned int>("ec.transport.recvinterval", 2);
		lB.initOps({lRecv});
		lB.mContext->setGeneration(lCase.mGen);
		lB.mContext->setDemeIndex(lCase.mDeme);
		post(lNet, "a", "b", kTransportRecipient,
		     Communications::stampMessage(lCase.mSentGen, lCase.mSentDeme, "Terminate"));
		Beagle::Individual::Bag lBag;
		if(lCase.mOk) {
			CHECK_NOTHROW(lRecv->receive(lBag, *lB.mContext));
			CHECK(lB.mComms->isStopped("a"));
		} else {
			CHECK_THROWS_AS(lRecv->receive(lBag, *lB.mContext), Beagle::RunTimeException);
		}
	}
}

TEST_CASE("In synchronous mode TermSendOp must send to every island a TransportSendOp sends to")
{
	struct Case
	{
		bool                     mSync;
		std::vector<std::string> mTermTo;
		const char*              mError;
	};
	const Case lCases[] = {
		{true, {"b", "c"}, ""},
		{true, {"c", "b", "d"}, ""},
		{true, {"b"}, "'Island-TermSendOp' of island 'a' does not send to island 'c', which a TransportSendOp"},
		{false, {"b"}, ""},
	};
	for(const Case& lCase : lCases) {
		CAPTURE(lCase.mError);
		TestNetwork lNet;
		TestIsland  lA = makeIsland(lNet, "a");
		makeIsland(lNet, "b");
		makeIsland(lNet, "c");
		makeIsland(lNet, "d");
		Beagle::Island::TransportSendOp::Handle lSend = new Beagle::Island::TransportSendOp;
		lSend->addAddress("b");
		lSend->addAddress("c");
		Beagle::Island::TermSendOp::Handle lTermSend = new Beagle::Island::TermSendOp;
		for(const std::string& lTo : lCase.mTermTo) lTermSend->addAddress(lTo);
		lA.registerOps({lSend, lTermSend});
		lA.set<bool>("ec.transport.sync", lCase.mSync);
		if(std::string(lCase.mError).empty()) {
			CHECK_NOTHROW(lA.initOps({lSend, lTermSend}));
		} else {
			try {
				lA.initOps({lSend, lTermSend});
				FAIL("init did not throw");
			} catch(Beagle::RunTimeException& inException) {
				CHECK(contains(inException.getMessage(), lCase.mError));
			}
		}
	}
}

TEST_CASE("ec.transport.timeout must be greater than 0 in synchronous migration")
{
	struct Case
	{
		bool   mSync;
		double mTimeout;
		bool   mOk;
	};
	const Case lCases[] = {
		{true, 0.0, false},
		{true, -1.0, false},
		{true, 0.5, true},
		{false, 0.0, true},
	};
	for(const Case& lCase : lCases) {
		CAPTURE(lCase.mSync);
		CAPTURE(lCase.mTimeout);
		TestNetwork lNet;
		TestIsland  lA = makeIsland(lNet, "a");
		lA.set<bool>("ec.transport.sync", lCase.mSync);
		lA.set<double>("ec.transport.timeout", lCase.mTimeout);
		if(lCase.mOk) {
			CHECK_NOTHROW(lA.mSystem->initComponents());
		} else {
			try {
				lA.mSystem->initComponents();
				FAIL("init did not throw");
			} catch(Beagle::RunTimeException& inException) {
				CHECK(contains(inException.getMessage(), "island 'a': ec.transport.timeout is"));
				CHECK(contains(inException.getMessage(), "greater than 0"));
			}
		}
	}
}

TEST_CASE("A synchronous Terminate sent before the migration message of the same step stops the receiver")
{
	// Sender a has TermSendOp before TransportSendOp in its main loop: when it
	// stops at generation 1 it sends Terminate (1,0), then its migration
	// message (1,0). b, at generation 1, takes the Terminate and stops waiting.
	TestNetwork                        lNet;
	TestIsland                         lA = makeIsland(lNet, "a");
	TestIsland                         lB = makeIsland(lNet, "b");
	Beagle::Island::TermSendOp::Handle lTermSend = new Beagle::Island::TermSendOp;
	lTermSend->addAddress("b");
	Beagle::Island::TransportSendOp::Handle lSend = new Beagle::Island::TransportSendOp;
	lSend->addAddress("b");
	lA.registerOps({lTermSend, lSend});
	lA.initOps({lTermSend, lSend});
	Beagle::Island::TransportReceiveOp::Handle lRecv = new Beagle::Island::TransportReceiveOp;
	lRecv->addReceiveFrom("a");
	Beagle::Island::TermReceiveOp::Handle lTermRecv = new Beagle::Island::TermReceiveOp;
	lB.registerOps({lRecv, lTermRecv});
	lB.initOps({lRecv, lTermRecv});

	lA.mContext->setContinueFlag(false);
	lA.mContext->setTerminationSuccessful(true);
	lTermSend->operate(*lA.mDeme, *lA.mContext);
	lSend->operate(*lA.mDeme, *lA.mContext);
	REQUIRE(lNet.mInbox["b"].size() == 2);
	CHECK(lNet.mInbox["b"][0].mBody == "1/0\nTerminate");

	CHECK_NOTHROW(lRecv->operate(*lB.mDeme, *lB.mContext));
	CHECK(lB.mComms->isStopped("a"));
	CHECK(lTermRecv->terminate(*lB.mDeme, *lB.mContext));
	// The migration message that followed is not read.
	CHECK(lNet.mInbox["b"].size() == 1);
}

TEST_CASE("TransportReceiveOp with maxreplace 0 in asynchronous mode takes and discards the messages")
{
	TestNetwork                                lNet;
	TestIsland                                 lB = makeIsland(lNet, "b");
	Beagle::Island::TransportReceiveOp::Handle lRecv = new Beagle::Island::TransportReceiveOp;
	lB.registerOps({lRecv});
	lB.set<bool>("ec.transport.sync", false);
	lB.set<double>("ec.transport.maxreplace", 0.0);
	lB.initOps({lRecv});
	lB.transport().insertIndices({0}, 0);
	post(lNet, "a", "b", kTransportRecipient, makeBag({100.0}));
	post(lNet, "c", "b", "Other", makeBag({99.0}));
	lB.mComms->getMessages(*lB.mContext);
	REQUIRE(lB.mComms->getLocalQueue().size() == 2);
	lRecv->operate(*lB.mDeme, *lB.mContext);
	// The migration message is gone (the operator is on the do-not-purge list,
	// so nothing else would ever remove it); the other recipient's stays.
	REQUIRE(lB.mComms->getLocalQueue().size() == 1);
	CHECK(lB.mComms->getLocalQueue()[0].mRecipient == "Other");
	CHECK(fitnessOf(*(*lB.mDeme)[0]) == 0.0);
}

TEST_CASE("In synchronous mode TermSendOp initialized before the TransportSendOp still checks its SendTo islands")
{
	TestNetwork lNet;
	TestIsland  lA = makeIsland(lNet, "a");
	makeIsland(lNet, "b");
	makeIsland(lNet, "c");
	Beagle::Island::TransportSendOp::Handle lSend = new Beagle::Island::TransportSendOp;
	lSend->addAddress("b");
	lSend->addAddress("c");
	Beagle::Island::TermSendOp::Handle lTermSend = new Beagle::Island::TermSendOp;
	lTermSend->addAddress("b");
	lA.registerOps({lTermSend, lSend});
	lA.initOps({lTermSend, lSend});   // TermSendOp first, as in a bootstrap set
	try {
		lTermSend->operate(*lA.mDeme, *lA.mContext);
		FAIL("operate did not throw");
	} catch(Beagle::RunTimeException& inException) {
		CHECK(contains(inException.getMessage(),
		               "'Island-TermSendOp' of island 'a' does not send to island 'c', which a TransportSendOp"));
	}
	CHECK(lNet.mInbox["b"].empty());
}

TEST_CASE("TransportSendOp without a selection operator stops at init with a message")
{
	// [Island] A TransportSendOp built with a NULL selection operator and no
	// `select` attribute dereferenced it at the first migration.
	TestNetwork lNet;
	TestIsland  lA = makeIsland(lNet, "a");
	makeIsland(lNet, "b");
	Beagle::Island::TransportSendOp::Handle lSend = new Beagle::Island::TransportSendOp(Beagle::EC::SelectionOp::Handle(NULL));
	lSend->addAddress("b");
	lA.registerOps({lSend});
	try {
		lA.initOps({lSend});
		FAIL("init did not throw");
	} catch(Beagle::RunTimeException& inException) {
		CHECK(contains(inException.getMessage(), "selection operator"));
	}
}

TEST_CASE("TransportReceiveOp refuses a negative ec.transport.maxreplace")
{
	// [Island] A negative proportion was cast to an unsigned number of
	// individuals to replace.
	TestNetwork lNet;
	TestIsland  lB = makeIsland(lNet, "b");
	makeIsland(lNet, "a");
	Beagle::Island::TransportReceiveOp::Handle lRecv = new Beagle::Island::TransportReceiveOp;
	lRecv->addReceiveFrom("a");
	lB.registerOps({lRecv});
	lB.set<double>("ec.transport.maxreplace", -0.2);
	lB.initOps({lRecv});
	lB.transport().insertIndices({5, 6, 7}, 0);
	post(lNet, "a", "b", kTransportRecipient, syncBag({100.0, 103.0}));
	CHECK_THROWS_AS(lRecv->operate(*lB.mDeme, *lB.mContext), Beagle::ValidationException);
}
