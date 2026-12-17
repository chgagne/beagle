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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */


/*!
 *  \file   Beagle/Island/CommunicationsMPI.cpp
 *  \brief  Source code of class Island::CommunicationsMPI.
 */

#include "Beagle/IslandMPI.hpp"

#include <mpi.h>

#include <algorithm>
#include <chrono>
#include <climits>
#include <cmath>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using namespace Beagle;

const char* const Island::CommunicationsMPI::cGoodbye = "Island-CommunicationsMPI-Goodbye";


//! A send in progress: its MPI request and the buffer it sends.
struct Island::CommunicationsMPI::PendingSend
{
	MPI_Request       mRequest;  //!< Request of the MPI_Isend.
	std::vector<char> mBuffer;   //!< Message sent; must live until the send completes.
};


namespace
{

//! Longest wait of the transport, from ec.transport.timeout: a negative value counts as 0 (no
//! wait), and the wait is capped at about 115 days, as in CommunicationsLocal.
std::chrono::milliseconds getWait(double inTimeout)
{
	const double lTimeout = std::min(std::max(inTimeout, 0.0), 1.0e7);
	return std::chrono::milliseconds((long long)std::ceil(lTimeout * 1000.0));
}

//! Text of an MPI error code.
std::string getMPIError(int inCode)
{
	char lString[MPI_MAX_ERROR_STRING];
	int  lLength = 0;
	if(MPI_Error_string(inCode, lString, &lLength) != MPI_SUCCESS) return "MPI error " + std::to_string(inCode);
	return std::string(lString, (std::size_t)lLength);
}

}


/*!
 *  \brief Construct the MPI transport (no address yet).
 *  \param inName Name of the component.
 */
Island::CommunicationsMPI::CommunicationsMPI(const std::string& inName) :
	Communications(inName),
	mRank(-1),
	mClosed(false)
{ }


/*!
 *  \brief Copy the configuration (the addresses) of a transport.
 *  \param inOriginal Transport copied.
 *
 *  Received messages, pending sends and the rank are not copied: the copy
 *  is not initialized (its destructor sends no goodbye) until init().
 */
Island::CommunicationsMPI::CommunicationsMPI(const CommunicationsMPI& inOriginal) :
	Communications(inOriginal),
	mRanks(inOriginal.mRanks),
	mRank(-1),
	mClosed(false)
{ }


/*!
 *  \brief Copy the configuration (the addresses) of a transport.
 *  \param inOriginal Transport copied.
 *
 *  This transport keeps its rank, received messages and pending sends.
 */
Island::CommunicationsMPI& Island::CommunicationsMPI::operator=(const CommunicationsMPI& inOriginal)
{
	if(this == &inOriginal) return *this;
	Communications::operator=(inOriginal);
	mRanks = inOriginal.mRanks;
	return *this;
}


/*!
 *  \brief Close the transport (close()) if the program has not.
 */
Island::CommunicationsMPI::~CommunicationsMPI()
{
	try {
		close();
	} catch(...) { }
	// Sends still pending (if any) keep their buffers: MPI may still read them.
	mSends.clear();
}


/*!
 *  \brief Say goodbye to the other islands and wait for theirs and for the pending sends.
 *
 *  Sends a goodbye (recipient cGoodbye) to every other island of the
 *  address list, then receives and drops every message of the transport
 *  until a goodbye has come from each of them and every send of this island
 *  has completed, or ec.transport.timeout seconds have passed with nothing
 *  happening (no send completed, no message or goodbye received): the island
 *  that stops first waits while its neighbours run their last generations,
 *  as long as each of them sends within the timeout. On a timeout
 *  a warning names what is missing, and the pending sends are released with
 *  MPI_Request_free (their buffers are left allocated). Does nothing if the
 *  component was never initialized, is already closed, or MPI is not
 *  running. Sending after close() throws.
 */
