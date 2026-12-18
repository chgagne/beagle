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
 *  \author Christian Gagne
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

//! Longest wait of the transport, from `ec.transport.timeout`: a negative value counts as 0 (no
//! wait), and the wait is capped at 10^7 s (about 115 days), as in CommunicationsLocal.
std::chrono::milliseconds getWait(double inTimeout)
{
	const double lTimeout = std::min(std::max(inTimeout, 0.0), 1.0e7);
	return std::chrono::milliseconds((long long)std::ceil(lTimeout * 1000.0));
}

//! Text of an MPI error code ("MPI error <code>" if MPI cannot give one).
std::string getMPIError(int inCode)
{
	char lString[MPI_MAX_ERROR_STRING];
	int  lLength = 0;
	if(MPI_Error_string(inCode, lString, &lLength) != MPI_SUCCESS) return "MPI error " + std::to_string(inCode);
	return std::string(lString, (std::size_t)lLength);
}

}


/*!
 *  \brief Constructs the MPI transport, with no address and not initialized.
 *  \param inName Name of the component; Island::PackageMPI gives "Island-Communications".
 */
Island::CommunicationsMPI::CommunicationsMPI(const std::string& inName) :
	Communications(inName),
	mRank(-1),
	mClosed(false)
{ }


/*!
 *  \brief Copies the addresses and the Communications members of a transport.
 *  \param inOriginal Transport copied.
 *
 *  The members of Communications are copied, local queue and address
 *  included. The MPI state (messages in mArrived, pending sends, goodbyes,
 *  rank, closed flag) is not: the copy is not initialized (its destructor
 *  sends no goodbye) until init().
 */
Island::CommunicationsMPI::CommunicationsMPI(const CommunicationsMPI& inOriginal) :
	Communications(inOriginal),
	mRanks(inOriginal.mRanks),
	mRank(-1),
	mClosed(false)
{ }


/*!
 *  \brief Allocates a transport with the default name, not initialized.
 *  \return Pointer to the new transport; the caller owns it.
 */
