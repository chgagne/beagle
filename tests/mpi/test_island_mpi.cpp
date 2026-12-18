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

// Tests of the MPI island transport (Beagle::IslandMPI), built with BEAGLE_MPI.
//
//   mpiexec -n 3 beagle_island_mpi_tests   messages, addresses, timeout, close, wait after a
//                                          goodbye (ranks 0, 1, 2
//                                          are the islands island1, island2, island3)
//   beagle_island_mpi_tests --no-init      without mpiexec and without MPI_Init: init()
//                                          must fail with a clear message
//
// Exit status 0 if every check passes on every rank. Every wait is bounded
// (ec.transport.timeout); the CTest timeout is a second guard.

#include "Beagle/IslandMPI.hpp"
#include <mpi.h>

#include <chrono>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>

using Beagle::Island::Communications;
using Beagle::Island::CommunicationsMPI;

// Ruling C6 of Phase 10 PR D: the assignment kept the transport's own rank and
// took the other's addresses; nothing called it, and it is deleted.
static_assert(!std::is_copy_assignable<CommunicationsMPI>::value, "CommunicationsMPI is not assignable");

namespace
{

int gFailures = 0;
int gRank = -1;

#define CHECK(COND) check((COND), #COND, __LINE__)
void check(bool inOK, const char* inWhat, int inLine)
{
	if(inOK) return;
	++gFailures;
	std::cerr << "rank " << gRank << ": check failed, line " << inLine << ": " << inWhat << std::endl;
}

// Expect inFunction to throw a Beagle::Exception whose message contains inText.
template <class F>
void checkThrows(F inFunction, const std::string& inText, int inLine)
{
	try {
		inFunction();
	} catch(Beagle::Exception& inException) {
		if(inException.getMessage().find(inText) == std::string::npos) {
			++gFailures;
			std::cerr << "rank " << gRank << ", line " << inLine << ": message without '" << inText
			          << "': " << inException.getMessage() << std::endl;
		}
		return;
	}
	++gFailures;
	std::cerr << "rank " << gRank << ", line " << inLine << ": no exception (expected '" << inText << "')"
	          << std::endl;
}

// A System with the MPI transport and a Context, as an island has.
struct TestIsland
{
	Beagle::System::Handle    mSystem;
	CommunicationsMPI::Handle mComms;
	Beagle::Context::Handle   mContext;

	explicit TestIsland(double inTimeout = 30.0)
	{
		mSystem = new Beagle::System;
		mSystem->addPackage(new Beagle::Island::PackageMPI);
		mComms = Beagle::castHandleT<CommunicationsMPI>(mSystem->haveComponent("Island-Communications"));
		mSystem->registerComponentParams();
		set<std::string>("lg.file.name", "");
		set<unsigned int>("lg.console.level", 0);
		set<double>("ec.transport.timeout", inTimeout);
		mContext = new Beagle::Context;
		mContext->setSystemHandle(mSystem);
	}

	template <class T>
	void set(const std::string& inKey, const T& inValue)
	{
		Beagle::Object::Handle lEntry = mSystem->getRegister().getEntry(inKey);
		Beagle::castHandleT<Beagle::WrapperT<T>>(lEntry)->setWrappedValue(inValue);
	}