void Island::CommunicationsMPI::close()
{
	Beagle_StackTraceBeginM();
	if(mClosed) return;
	mClosed = true;
	int lInitialized = 0, lFinalized = 0;
	MPI_Initialized(&lInitialized);
	MPI_Finalized(&lFinalized);
	if(!lInitialized || lFinalized || (mRank < 0)) return;

	for(std::map<std::string, int>::const_iterator lItr = mRanks.begin(); lItr != mRanks.end(); ++lItr) {
		if(lItr->second != mRank) post(lItr->first, cGoodbye, std::string());
	}
	// The deadline moves forward whenever something happens (a send completes,
	// a message or a goodbye arrives): an island that stops first waits as
	// long as its neighbours are still running and sending, and gives up only
	// after ec.transport.timeout seconds with nothing happening.
	const std::chrono::milliseconds       lWait = getWait(getTimeout());
	std::chrono::steady_clock::time_point lDeadline = std::chrono::steady_clock::now() + lWait;
	std::vector<std::string>              lMissing;
	mArrived.clear();
	for(;;) {
		const std::size_t lSendsBefore = mSends.size();
		const std::size_t lGoodbyesBefore = mGoodbyes.size();
		completeSends();
		receiveArrived();
		if((mSends.size() != lSendsBefore) || (mGoodbyes.size() != lGoodbyesBefore) || !mArrived.empty()) {
			lDeadline = std::chrono::steady_clock::now() + lWait;
		}
		mArrived.clear();
		lMissing.clear();
		for(std::map<std::string, int>::const_iterator lItr = mRanks.begin(); lItr != mRanks.end(); ++lItr) {
			if((lItr->second != mRank) && (mGoodbyes.find(lItr->first) == mGoodbyes.end())) {
				lMissing.push_back(lItr->first);
			}
		}
		if(mSends.empty() && lMissing.empty()) return;
		if(std::chrono::steady_clock::now() >= lDeadline) break;
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
	std::ostringstream lOSS;
	lOSS << "Warning: CommunicationsMPI of island '" << getAddress() << "' (rank " << mRank
	     << ") gave up closing after " << getTimeout() << " s with nothing arriving (ec.transport.timeout): "
	     << mSends.size() << " send(s) not completed, no goodbye from";
	for(std::size_t i = 0; i < lMissing.size(); ++i) lOSS << (i == 0 ? " " : ", ") << "'" << lMissing[i] << "'";
	if(lMissing.empty()) lOSS << " no island";
	std::cerr << lOSS.str() << std::endl;
	for(std::size_t i = 0; i < mSends.size(); ++i) MPI_Request_free(&mSends[i]->mRequest);
	mSends.clear();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Add an island address.
 *  \param inName Island name.
 *  \param inRank Its rank in MPI_COMM_WORLD.
 *  \throw Beagle::RunTimeException If the name is empty, the rank negative,
 *    the name already has another rank or the rank another name.
 */
void Island::CommunicationsMPI::addAddress(const std::string& inName, int inRank)
{
	Beagle_StackTraceBeginM();
	if(inName.empty()) {
		throw Beagle_RunTimeExceptionM("CommunicationsMPI: an island address needs a name!");
	}
	if(inRank < 0) {
		throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI: island '") + inName +
		                               "' has the negative rank " + std::to_string(inRank) + "!");
	}
	for(std::map<std::string, int>::const_iterator lItr = mRanks.begin(); lItr != mRanks.end(); ++lItr) {
		if((lItr->first == inName) && (lItr->second != inRank)) {
			throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI: island '") + inName +
			                               "' is given rank " + std::to_string(inRank) +
			                               ", but it already has rank " + std::to_string(lItr->second) + "!");
		}
		if((lItr->first != inName) && (lItr->second == inRank)) {
			throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI: islands '") + lItr->first +
			                               "' and '" + inName + "' have the same rank " +
			                               std::to_string(inRank) + " (one island per rank)!");
		}
	}
	mRanks[inName] = inRank;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Return the rank of an island.
 *  \param inAddress Island name.
 *  \throw Beagle::RunTimeException If the island has no address.
 */
int Island::CommunicationsMPI::getRank(const std::string& inAddress) const
{
	Beagle_StackTraceBeginM();
	std::map<std::string, int>::const_iterator lItr = mRanks.find(inAddress);
	if(lItr == mRanks.end()) {
		throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI of island '") + getAddress() +
		                               "': island '" + inAddress + "' has no address (no <Address> with a <Rank>)!");
	}
	return lItr->second;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Return true if the island has an address.
 *  \param inAddress Island name.
 */
bool Island::CommunicationsMPI::haveAddress(const std::string& inAddress)
{
	return mRanks.find(inAddress) != mRanks.end();
}


/*!
 *  \brief Throw if MPI is not initialized, or already finalized.
 *  \param inWhat What the component was doing (for the message).
 */
