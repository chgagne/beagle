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
 *  \file   Beagle/Core/LoggerXML.cpp
 *  \brief  Source code of the class LoggerXML.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <cstddef>
#include <ctime>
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

}

/*!
 *  \brief Constructs an XML logger; nothing is written before init().
 */
LoggerXML::LoggerXML() :
	mStreamerConsole(std::cout),
	mStreamerFile(mStream)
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
	mStreamerFile(mStream)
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
 *  If `lg.console.level` is not 0, writes the XML declaration and opens the
 *  `Beagle` (with the `version` attribute) and `Logger` elements on std::cout.
 *  If `lg.file.name` is not empty, renames an existing file of that name to the
 *  name followed by `~`, after removing any earlier such backup, creates the file
 *  and opens the same elements in it. Logger::init() then logs the settings and
 *  the buffered messages.
 */
void LoggerXML::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	if(mConsoleLevel->getWrappedValue() != Logger::eNothing) {
		mStreamerConsole.insertHeader();
		mStreamerConsole.openTag("Beagle");
		mStreamerConsole.insertAttribute("version", BEAGLE_VERSION);
		mStreamerConsole.openTag("Logger");
	}

	if(!mFileName->getWrappedValue().empty()) {
		// remove previous backup
		std::string lFilenameBak = mFileName->getWrappedValue() + "~";
		std::remove(lFilenameBak.c_str());
		std::rename(mFileName->getWrappedValue().c_str(), lFilenameBak.c_str());
		// open log file
		mStream.open(mFileName->getWrappedValue().c_str());
		if(!mStream.good())
			throw Beagle_RunTimeExceptionM(std::string("Cannot open log file ") + mFileName->getWrappedValue());
		mStreamerFile.insertHeader();
		mStreamerFile.openTag("Beagle");
		mStreamerFile.insertAttribute("version", BEAGLE_VERSION);
		mStreamerFile.openTag("Logger");
	}

	Logger::init(ioSystem);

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
 *  Before init(), the message is added to the buffer instead (see Beagle::Logger).
 *  The file device is used only when `lg.file.name` is not empty. Each device is
 *  written inside its own OpenMP critical section.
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
#pragma omp critical(Beagle_Logger_Log_File)
		{
			mStreamerFile.openTag("Log", false);
			if(mShowLevel->getWrappedValue()) mStreamerFile.insertAttribute("level", uint2str(inLevel));
			if(mShowFile->getWrappedValue()) mStreamerFile.insertAttribute("file", inFile);
			if(mShowFunction->getWrappedValue()) mStreamerFile.insertAttribute("function", inFunction);
			if(mShowTime->getWrappedValue()) mStreamerFile.insertAttribute("time", currentTimeString("%X"));
			mStreamerFile.insertStringContent(inMessage, false);
			mStreamerFile.closeTag();
		}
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
 *  and is logged later by logMessage(). Otherwise the same filtering and
 *  attributes as logMessage().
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
#pragma omp critical(Beagle_Logger_Log_File)
		{
			mStreamerFile.openTag("Log", true);
			if(mShowLevel->getWrappedValue()) mStreamerFile.insertAttribute("level", uint2str(inLevel));
			if(mShowFile->getWrappedValue()) mStreamerFile.insertAttribute("file", inFile);
			if(mShowFunction->getWrappedValue()) mStreamerFile.insertAttribute("function", inFunction);
			if(mShowTime->getWrappedValue()) mStreamerFile.insertAttribute("time", currentTimeString("%X"));
			inObject.write(mStreamerFile, true);
			mStreamerFile.closeTag();
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Closes the open elements of each active device's document and the log file.
 *
 *  Does nothing if the logger was never initialized. The devices closed are
 *  those active by the current values of `lg.console.level` and `lg.file.name`.
 *  The logger stays marked initialized; a second call (the destructor after an
 *  explicit call) finds no open element left to close.
 */
void LoggerXML::terminate()
{
	Beagle_StackTraceBeginM();

	if(isInitialized()) {
		if((mConsoleLevel != NULL) && (mConsoleLevel->getWrappedValue() != 0)) {
			mStreamerConsole.closeAll();
		}

		if((mFileName != NULL) && (mFileName->getWrappedValue().empty() == false)) {
			mStreamerFile.closeAll();
			mStream.close();
		}
	}
	Beagle_StackTraceEndM();
}
