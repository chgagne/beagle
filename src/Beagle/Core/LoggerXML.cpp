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
 *  \file   Beagle/Core/LoggerXML.cpp
 *  \brief  Source code of the class LoggerXML.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <cstddef>
#include <ctime>
#include <chrono>
#include <mutex>
#include <string>

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>
#endif //BEAGLE_HAVE_OPENMP

using namespace Beagle;

namespace
{

// Formats the current local time with strftime, as PACC::Date().get() did.
std::string currentTimeString(const char* inFormat)
{
	const std::time_t lNow = std::time(nullptr);
	std::tm           lTime;
	localtime_r(&lNow, &lTime);
	std::string lBuffer(128, '\0');
	while(true) {
		const std::size_t lSize = std::strftime(&lBuffer[0], lBuffer.size(), inFormat, &lTime);
		if(lSize > 0) {
			lBuffer.resize(lSize);
			return lBuffer;
		}
		if(lBuffer.size() >= 4096) return std::string();
		lBuffer.resize(lBuffer.size() * 2);
	}
}

// Writes of one message on one device: turns the streamer's auto-flush off, then,
// when the message is written (or its writing throws), restores the previous
// setting and flushes the device's stream once if inFlush is true (the decision
// of LoggerXML::shouldFlush(), taken before the message is written).
class MessageFlushGuard
{
public:
	MessageFlushGuard(Beagle::XML::Streamer& ioStreamer, std::ostream& ioStream, bool inFlush) :
		mStreamer(ioStreamer),
		mStream(ioStream),
		mPrevious(ioStreamer.getAutoFlush()),
		mFlush(inFlush)
	{
		mStreamer.setAutoFlush(false);
	}
	~MessageFlushGuard()
	{
		mStreamer.setAutoFlush(mPrevious);
		if(mFlush) {
			try {
				mStream.flush();
			} catch(...) { }
		}
	}
	MessageFlushGuard(const MessageFlushGuard&) = delete;
	MessageFlushGuard& operator=(const MessageFlushGuard&) = delete;

private:
	Beagle::XML::Streamer& mStreamer;
	std::ostream&          mStream;
	bool                   mPrevious;
	bool                   mFlush;
};

// Size of the log file's stream buffer: messages between two flushes are
// written out in blocks of this size.
const std::size_t kFileBufferSize = 65536;


}

/*!
 *  \brief Constructs an XML logger; nothing is written before init().
 */
LoggerXML::LoggerXML() :
	mStreamerConsole(std::cout),
	mStreamerFile(mStream),
	mConsoleOpen(false),
	mFileOpen(false),
	mTerminated(false)
{ }


/*!
 *  \brief Throws: a LoggerXML cannot be copied.
 *  \param inOrig Logger that would be copied; not used.
 *  \throw Beagle::InternalException Always.
 *
 *  Declared protected and defined only so that the allocator type compiles.
 */
LoggerXML::LoggerXML(const LoggerXML& inOrig) :
	Logger(inOrig),
	mStreamerConsole(std::cout),
	mStreamerFile(mStream),
	mConsoleOpen(false),
	mFileOpen(false),
	mTerminated(false)
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("LoggerXML", "LoggerXML", "LoggerXML");
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Destroys the logger after calling terminate(), which closes the documents and the file.
 */
LoggerXML::~LoggerXML()
{
	Beagle_StackTraceBeginM();
	terminate();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Throws: a LoggerXML cannot be assigned.
 *  \throw Beagle::InternalException Always.
 */
void LoggerXML::operator=(const LoggerXML&)
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("operator=", "LoggerXML", "LoggerXML");
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Opens the XML documents of the active devices, then calls Logger::init().
 *  \param ioSystem System that owns the logger, passed to Logger::init().
 *  \throw Beagle::RunTimeException If the log file cannot be opened.
 *
 *  If `lg.console.level` is not 0, opens the console document
 *  (openConsoleDocument()); if `lg.file.name` is not empty, opens the log file
 *  and its document (openFileDocument()). Logger::init() then logs the settings
 *  and the buffered messages. A device turned on later is opened by its first
 *  message.
 */
void LoggerXML::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	mTerminated = false;
	if((mConsoleLevel->getWrappedValue() != Logger::eNothing) && !mConsoleOpen) openConsoleDocument();
	if(!mFileName->getWrappedValue().empty() && !mFileOpen) openFileDocument();

	Logger::init(ioSystem);

	Beagle_StackTraceEndM();
}