void Island::CommunicationsMPI::checkMPI(const std::string& inWhat) const
{
	Beagle_StackTraceBeginM();
	int lInitialized = 0, lFinalized = 0;
	MPI_Initialized(&lInitialized);
	MPI_Finalized(&lFinalized);
	if(!lInitialized) {
		throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI (") + inWhat +
		                               "): MPI is not initialized. The program must call MPI_Init "
		                               "before initializing the island's evolver, and MPI_Finalize "
		                               "after destroying its System.");
	}
	if(lFinalized) {
		throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI (") + inWhat +
		                               "): MPI is already finalized.");
	}
	if(mRank < 0 && inWhat != "init") {
		throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI (") + inWhat +
		                               "): the component is not initialized (init() sets the island's address).");
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Check MPI and the addresses, and set the island's address from its rank.
 *  \param ioSystem Evolutionary system.
 *  \throw Beagle::RunTimeException If ec.transport.timeout is not greater
 *    than 0, MPI is not initialized, a rank is not in MPI_COMM_WORLD, or no
 *    address has this process's rank.
 */
void Island::CommunicationsMPI::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Communications::init(ioSystem);
	checkTimeout("the MPI transport waits for the other islands' goodbyes when it closes");
	checkMPI("init");
	int lRank = -1, lSize = 0;
	int lCode = MPI_Comm_rank(MPI_COMM_WORLD, &lRank);
	if(lCode == MPI_SUCCESS) lCode = MPI_Comm_size(MPI_COMM_WORLD, &lSize);
	if(lCode != MPI_SUCCESS) {
		throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI: MPI_Comm_rank/MPI_Comm_size failed: ") +
		                               getMPIError(lCode));
	}
	std::string lOwnName;
	for(std::map<std::string, int>::const_iterator lItr = mRanks.begin(); lItr != mRanks.end(); ++lItr) {
		if(lItr->second >= lSize) {
			throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI: island '") + lItr->first +
			                               "' has rank " + std::to_string(lItr->second) +
			                               ", but MPI_COMM_WORLD has " + std::to_string(lSize) +
			                               " processes (ranks 0 to " + std::to_string(lSize - 1) + ")!");
		}
		if(lItr->second == lRank) lOwnName = lItr->first;
	}
	if(lOwnName.empty()) {
		throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI: no island address has rank ") +
		                               std::to_string(lRank) + ", the rank of this process: give each island "
		                                                       "an <Address name=\"...\"><Rank>...</Rank></Address> (or addAddress())!");
	}
	setAddress(lOwnName);
	mRank = lRank;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Read an island address: \c <Address name="island2"><Rank>1</Rank></Address>.
 *  \param inIter The \c <Address> element.
 *  \throw Beagle::IOException If the name or the rank is missing or invalid.
 */