Beagle::Object* Island::CommunicationsMPI::Alloc::allocate() const
{
	Beagle_StackTraceBeginM();
	return new CommunicationsMPI;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Allocates a copy of a transport with the copy constructor.
 *  \param inOriginal Transport copied; must be a CommunicationsMPI.
 *  \return Pointer to the new transport, not initialized; the caller owns it.
 *  \throw Beagle::BadCastException In a Debug build, if \p inOriginal is not a
 *    CommunicationsMPI.
 */
Beagle::Object* Island::CommunicationsMPI::Alloc::clone(const Beagle::Object& inOriginal) const
{
	Beagle_StackTraceBeginM();
	return new CommunicationsMPI(castObjectT<const CommunicationsMPI&>(inOriginal));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Refuses to assign a transport to another.
 *  \param outCopy Not used.
 *  \param inOriginal Not used.
 *  \throw Beagle::RunTimeException Always: CommunicationsMPI has no assignment.
 */
void Island::CommunicationsMPI::Alloc::copy(Beagle::Object& /*outCopy*/, const Beagle::Object& /*inOriginal*/) const
{
	Beagle_StackTraceBeginM();
	throw Beagle_RunTimeExceptionM("Island::CommunicationsMPI cannot be assigned: allocate or clone a transport instead");
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Closes the transport (close()) if the program has not.
 *
 *  Exceptions of close() are swallowed. This is also what happens when an
 *  island fails and its System is destroyed: see "Failures" in the class
 *  description.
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
 *  \brief Says goodbye to the other islands and waits for theirs and for the pending sends.
 *
 *  Sends a goodbye (recipient cGoodbye) to every other island of the
 *  address list, then drops the messages kept in mArrived and receives and
 *  drops every message of the transport until a goodbye has come from each
 *  of them and every send of this island has completed, or
 *  `ec.transport.timeout` seconds have passed with nothing happening (no
 *  send completed, no message or goodbye received): the island that stops
 *  first waits while its neighbours run their last generations, as long as
 *  something happens within each timeout. On a timeout a warning on
 *  std::cerr names what is missing, and the pending sends are released with
 *  MPI_Request_free (their buffers are left allocated, since MPI may still
 *  read them). Does nothing if the component was never initialized, is
 *  already closed, or MPI is not running; in every case the component counts
 *  as closed afterwards, and sending throws. See "Shutdown" in the class
 *  description for the bound on the timeout.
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
 *  \brief Adds an island address (nothing if the same name and rank are there).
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
 *  \brief Returns the rank of an island.
 *  \param inAddress Island name.
 *  \return Its rank in MPI_COMM_WORLD.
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
 *  \brief Tells whether an island has an address.
 *  \param inAddress Island name.
 *  \return True if \p inAddress has a rank.
 */
bool Island::CommunicationsMPI::haveAddress(const std::string& inAddress)
{
	return mRanks.find(inAddress) != mRanks.end();
}


/*!
 *  \brief Throws if MPI is not initialized or already finalized, or if the component is not initialized.
 *  \param inWhat What the component was doing (for the message); with
 *    "init", the component's own initialization is not checked.
 *  \throw Beagle::RunTimeException In those cases.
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
 *  \brief Checks MPI and the addresses, and sets the island's address from its rank.
 *  \param ioSystem Evolutionary system.
 *  \throw Beagle::RunTimeException If `ec.transport.timeout` is not greater
 *    than 0 (in either migration mode), MPI is not initialized or already
 *    finalized, a rank is not in MPI_COMM_WORLD, or no address has this
 *    process's rank.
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
 *  \brief Reads one `Address` element and adds its name and rank (addAddress()).
 *  \param inIter The `Address` element, for example
 *    `<Address name="island2"><Rank>1</Rank></Address>`.
 *  \param ioSystem Evolutionary system (not used).
 *  \throw Beagle::IOException If the `name` attribute or the `Rank` child is
 *    missing, if the rank is not a decimal integer in [0, INT_MAX], or if
 *    addAddress() refuses the address (the name already has another rank,
 *    or the rank another name).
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
 *  \brief Reads the component: its `Address` children replace every address.
 *  \param inIter XML node of the component.
 *  \param ioSystem Evolutionary system.
 *
 *  Addresses given before with addAddress() are dropped too.
 */
void Island::CommunicationsMPI::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	mRanks.clear();
	Communications::readWithSystem(inIter, ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the addresses, in name order, as read by readAddress().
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
 *  \brief Returns the island name of a rank.
 *  \param inRank Rank.
 *  \return The name with that rank, or "rank <n>" if none has it.
 */
std::string Island::CommunicationsMPI::getSenderName(int inRank) const
{
	for(std::map<std::string, int>::const_iterator lItr = mRanks.begin(); lItr != mRanks.end(); ++lItr) {
		if(lItr->second == inRank) return lItr->first;
	}
	return "rank " + std::to_string(inRank);
}


/*!
 *  \brief Releases the buffers of the completed sends (MPI_Test on each pending send).
 *  \throw Beagle::RunTimeException If MPI_Test reports an error.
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
 *  \brief Receives every message that has arrived and appends it to mArrived.
 *  \throw Beagle::RunTimeException If MPI_Iprobe or MPI_Recv fails, or a
 *    message is shorter than its length prefix says (see "Message format" in
 *    the class description).
 *
 *  Loops on MPI_Iprobe(MPI_ANY_SOURCE, cTag) until nothing is pending. A
 *  goodbye (recipient cGoodbye) is recorded in mGoodbyes instead of
 *  mArrived. Never waits.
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
 *  \brief Sends a message to an island (MPI_Isend; never waits for the receiver).
 *  \param inAddress Name of the receiving island.
 *  \param inRecipient Name of the recipient on the receiving island.
 *  \param inMessage Body of the message.
 *  \param ioContext Evolutionary context (not used).
 *  \throw Beagle::RunTimeException If MPI is not ready, the component is not
 *    initialized, the island has no address, the message is too long for one
 *    MPI message (INT_MAX bytes with the prefix and recipient), close() was
 *    called, the recipient is cGoodbye, or MPI_Isend fails.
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
 *  \brief Starts the send of one message (MPI_Isend) and keeps its buffer in mSends.
 *  \param inAddress Name of the receiving island.
 *  \param inRecipient Recipient.
 *  \param inMessage Body.
 *  \throw Beagle::RunTimeException If the island has no address or MPI_Isend fails.
 *
 *  Builds the buffer described in "Message format" in the class description,
 *  after releasing the buffers of the sends completed so far. Used by
 *  sendMessage() and by close() for the goodbyes, without their checks.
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
 *  \brief Appends the messages received since the last call, in arrival order.
 *  \param ioQueue Queue the messages are appended to.
 *  \throw Beagle::RunTimeException If MPI is not ready or the component not initialized.
 *
 *  Receives what has arrived from MPI, then hands over everything in
 *  mArrived, including the messages kept by earlier waitForMessage() calls.
 *  Never waits.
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
 *  \brief Waits for the oldest message from one island to one recipient.
 *  \param inFrom Name of the sending island.
 *  \param inRecipient Name of the recipient.
 *  \param outBody Body of the message.
 *  \param ioContext Evolutionary context (not used).
 *  \return True if a message was received; false if \p inFrom has said
 *    goodbye (closed its transport) and none of its messages to
 *    \p inRecipient is left.
 *  \throw Beagle::RunTimeException After `ec.transport.timeout` seconds
 *    without the message, if \p inFrom has no address, or if MPI is not
 *    ready or the component not initialized.
 *
 *  Polls MPI with a sleep of 50 microseconds, doubled at each round up to 10
 *  milliseconds, and never past the deadline. Messages from other islands
 *  or to other recipients that arrive meanwhile are kept, in arrival order,
 *  for later calls and getMessageQueue().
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