/*!
 *  \brief Opens the console document: the XML declaration and the `Beagle` and `Logger` elements on std::cout.
 *
 *  The `Beagle` element has the `version` attribute. Called by init() when the
 *  console is active, or by the first message written to the console when its
 *  level is raised from 0 after init(). The caller serializes the call with the
 *  console writes.
 */
void LoggerXML::openConsoleDocument()
{
	Beagle_StackTraceBeginM();
	mStreamerConsole.insertHeader();
	mStreamerConsole.openTag("Beagle");
	mStreamerConsole.insertAttribute("version", BEAGLE_VERSION);
	mStreamerConsole.openTag("Logger");
	mConsoleOpen = true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Creates the log file named by `lg.file.name` and opens its document.
 *  \throw Beagle::RunTimeException If the file cannot be opened.
 *
 *  Renames an existing file of that name to the name followed by `~`, after
 *  removing any earlier such backup, creates the file and writes the XML
 *  declaration and the `Beagle` (with the `version` attribute) and `Logger`
 *  elements. Called by init() when a file name is set, or by the first message
 *  written to the file when the name is given after init(). The caller
 *  serializes the call with the file writes.
 */
void LoggerXML::openFileDocument()
{
	Beagle_StackTraceBeginM();
	// remove previous backup
	std::string lFilenameBak = mFileName->getWrappedValue() + "~";
	std::remove(lFilenameBak.c_str());
	std::rename(mFileName->getWrappedValue().c_str(), lFilenameBak.c_str());
	// open log file, with a buffer of kFileBufferSize bytes (set before each
	// open: the stream is closed here, and the buffer outlives it)
	if(!mFileBuffer) mFileBuffer.reset(new char[kFileBufferSize]);
	mStream.rdbuf()->pubsetbuf(mFileBuffer.get(), std::streamsize(kFileBufferSize));
	mStream.open(mFileName->getWrappedValue().c_str());
	if(!mStream.good())
		throw Beagle_RunTimeExceptionM(std::string("Cannot open log file ") + mFileName->getWrappedValue());
	mStreamerFile.insertHeader();
	mStreamerFile.openTag("Beagle");
	mStreamerFile.insertAttribute("version", BEAGLE_VERSION);
	mStreamerFile.openTag("Logger");
	mFileOpen = true;
	mLastFlushFile = std::chrono::steady_clock::now();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes a text message as a one-line `Log` element on each device whose level is at least \p inLevel.
 *  \param inMessage Message text. It is written unconverted
 *    (Beagle::XML::Streamer::insertStringContent() with `inConvert` false): a
 *    message that contains `<` or `&` and parses as an XML fragment is inserted
 *    as markup, which is how a serialized object buffered before init() comes
 *    out as XML; any other text is escaped.
 *  \param inLevel Level of the message.
 *  \param inFile Source file, written as the `file` attribute if `lg.show.file` is set.
 *  \param inFunction Function, written as the `function` attribute if `lg.show.function` is set.
 *
 *  \throw Beagle::RunTimeException If the log file must be opened (a file name
 *    given after init()) and cannot be.
 *
 *  Before init(), the message is added to the buffer instead (see Beagle::Logger).
 *  The file device is used only when `lg.file.name` is not empty. A device whose
 *  document is not open yet (turned on after init()) has it opened first, unless
 *  terminate() has been called. The console is written inside the OpenMP
 *  critical section `Beagle_Logger_Log_Console`, the file under #mFileMutex.
 *  A device's stream is flushed at most once per message, when the message is
 *  complete (not after each element, see Beagle::XML::Streamer::setAutoFlush()),
 *  and only if shouldFlush() says so (see `lg.flush.interval` in the class
 *  description).
 */
void LoggerXML::logMessage(const std::string& inMessage,
                           unsigned int       inLevel,
                           const std::string& inFile,
                           const std::string& inFunction)
{
	Beagle_StackTraceBeginM();

	if(isInitialized() == false) {
		// Same path as the Beagle_Log*M macros: buffered, emitted in order by Logger::init.
		addToBuffer(inMessage, inLevel, inFile, inFunction);
		return;
	}

	// log to console
	if(mConsoleLevel->getWrappedValue() >= inLevel) {
#pragma omp critical(Beagle_Logger_Log_Console)
		{
			MessageFlushGuard lFlush(mStreamerConsole, std::cout, shouldFlush(mLastFlushConsole, inLevel));
			if(!mConsoleOpen && !mTerminated) openConsoleDocument();
			mStreamerConsole.openTag("Log", false);
			if(mShowLevel->getWrappedValue()) mStreamerConsole.insertAttribute("level", uint2str(inLevel));
			if(mShowFile->getWrappedValue()) mStreamerConsole.insertAttribute("file", inFile);
			if(mShowFunction->getWrappedValue()) mStreamerConsole.insertAttribute("function", inFunction);
			if(mShowTime->getWrappedValue()) mStreamerConsole.insertAttribute("time", currentTimeString("%X"));
			mStreamerConsole.insertStringContent(inMessage, false);
			mStreamerConsole.closeTag();
		}
	}

	// log to file
	if(mFileLevel->getWrappedValue() >= inLevel && !mFileName->getWrappedValue().empty()) {
		std::string lOpenError;
		{
			std::lock_guard<std::mutex> lLock(mFileMutex);
			MessageFlushGuard           lFlush(mStreamerFile, mStream, shouldFlush(mLastFlushFile, inLevel));
			// An error opening the file is thrown after the lock is released.
			if(!mFileOpen && !mTerminated) {
				try {
					openFileDocument();
				} catch(Exception& inException) {
					lOpenError = inException.getMessage();
				}
			}
			if(lOpenError.empty()) {
				mStreamerFile.openTag("Log", false);
				if(mShowLevel->getWrappedValue()) mStreamerFile.insertAttribute("level", uint2str(inLevel));
				if(mShowFile->getWrappedValue()) mStreamerFile.insertAttribute("file", inFile);
				if(mShowFunction->getWrappedValue()) mStreamerFile.insertAttribute("function", inFunction);
				if(mShowTime->getWrappedValue()) mStreamerFile.insertAttribute("time", currentTimeString("%X"));
				mStreamerFile.insertStringContent(inMessage, false);
				mStreamerFile.closeTag();
			}
		}
		if(!lOpenError.empty()) throw Beagle_RunTimeExceptionM(lOpenError);
	}

	Beagle_StackTraceEndM();
}

/*!
 *  \brief Writes an object's XML inside an indented `Log` element on each device whose level is at least \p inLevel.
 *  \param inObject Object to log, written with its write() method.
 *  \param inLevel Level of the message.
 *  \param inFile Source file, written as the `file` attribute if `lg.show.file` is set.
 *  \param inFunction Function, written as the `function` attribute if `lg.show.function` is set.
 *
 *  Before init(), the object's serialize() text is added to the buffer instead,
 *  and is logged later by logMessage(). Otherwise the same filtering,
 *  attributes, opening of a device turned on after init(), locks and flush
 *  policy as logMessage().
 *  \throw Beagle::RunTimeException If the log file must be opened and cannot be.
 */
void LoggerXML::logObject(const Object& inObject, unsigned int inLevel, const std::string& inFile, const std::string& inFunction)
{
	Beagle_StackTraceBeginM();

	if(isInitialized() == false) {
		// Same path as the Beagle_Log*M macros: buffered (serialized), emitted in order by Logger::init.
		addToBuffer(inObject.serialize(), inLevel, inFile, inFunction);
		return;
	}

	// Log to console
	if(mConsoleLevel->getWrappedValue() >= inLevel) {
#pragma omp critical(Beagle_Logger_Log_Console)
		{
			MessageFlushGuard lFlush(mStreamerConsole, std::cout, shouldFlush(mLastFlushConsole, inLevel));
			if(!mConsoleOpen && !mTerminated) openConsoleDocument();
			mStreamerConsole.openTag("Log", true);
			if(mShowLevel->getWrappedValue()) mStreamerConsole.insertAttribute("level", uint2str(inLevel));
			if(mShowFile->getWrappedValue()) mStreamerConsole.insertAttribute("file", inFile);
			if(mShowFunction->getWrappedValue()) mStreamerConsole.insertAttribute("function", inFunction);
			if(mShowTime->getWrappedValue()) mStreamerConsole.insertAttribute("time", currentTimeString("%X"));
			inObject.write(mStreamerConsole, true);
			mStreamerConsole.closeTag();
		}
	}

	// Log to file
	if(mFileLevel->getWrappedValue() >= inLevel && !mFileName->getWrappedValue().empty()) {
		std::string lOpenError;
		{
			std::lock_guard<std::mutex> lLock(mFileMutex);
			MessageFlushGuard           lFlush(mStreamerFile, mStream, shouldFlush(mLastFlushFile, inLevel));
			// An error opening the file is thrown after the lock is released.
			if(!mFileOpen && !mTerminated) {
				try {
					openFileDocument();
				} catch(Exception& inException) {
					lOpenError = inException.getMessage();
				}
			}
			if(lOpenError.empty()) {
				mStreamerFile.openTag("Log", true);
				if(mShowLevel->getWrappedValue()) mStreamerFile.insertAttribute("level", uint2str(inLevel));
				if(mShowFile->getWrappedValue()) mStreamerFile.insertAttribute("file", inFile);
				if(mShowFunction->getWrappedValue()) mStreamerFile.insertAttribute("function", inFunction);
				if(mShowTime->getWrappedValue()) mStreamerFile.insertAttribute("time", currentTimeString("%X"));
				inObject.write(mStreamerFile, true);
				mStreamerFile.closeTag();
			}
		}
		if(!lOpenError.empty()) throw Beagle_RunTimeExceptionM(lOpenError);
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Closes the document of each device that has one open, and the log file.
 *
 *  Closes the open elements of the console document and of the file document,
 *  then the file, whatever the current values of `lg.console.level` and
 *  `lg.file.name`, and flushes std::cout: everything logged so far is written
 *  out, whatever `lg.flush.interval`. The logger stays marked initialized, but no
 *  document is opened after this call: a later message to a device without an
 *  open document is written as before, outside any document. A second call (the
 *  destructor after an explicit call) finds nothing left to close. init() opens
 *  the documents again.
 */
void LoggerXML::terminate()
{
	Beagle_StackTraceBeginM();
#pragma omp critical(Beagle_Logger_Log_Console)
	{
		if(mConsoleOpen) {
			mStreamerConsole.closeAll();
			mConsoleOpen = false;
		}
		try {
			std::cout.flush();
		} catch(...) { }
	}
	{
		std::lock_guard<std::mutex> lLock(mFileMutex);
		if(mFileOpen) {
			mStreamerFile.closeAll();
			mStream.close();
			mFileOpen = false;
		}
	}
	if(isInitialized()) mTerminated = true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Decides whether a device is flushed after a message, and records the flush.
 *  \param ioLastFlush Time of the device's last flush; set to the current time when the answer is true.
 *  \param inLevel Level of the message.
 *  \return True for a message of level Beagle::Logger::eBasic or lower, when
 *    `lg.flush.interval` is 0, or when at least that many milliseconds have
 *    passed since \p ioLastFlush; false otherwise.
 *
 *  Called before the message is written, with the device's lock held (the
 *  console critical section or #mFileMutex), so that \p ioLastFlush is read and
 *  written by one thread at a time.
 */
bool LoggerXML::shouldFlush(std::chrono::steady_clock::time_point& ioLastFlush, unsigned int inLevel)
{
	const unsigned int lInterval = mFlushInterval->getWrappedValue();
	if((inLevel <= Logger::eBasic) || (lInterval == 0)) {
		if(lInterval != 0) ioLastFlush = std::chrono::steady_clock::now();
		return true;
	}
	const std::chrono::steady_clock::time_point lNow = std::chrono::steady_clock::now();
	if((lNow - ioLastFlush) >= std::chrono::milliseconds(lInterval)) {
		ioLastFlush = lNow;
		return true;
	}
	return false;
}


/*!
 *  \brief Flushes both devices now, whatever `lg.flush.interval`.
 *
 *  Flushes std::cout inside the console critical section and the log file, if
 *  it is open, under #mFileMutex; errors of the streams are ignored.
 *  Beagle::Evolver::evolve() calls it when an exception
 *  leaves the run. It must not be called while the calling thread writes a
 *  message to this logger (from an object's write() method, for example): the
 *  file lock is not recursive.
 */
void LoggerXML::flush()
{
#pragma omp critical(Beagle_Logger_Log_Console)
	{
		try {
			std::cout.flush();
		} catch(...) { }
		mLastFlushConsole = std::chrono::steady_clock::now();
	}
	std::lock_guard<std::mutex> lLock(mFileMutex);
	try {
		if(mStream.is_open()) mStream.flush();
	} catch(...) { }
	mLastFlushFile = std::chrono::steady_clock::now();
}