void Island::CommunicationsMPI::readAddress(Beagle::XML::ConstIterator inIter, System&)
{
	Beagle_StackTraceBeginM();
	const std::string lName = inIter->getAttribute("name");
	if(lName.empty()) {
		throw Beagle_IOExceptionNodeM(*inIter, "attribute 'name' of tag <Address> expected!");
	}
	std::string lRankText;
	bool        lFound = false;
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Rank")) {
			lFound = true;
			Beagle::XML::ConstIterator lText = lChild->getFirstChild();
			if(lText && (lText->getType() == Beagle::XML::eString)) lRankText = lText->getValue();
		}
	}
	if(!lFound) {
		throw Beagle_IOExceptionNodeM(*inIter, std::string("tag <Rank> expected in <Address name=\"") + lName + "\">!");
	}
	std::istringstream lISS(lRankText);
	long               lRank = -1;
	lISS >> lRank;
	if(lRankText.empty() || lISS.fail() || !lISS.eof() || (lRank < 0) || (lRank > INT_MAX)) {
		throw Beagle_IOExceptionNodeM(*inIter, std::string("invalid rank '") + lRankText + "' of island '" + lName + "': a rank is an integer of at least 0!");
	}
	try {
		addAddress(lName, (int)lRank);
	} catch(Exception& inException) {
		throw Beagle_IOExceptionNodeM(*inIter, inException.getMessage());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Read the component: its \c <Address> children replace the addresses.
 *  \param inIter XML iterator on the element.
 *  \param ioSystem Evolutionary system.
 */
void Island::CommunicationsMPI::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	mRanks.clear();
	Communications::readWithSystem(inIter, ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Write the addresses.
 *  \param ioStreamer XML streamer.
 *  \param inIndent Whether to indent.
 */
void Island::CommunicationsMPI::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	for(std::map<std::string, int>::const_iterator lItr = mRanks.begin(); lItr != mRanks.end(); ++lItr) {
		ioStreamer.openTag("Address", inIndent);
		ioStreamer.insertAttribute("name", lItr->first);
		ioStreamer.openTag("Rank", false);
		ioStreamer.insertStringContent(std::to_string(lItr->second));
		ioStreamer.closeTag();
		ioStreamer.closeTag();
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Return the island name of a rank, or "rank <n>" if it has none.
 *  \param inRank Rank.
 */
std::string Island::CommunicationsMPI::getSenderName(int inRank) const
{
	for(std::map<std::string, int>::const_iterator lItr = mRanks.begin(); lItr != mRanks.end(); ++lItr) {
		if(lItr->second == inRank) return lItr->first;
	}
	return "rank " + std::to_string(inRank);
}


/*!
 *  \brief Release the buffers of the completed sends.
 */
void Island::CommunicationsMPI::completeSends()
{
	Beagle_StackTraceBeginM();
	std::vector<PendingSend*>::iterator lItr = mSends.begin();
	while(lItr != mSends.end()) {
		int       lDone = 0;
		const int lCode = MPI_Test(&(*lItr)->mRequest, &lDone, MPI_STATUS_IGNORE);
		if(lCode != MPI_SUCCESS) {
			throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI of island '") + getAddress() +
			                               "': a send failed: " + getMPIError(lCode));
		}
		if(lDone) {
			delete *lItr;
			lItr = mSends.erase(lItr);
		} else {
			++lItr;
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Receive every message that has arrived and append it to mArrived
 *    (a goodbye is recorded in mGoodbyes instead).
 */
void Island::CommunicationsMPI::receiveArrived()
{
	Beagle_StackTraceBeginM();
	for(;;) {
		int        lFlag = 0;
		MPI_Status lStatus;
		int        lCode = MPI_Iprobe(MPI_ANY_SOURCE, cTag, MPI_COMM_WORLD, &lFlag, &lStatus);
		if(lCode != MPI_SUCCESS) {
			throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI of island '") + getAddress() +
			                               "': MPI_Iprobe failed: " + getMPIError(lCode));
		}
		if(!lFlag) return;
		int lCount = 0;
		MPI_Get_count(&lStatus, MPI_BYTE, &lCount);
		const int         lSource = lStatus.MPI_SOURCE;
		std::vector<char> lBuffer((std::size_t)std::max(lCount, 1));
		// The only receiver is this thread: the first message from lSource
		// with the tag is the one probed.
		lCode = MPI_Recv(lBuffer.data(), lCount, MPI_BYTE, lSource, cTag, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
		if(lCode != MPI_SUCCESS) {
			throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI of island '") + getAddress() +
			                               "': MPI_Recv failed: " + getMPIError(lCode));
		}
		const std::size_t lSize = (std::size_t)lCount;
		std::size_t       lRecipientLength = 0;
		if(lSize >= 4) {
			for(std::size_t i = 0; i < 4; ++i) lRecipientLength = (lRecipientLength << 8) | (unsigned char)lBuffer[i];
		}
		if((lSize < 4) || (lRecipientLength > lSize - 4)) {
			throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI of island '") + getAddress() +
			                               "': malformed message of " + std::to_string(lSize) +
			                               " bytes from rank " + std::to_string(lSource) +
			                               " (tag " + std::to_string(cTag) + ")!");
		}
		Message lMessage;
		lMessage.mSender = getSenderName(lSource);
		lMessage.mRecipient.assign(lBuffer.data() + 4, lRecipientLength);
		if(lMessage.mRecipient == cGoodbye) {
			mGoodbyes.insert(lMessage.mSender);
			continue;
		}
		lMessage.mBody.assign(lBuffer.data() + 4 + lRecipientLength, lSize - 4 - lRecipientLength);
		mArrived.push_back(lMessage);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Send a message to an island (MPI_Isend; never waits for the receiver).
 *  \param inAddress Name of the receiving island.
 *  \param inRecipient Name of the recipient on the receiving island.
 *  \param inMessage Body of the message.
 *  \throw Beagle::RunTimeException If MPI is not ready, the island has no
 *    address, the message is too long for one MPI message, the recipient is
 *    cGoodbye, or close() was called.
 */
void Island::CommunicationsMPI::sendMessage(const std::string& inAddress,
                                            const std::string& inRecipient,
                                            const std::string& inMessage,
                                            Context&)
{
	Beagle_StackTraceBeginM();
	checkMPI("sendMessage");
	getRank(inAddress);
	const std::size_t lSize = 4 + inRecipient.size() + inMessage.size();
	if((inRecipient.size() > 0xFFFFFFFFu) || (lSize > (std::size_t)INT_MAX)) {
		throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI of island '") + getAddress() +
		                               "': message to island '" + inAddress + "' too long (" +
		                               std::to_string(lSize) + " bytes) for one MPI message!");
	}
	if(mClosed) {
		throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI of island '") + getAddress() +
		                               "': message to island '" + inAddress + "' sent after close()!");
	}
	if(inRecipient == cGoodbye) {
		throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI: the recipient name '") + cGoodbye +
		                               "' is reserved for the transport!");
	}
	post(inAddress, inRecipient, inMessage);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Start the send of one message (MPI_Isend) and keep its buffer.
 *  \param inAddress Name of the receiving island.
 *  \param inRecipient Recipient.
 *  \param inMessage Body.
 */
void Island::CommunicationsMPI::post(const std::string& inAddress,
                                     const std::string& inRecipient,
                                     const std::string& inMessage)
{
	Beagle_StackTraceBeginM();
	const int         lDestination = getRank(inAddress);
	const std::size_t lSize = 4 + inRecipient.size() + inMessage.size();
	completeSends();
	PendingSend* lSend = new PendingSend;
	lSend->mBuffer.resize(lSize);
	const std::size_t lRecipientLength = inRecipient.size();
	for(std::size_t i = 0; i < 4; ++i) lSend->mBuffer[i] = (char)((lRecipientLength >> (8 * (3 - i))) & 0xFF);
	std::copy(inRecipient.begin(), inRecipient.end(), lSend->mBuffer.begin() + 4);
	std::copy(inMessage.begin(), inMessage.end(), lSend->mBuffer.begin() + 4 + (std::ptrdiff_t)lRecipientLength);
	const int lCode = MPI_Isend(lSend->mBuffer.data(), (int)lSize, MPI_BYTE, lDestination, cTag,
	                            MPI_COMM_WORLD, &lSend->mRequest);
	if(lCode != MPI_SUCCESS) {
		delete lSend;
		throw Beagle_RunTimeExceptionM(std::string("CommunicationsMPI of island '") + getAddress() +
		                               "': MPI_Isend to island '" + inAddress + "' failed: " + getMPIError(lCode));
	}
	mSends.push_back(lSend);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Append the messages received since the last call, in arrival order.
 *  \param ioQueue Queue the messages are appended to.
 */
void Island::CommunicationsMPI::getMessageQueue(MessageQueue& ioQueue)
{
	Beagle_StackTraceBeginM();
	checkMPI("getMessageQueue");
	completeSends();
	receiveArrived();
	ioQueue.insert(ioQueue.end(), mArrived.begin(), mArrived.end());
	mArrived.clear();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Wait for the oldest message from island \c inFrom to \c inRecipient.
 *  \param inFrom Name of the sending island.
 *  \param inRecipient Name of the recipient.
 *  \param outBody Body of the message.
 *  \return True if a message was received; false if \c inFrom has said
 *    goodbye (closed its transport) and none of its messages is left.
 *  \throw Beagle::RunTimeException After ec.transport.timeout seconds
 *    without the message, or if \c inFrom has no address.
 *
 *  Messages from other islands or to other recipients that arrive meanwhile
 *  are kept, in arrival order, for later calls and getMessageQueue().
 */
bool Island::CommunicationsMPI::waitForMessage(const std::string& inFrom,
                                               const std::string& inRecipient,
                                               std::string&       outBody,
                                               Context&)
{
	Beagle_StackTraceBeginM();
	checkMPI("waitForMessage");
	getRank(inFrom);
	const std::chrono::milliseconds             lWait = getWait(getTimeout());
	const std::chrono::steady_clock::time_point lDeadline = std::chrono::steady_clock::now() + lWait;
	std::chrono::microseconds                   lSleep(50);
	const std::chrono::microseconds             lMaxSleep(10000);
	for(;;) {
		completeSends();
		receiveArrived();
		for(MessageQueue::iterator lItr = mArrived.begin(); lItr != mArrived.end(); ++lItr) {
			if((lItr->mSender == inFrom) && (lItr->mRecipient == inRecipient)) {
				outBody.swap(lItr->mBody);
				mArrived.erase(lItr);
				return true;
			}
		}
		// A goodbye comes after every message of its sender (MPI keeps the
		// order of the messages of one sender): that island sends no more.
		if(mGoodbyes.find(inFrom) != mGoodbyes.end()) return false;
		const std::chrono::steady_clock::time_point lNow = std::chrono::steady_clock::now();
		if(lNow >= lDeadline) {
			std::ostringstream lOSS;
			lOSS << "island '" << getAddress() << "' (rank " << mRank << ") waited "
			     << (double)lWait.count() / 1000.0 << " s for a message from island '" << inFrom
			     << "' (rank " << mRanks[inFrom] << ") to '" << inRecipient
			     << "' (ec.transport.timeout) and received none!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		std::this_thread::sleep_for(std::min<std::chrono::steady_clock::duration>(lSleep, lDeadline - lNow));
		lSleep = std::min(lSleep * 2, lMaxSleep);
	}
	Beagle_StackTraceEndM();
}
