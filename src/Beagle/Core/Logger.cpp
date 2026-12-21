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
 *  \file   Beagle/Core/Logger.cpp
 *  \brief  Source code of the class Logger.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <cstddef>
#include <ctime>
#include <string>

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

}


/*!
 *  \brief Buffers a message until the logger is initialized, or logs it if it already is.
 *  \param inMessage Message text.
 *  \param inLevel Level of the message.
 *  \param inFile Source file that logged the message.
 *  \param inFunction Function that logged the message.
 *
 *  Before init(), the message is appended to the buffer, which init() empties
 *  through logMessage(); after, it is passed to logMessage() at once, which
 *  filters it by level. See the class description.
 */
void Logger::addToBuffer(std::string  inMessage,
                         unsigned int inLevel,
                         std::string  inFile,
                         std::string  inFunction)
{
	Beagle_StackTraceBeginM();
	if(isInitialized()) {
		logMessage(inMessage, inLevel, inFile, inFunction);
		return;
	}
	mBuffer.push_back(Logger::Message(inMessage, inLevel, inFile, inFunction));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces this logger's buffer by a copy of another logger's buffer.
 *  \param inLogger Logger whose buffered messages are copied.
 *
 *  Beagle::System calls it when it replaces its initial LoggerXML by the logger
 *  of the factory's `Logger` concept, so that the messages logged so far are
 *  not lost.
 */
void Logger::copyBuffer(const Logger& inLogger)
{
	Beagle_StackTraceBeginM();
	mBuffer = inLogger.mBuffer;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Marks the logger initialized, logs its settings, then the buffered messages.
 *  \param ioSystem System that owns the logger; not used here.
 *
 *  Subclasses open their devices first and call this method last. It sets the
 *  initialized flag, so that logMessage() writes instead of buffering, logs at
 *  level basic the version of Open BEAGLE and the device settings ("Setting
 *  console log level 2", "Logging to file 'beagle.log'", or that a device is
 *  disabled), then passes every buffered message to logMessage(), in order, and
 *  empties the buffer.
 */
void Logger::init(System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();

	// Set initialized flag
	setInitializedFlag(true);

	// Log Beagle version and current log levels
	logMessage(std::string("Open BEAGLE, version ") + BEAGLE_VERSION, eBasic, __FILE__, __PRETTY_FUNCTION__);
	if(mConsoleLevel->getWrappedValue() == Logger::eNothing) {
		logMessage("Console logging is disabled", eBasic, __FILE__, __PRETTY_FUNCTION__);
	} else {
		logMessage(std::string("Setting console log level ") + mConsoleLevel->serialize(), eBasic, __FILE__, __PRETTY_FUNCTION__);
	}

	if(mFileName->getWrappedValue().empty()) {
		logMessage("File logging is disabled", eBasic, __FILE__, __PRETTY_FUNCTION__);
	} else {
		logMessage(std::string("Setting file log level ") + mFileLevel->serialize(), eBasic, __FILE__, __PRETTY_FUNCTION__);
		logMessage(std::string("Logging to file '") + mFileName->serialize() + std::string("'"), eBasic, __FILE__, __PRETTY_FUNCTION__);
	}

	// output buffered messages
	for(std::list<Message>::const_iterator lIter = mBuffer.begin(); lIter != mBuffer.end(); ++lIter) {
		logMessage(lIter->mMessage, lIter->mLevel, lIter->mFile, lIter->mFunction);
	}
	mBuffer.clear();

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Logs the local date and time, as "Current date and time: 08:28:52 17 Dec 2026".
 *  \param inLevel Level of the message.
 *
 *  The time is formatted with std::strftime and the format "%X %d %b %Y", in the
 *  C locale unless the program changed it. Beagle::Evolver logs it at level
 *  basic at the start and the end of a run.
 */
void Logger::logCurrentTime(unsigned int inLevel)
{
	Beagle_StackTraceBeginM();
	std::string lMessage = std::string("Current date and time: ") + currentTimeString("%X %d %b %Y");
	logMessage(lMessage, inLevel, __FILE__, __PRETTY_FUNCTION__);
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Registers the logger's parameters and keeps handles on their values.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers `lg.console.level`, `lg.file.level`, `lg.file.name`,
 *  `lg.show.level`, `lg.show.file`, `lg.show.function`, `lg.show.time` and
 *  `lg.flush.interval`, with
 *  the types and defaults of the table in the class description.
 */
void Logger::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	Register::Description lDescription;

	lDescription = Register::Description("Console log level",
	                                     "UInt",
	                                     "2",
	                                     "Log level used for console output. Available levels are: (0) no log, (1) basic logs, (2) stats, (3) general informations, (4) details on operations, (5) trace of the algorithms, (6) verbose, (7) debug (enabled only in full debug mode).");
	mConsoleLevel = castHandleT<UInt>(ioSystem.getRegister().insertEntry("lg.console.level", new UInt(eStats), lDescription));

	lDescription = Register::Description("File log level",
	                                     "UInt",
	                                     "3",
	                                     "Log level used for file output. Available levels are: (0) no log, (1) basic logs, (2) stats, (3) general informations, (4) details on operations, (5) trace of the algorithms, (6) verbose, (7) debug (enabled only in full debug mode).");
	mFileLevel = castHandleT<UInt>(ioSystem.getRegister().insertEntry("lg.file.level", new UInt(eInfo), lDescription));

	lDescription = Register::Description("Log filename",
	                                     "String",
	                                     "'beagle.log'",
	                                     "Filename of the file log. An empty string means no output file.");
	mFileName = castHandleT<String>(ioSystem.getRegister().insertEntry("lg.file.name", new String("beagle.log"), lDescription));

	lDescription = Register::Description("Show level information in logs",
	                                     "Bool",
	                                     "0",
	                                     "Indicates whether log levels should be included in messages.");
	mShowLevel = castHandleT<Bool>(ioSystem.getRegister().insertEntry("lg.show.level", new Bool(false), lDescription));

	lDescription = Register::Description("Show source filename of messages in logs",
	                                     "Bool",
	                                     "0",
	                                     "Indicates whether source filename of messages should be included in messages.");
	mShowFile = castHandleT<Bool>(ioSystem.getRegister().insertEntry("lg.show.file", new Bool(false), lDescription));

	lDescription = Register::Description("Show function name information in logs",
	                                     "Bool",
	                                     "0",
	                                     "Indicates whether source function name of messages should be included in messages.");
	mShowFunction = castHandleT<Bool>(ioSystem.getRegister().insertEntry("lg.show.function", new Bool(false), lDescription));

	lDescription = Register::Description("Show message's time in logs",
	                                     "Bool",
	                                     "0",
	                                     "Indicates whether message's time should be included in messages.");
	mShowTime = castHandleT<Bool>(ioSystem.getRegister().insertEntry("lg.show.time", new Bool(false), lDescription));

	lDescription = Register::Description("Log flush interval",
	                                     "UInt",
	                                     "100",
	                                     "Shortest time in milliseconds between two flushes of a log device (console or file) after a message. Messages of level 1 (basic) or lower are always flushed, and so are the devices at the end of the logging and when an exception leaves the evolution. A message written less than this time after the last flush stays in the buffer until a later flush: a run killed without unwinding (SIGKILL, power loss) can lose those messages. 0 flushes after every message.");
	mFlushInterval = castHandleT<UInt>(ioSystem.getRegister().insertEntry("lg.flush.interval", new UInt(100), lDescription));

	Beagle_StackTraceEndM();
}