	void addIslands()
	{
		mComms->addAddress("island1", 0);
		mComms->addAddress("island2", 1);
		mComms->addAddress("island3", 2);
	}
};

// Body of message inSeq from inSender to inRecipient: a header, then a filler
// whose size and bytes depend on all three. Every tenth message is 300 KB
// (beyond the eager limit of the usual MPI transports), others are short or
// empty after the header.
std::string makeBody(const std::string& inSender, const std::string& inRecipient, unsigned int inSeq)
{
	std::ostringstream lOSS;
	lOSS << inSender << ":" << inRecipient << ":" << inSeq << ":";
	std::size_t  lSize = (inSeq % 10 == 3) ? 300000 : (inSeq * 37) % 101;
	std::string  lBody = lOSS.str();
	unsigned int lState = inSeq * 2654435761u + (unsigned int)inSender.size() * 97u + (unsigned char)inRecipient[0];
	for(std::size_t i = 0; i < lSize; ++i) {
		lState = lState * 1664525u + 1013904223u;
		lBody.push_back((char)(lState >> 24));  // any byte, NUL included
	}
	return lBody;
}

const unsigned int kMessages = 60;  // per sender and recipient

// Two senders (island1, island2) to one receiver (island3), interleaved, to
// recipients A and B, plus the receiver's checks.
void testInterleaved()
{
	TestIsland lIsland;
	lIsland.addIslands();
	lIsland.mComms->init(*lIsland.mSystem);
	const std::string lSelf = lIsland.mComms->getAddress();
	CHECK(lSelf == (gRank == 0 ? "island1" : gRank == 1 ? "island2"
	                                                    : "island3"));

	if(gRank < 2) {
		for(unsigned int i = 0; i < kMessages; ++i) {
			lIsland.mComms->sendMessage("island3", "A", makeBody(lSelf, "A", i), *lIsland.mContext);
			lIsland.mComms->sendMessage("island3", "B", makeBody(lSelf, "B", i), *lIsland.mContext);
		}
		// The destructor of the System waits for the pending sends.
		return;
	}

	// Let many messages from both senders arrive before taking any.
	std::this_thread::sleep_for(std::chrono::milliseconds(300));
	Beagle::Context& lContext = *lIsland.mContext;
	const char*      lSenders[] = {"island1", "island2"};
	const char*      lRecipients[] = {"A", "B"};
	unsigned int     lNext[2][2] = {{0, 0}, {0, 0}};
	// First half by waitForMessage, in an order unrelated to the arrival
	// order: island2's B messages first, then its A messages, then island1's
	// (each wait skips the messages of the other sender and recipient).
	for(int s = 1; s >= 0; --s) {
		for(int r = 1; r >= 0; --r) {
			for(unsigned int i = 0; i < kMessages / 2; ++i) {
				std::string lBody;
				CHECK(lIsland.mComms->waitForMessage(lSenders[s], lRecipients[r], lBody, lContext));
				CHECK(lBody == makeBody(lSenders[s], lRecipients[r], lNext[s][r]));
				++lNext[s][r];
			}
		}
	}
	// The rest by getMessageQueue, which gives every message received, in
	// arrival order: the order per (sender, recipient) must hold.
	const std::chrono::steady_clock::time_point lDeadline =
		std::chrono::steady_clock::now() + std::chrono::seconds(30);
	unsigned int lLeft = 2 * kMessages;
	while((lLeft > 0) && (std::chrono::steady_clock::now() < lDeadline)) {
		Communications::MessageQueue lQueue;
		lIsland.mComms->getMessageQueue(lQueue);
		for(const Communications::Message& lMessage : lQueue) {
			int s = (lMessage.mSender == "island1") ? 0 : (lMessage.mSender == "island2") ? 1
																						  : -1;
			int r = (lMessage.mRecipient == "A") ? 0 : (lMessage.mRecipient == "B") ? 1
																					: -1;
			CHECK((s >= 0) && (r >= 0));
			if((s < 0) || (r < 0)) continue;
			CHECK(lMessage.mBody == makeBody(lSenders[s], lRecipients[r], lNext[s][r]));
			++lNext[s][r];
			--lLeft;
		}
		if(lQueue.empty()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
	CHECK(lLeft == 0);
	for(int s = 0; s < 2; ++s) {
		for(int r = 0; r < 2; ++r) CHECK(lNext[s][r] == kMessages);
	}
}

void waitAlone(TestIsland& lIsland);

// A wait with no message ends with an exception after ec.transport.timeout.
void testTimeout()
{
	// Only rank 2 waits (0.3 s). The others stay open until it is done (a
	// goodbye from island1 would end the wait with false), then all close
	// with the long timeout.
	TestIsland lIsland(gRank == 2 ? 0.3 : 30.0);
	lIsland.addIslands();
	lIsland.mComms->init(*lIsland.mSystem);
	if(gRank == 2) waitAlone(lIsland);
	MPI_Barrier(MPI_COMM_WORLD);
}

void waitAlone(TestIsland& lIsland)
{
	std::string                                 lBody;
	const std::chrono::steady_clock::time_point lStart = std::chrono::steady_clock::now();
	checkThrows([&]() {
		lIsland.mComms->waitForMessage("island1", "nobody", lBody, *lIsland.mContext);
	},
	            "waited 0.3 s for a message from island 'island1'", __LINE__);
	const double lElapsed =
		std::chrono::duration<double>(std::chrono::steady_clock::now() - lStart).count();
	CHECK((lElapsed >= 0.3) && (lElapsed < 5.0));
	checkThrows([&]() {
		lIsland.mComms->waitForMessage("nowhere", "nobody", lBody, *lIsland.mContext);
	},
	            "island 'nowhere' has no address", __LINE__);
	checkThrows([&]() {
		lIsland.mComms->sendMessage("nowhere", "nobody", "x", *lIsland.mContext);
	},
	            "island 'nowhere' has no address", __LINE__);
	checkThrows([&]() {
		lIsland.mComms->sendMessage("island1", CommunicationsMPI::cGoodbye, "x", *lIsland.mContext);
	},
	            "is reserved for the transport", __LINE__);
	// Close with the long timeout too.
	lIsland.set<double>("ec.transport.timeout", 30.0);
}

// An island that stops first (island1) still takes the large messages that
// island3 sends it afterwards, until island3 says goodbye: island3's sends
// complete and both close well before ec.transport.timeout (30 s).
void testEarlyClose()
{
	TestIsland lIsland;
	lIsland.addIslands();
	lIsland.mComms->init(*lIsland.mSystem);
	const std::chrono::steady_clock::time_point lStart = std::chrono::steady_clock::now();
	if(gRank == 2) {
		std::this_thread::sleep_for(std::chrono::milliseconds(500));
		for(unsigned int i = 0; i < 3; ++i) {
			lIsland.mComms->sendMessage("island1", "A", std::string(300000 + i, 'x'), *lIsland.mContext);
		}
	}
	lIsland.mComms->close();
	const double lElapsed =
		std::chrono::duration<double>(std::chrono::steady_clock::now() - lStart).count();
	CHECK(lIsland.mComms->getPendingSends() == 0);
	CHECK(lElapsed < 10.0);
	if(gRank == 0) CHECK(lElapsed >= 0.4);  // waited for island3's goodbye
	checkThrows([&]() {
		lIsland.mComms->sendMessage("island2", "A", "x", *lIsland.mContext);
	},
	            "sent after close()", __LINE__);
	lIsland.mComms->close();  // a second close does nothing
}

// close() waits for inactivity, not for a total time: island1 and island2
// close at once, island3 keeps sending to both every 0.6 s for about 3 s,
// five times ec.transport.timeout (0.6 s between messages is within it), then
// closes. No island may give up (no warning), and island1 and island2 wait
// until island3's goodbye.
void testLongClose()
{
	TestIsland lIsland(1.0);
	lIsland.addIslands();
	lIsland.mComms->init(*lIsland.mSystem);
	const std::chrono::steady_clock::time_point lStart = std::chrono::steady_clock::now();
	if(gRank == 2) {
		for(unsigned int i = 0; i < 5; ++i) {
			std::this_thread::sleep_for(std::chrono::milliseconds(600));
			lIsland.mComms->sendMessage("island1", "A", std::string(300000 + i, 'x'), *lIsland.mContext);
			lIsland.mComms->sendMessage("island2", "A", std::string(10 + i, 'y'), *lIsland.mContext);
		}
	}
	std::ostringstream lErrors;
	std::streambuf*    lOld = std::cerr.rdbuf(lErrors.rdbuf());
	lIsland.mComms->close();
	std::cerr.rdbuf(lOld);
	const double lElapsed =
		std::chrono::duration<double>(std::chrono::steady_clock::now() - lStart).count();
	if(!lErrors.str().empty()) std::cerr << "rank " << gRank << ": close() wrote: " << lErrors.str();
	CHECK(lErrors.str().find("Warning: CommunicationsMPI") == std::string::npos);
	CHECK(lIsland.mComms->getPendingSends() == 0);
	if(gRank != 2) CHECK(lElapsed >= 2.5);  // waited for island3's goodbye
	CHECK(lElapsed < 20.0);
}

// waitForMessage returns false once the sender has said goodbye and its
// messages are taken: island1 sends two messages to island2 and closes;
// island2 takes them, then its next wait returns false at once, well before
// ec.transport.timeout (30 s).
void testWaitAfterGoodbye()
{
	TestIsland lIsland;
	lIsland.addIslands();
	lIsland.mComms->init(*lIsland.mSystem);
	if(gRank == 0) {
		lIsland.mComms->sendMessage("island2", "A", "first", *lIsland.mContext);
		lIsland.mComms->sendMessage("island2", "A", "second", *lIsland.mContext);
	} else if(gRank == 1) {
		std::string                                 lBody;
		const std::chrono::steady_clock::time_point lStart = std::chrono::steady_clock::now();
		CHECK(lIsland.mComms->waitForMessage("island1", "A", lBody, *lIsland.mContext));
		CHECK(lBody == "first");
		CHECK(lIsland.mComms->waitForMessage("island1", "A", lBody, *lIsland.mContext));
		CHECK(lBody == "second");
		CHECK(!lIsland.mComms->waitForMessage("island1", "A", lBody, *lIsland.mContext));
		CHECK(!lIsland.mComms->waitForMessage("island1", "B", lBody, *lIsland.mContext));
		const double lElapsed =
			std::chrono::duration<double>(std::chrono::steady_clock::now() - lStart).count();
		CHECK(lElapsed < 10.0);
	}
	lIsland.mComms->close();
}

// Addresses: read, written, checked.
void testAddresses()
{
	TestIsland lIsland;
	CHECK(lIsland.mSystem->getFactory().getAllocator("Island-CommunicationsMPI") != NULL);
	checkThrows([&]() { lIsland.mComms->addAddress("x", -1); }, "negative rank", __LINE__);
	lIsland.mComms->addAddress("x", 1);
	lIsland.mComms->addAddress("x", 1);
	checkThrows([&]() { lIsland.mComms->addAddress("x", 2); }, "already has rank 1", __LINE__);
	checkThrows([&]() { lIsland.mComms->addAddress("y", 1); }, "same rank 1", __LINE__);

	const std::string lXML =
		"<Island-Communications>"
		"<Address name=\"island1\"><Rank>0</Rank></Address>"
		"<Address name=\"island2\"><Rank>1</Rank></Address>"
		"<Address name=\"island3\"><Rank>2</Rank></Address>"
		"</Island-Communications>";
	std::istringstream    lStream(lXML);
	Beagle::XML::Document lDocument(lStream);
	lIsland.mComms->readWithSystem(lDocument.getFirstDataTag(), *lIsland.mSystem);
	CHECK(lIsland.mComms->getAddresses().size() == 3);  // "x" replaced
	CHECK(lIsland.mComms->haveAddress("island2"));
	CHECK(!lIsland.mComms->haveAddress("x"));
	CHECK(lIsland.mComms->getRank("island3") == 2);
	CHECK(lIsland.mComms->serialize() == lXML);
	lIsland.mComms->init(*lIsland.mSystem);
	CHECK(lIsland.mComms->getAddress() == "island" + std::to_string(gRank + 1));

	const char* lBad[] = {
		"<Island-Communications><Address><Rank>0</Rank></Address></Island-Communications>",
		"<Island-Communications><Address name=\"a\"/></Island-Communications>",
		"<Island-Communications><Address name=\"a\"><Rank>-1</Rank></Address></Island-Communications>",
		"<Island-Communications><Address name=\"a\"><Rank>1x</Rank></Address></Island-Communications>",
		("<Island-Communications><Address name=\"a\"><Rank>0</Rank></Address>"
		 "<Address name=\"b\"><Rank>0</Rank></Address></Island-Communications>")};
	for(const char* lText : lBad) {
		std::istringstream    lBadStream(lText);
		Beagle::XML::Document lBadDocument(lBadStream);
		bool                  lThrown = false;
		try {
			lIsland.mComms->readWithSystem(lBadDocument.getFirstDataTag(), *lIsland.mSystem);
		} catch(Beagle::IOException&) {
			lThrown = true;
		}
		if(!lThrown) std::cerr << "rank " << gRank << ": accepted " << lText << std::endl;
		CHECK(lThrown);
	}

	// Back to the three islands, which the destructor says goodbye to.
	lIsland.mComms->readWithSystem(lDocument.getFirstDataTag(), *lIsland.mSystem);
	CHECK(lIsland.mComms->getAddresses().size() == 3);

	// A rank outside MPI_COMM_WORLD, and no address for this process's rank
	// (neither is initialized, so neither says goodbye).
	TestIsland lOutside;
	lOutside.addIslands();
	lOutside.mComms->addAddress("island4", 5);
	checkThrows([&]() { lOutside.mComms->init(*lOutside.mSystem); },
	            "island 'island4' has rank 5, but MPI_COMM_WORLD has 3 processes", __LINE__);
	TestIsland lMissing;
	lMissing.mComms->addAddress("other", (gRank + 1) % 3);
	checkThrows([&]() { lMissing.mComms->init(*lMissing.mSystem); },
	            "no island address has rank " + std::to_string(gRank), __LINE__);

	// The MPI transport needs a positive timeout even in asynchronous
	// migration (close() waits that long for the goodbyes).
	TestIsland lZero(0.0);
	lZero.addIslands();
	lZero.set<bool>("ec.transport.sync", false);
	checkThrows([&]() { lZero.mComms->init(*lZero.mSystem); },
	            "ec.transport.timeout is 0, but the MPI transport waits", __LINE__);
}

}  // namespace


int main(int argc, char** argv)
{
	if((argc == 2) && (std::string(argv[1]) == "--no-init")) {
		// Without MPI_Init: init() and the transport's operations say so.
		TestIsland lIsland;
		lIsland.addIslands();
		checkThrows([&]() { lIsland.mComms->init(*lIsland.mSystem); },
		            "MPI is not initialized. The program must call MPI_Init", __LINE__);
		checkThrows([&]() { lIsland.mComms->sendMessage("island2", "A", "x", *lIsland.mContext); },
		            "MPI is not initialized", __LINE__);
		// The allocator allocates and clones a transport, and refuses to assign one
		// (ruling C6: the assignment operator is deleted).
		CommunicationsMPI::Alloc lAlloc;
		Beagle::Object::Handle   lAllocated = lAlloc.allocate();
		CHECK(dynamic_cast<CommunicationsMPI*>(lAllocated.getPointer()) != nullptr);
		Beagle::Object::Handle lCloned = lAlloc.clone(*lAllocated);
		CHECK(dynamic_cast<CommunicationsMPI*>(lCloned.getPointer()) != nullptr);
		checkThrows([&]() { lAlloc.copy(*lCloned, *lAllocated); }, "cannot be assigned", __LINE__);
		std::cout << (gFailures == 0 ? "OK" : "FAILED") << ": MPI_Init missing" << std::endl;
		return gFailures == 0 ? 0 : 1;
	}

	MPI_Init(&argc, &argv);
	int lSize = 0;
	MPI_Comm_rank(MPI_COMM_WORLD, &gRank);
	MPI_Comm_size(MPI_COMM_WORLD, &lSize);
	if(lSize != 3) {
		if(gRank == 0) std::cerr << "run with mpiexec -n 3 (got " << lSize << " processes)" << std::endl;
		MPI_Finalize();
		return 1;
	}
	try {
		testAddresses();
		MPI_Barrier(MPI_COMM_WORLD);
		testInterleaved();
		MPI_Barrier(MPI_COMM_WORLD);
		testTimeout();
		MPI_Barrier(MPI_COMM_WORLD);
		testEarlyClose();
		MPI_Barrier(MPI_COMM_WORLD);
		testLongClose();
		MPI_Barrier(MPI_COMM_WORLD);
		testWaitAfterGoodbye();
	} catch(Beagle::Exception& inException) {
		++gFailures;
		std::cerr << "rank " << gRank << ": unexpected exception:" << std::endl;
		inException.explain(std::cerr);
	} catch(std::exception& inException) {
		++gFailures;
		std::cerr << "rank " << gRank << ": unexpected exception: " << inException.what() << std::endl;
	}
	int lTotal = 0;
	MPI_Allreduce(&gFailures, &lTotal, 1, MPI_INT, MPI_SUM, MPI_COMM_WORLD);
	if(gRank == 0) std::cout << (lTotal == 0 ? "OK" : "FAILED") << ": " << lTotal << " failed checks" << std::endl;
	MPI_Finalize();
	return lTotal == 0 ? 0 : 1;
}
