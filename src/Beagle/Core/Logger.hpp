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
 *  \file   Beagle/Core/Logger.hpp
 *  \brief  Definition of the class Logger.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Logger, the abstract message logger of a system, its log line
 *  Beagle::Logger::Entry with the `<<` operators that fill it, and the
 *  Beagle_Log*M macros through which the library and the programs log.
 */

#ifndef Beagle_Core_Logger_hpp
#define Beagle_Core_Logger_hpp

#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <list>
#include <sstream>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Component.hpp"
#include "Beagle/Core/UInt.hpp"
#include "Beagle/Core/String.hpp"
#include "Beagle/Core/Bool.hpp"


/*!
 *  \def Beagle_LogM
 *  \brief Logs a message at a level given as an argument.
 *  \param ioLogger Logger to log into (a Beagle::Logger, not a handle).
 *  \param inLevel Level of the message, a Beagle::Logger::LogLevel.
 *  \param inLog Message: one value, or several joined with `<<`.
 *  \ingroup Sys
 *
 *  Tests Beagle::Logger::isLogged() first: when no device shows \p inLevel, the
 *  macro does nothing more, and \p inLog is not evaluated (since 4.1.0; before,
 *  its operands were evaluated and the entry discarded them). Otherwise it
 *  builds a Beagle::Logger::Entry, streams the message into it with `<<` (so
 *  that \p inLog can chain several values, as in `"Size " << lSize`), and lets the
 *  entry write the line when it goes out of scope at the end of the macro's
 *  block. Before the logger is initialized the message is buffered; see
 *  Beagle::Logger. \p ioLogger and \p inLevel are evaluated once.
 */
#define Beagle_LogM(ioLogger, inLevel, inLog) \
	{ \
		Beagle::Logger&                lBeagleLogger = (ioLogger); \
		const Beagle::Logger::LogLevel lBeagleLevel = (inLevel); \
		if(lBeagleLogger.isLogged(lBeagleLevel)) { \
			Beagle::Logger::Entry lEntry(lBeagleLogger, lBeagleLevel, __FILE__, __PRETTY_FUNCTION__); \
			lEntry << inLog; \
		} \
	}

/*!
 *  \def Beagle_AddToLogBufferM
 *  \brief Logs a message through Beagle::Logger::addToBuffer(), with the current file and function.
 *  \param ioLogger Logger to log into (a Beagle::Logger, not a handle).
 *  \param inLevel Level of the message.
 *  \param inMessage Message, as one std::string (no `<<` chaining).
 *  \ingroup Sys
 *
 *  Before the logger is initialized, the message is added to the buffer; after,
 *  it is logged directly. Unlike the Beagle_Log*M macros, it builds no
 *  Logger::Entry, reads no level, and is compiled in every build; it is used on
 *  the paths that run while the system is being set up (parameter registration,
 *  command-line parsing, component initialization).
 */
#define Beagle_AddToLogBufferM(ioLogger, inLevel, inMessage) \
	{ \
		ioLogger.addToBuffer(inMessage, inLevel, __FILE__, __PRETTY_FUNCTION__); \
	}

/*!
 *  \def Beagle_LogBasicM
 *  \brief Logs a message at level Beagle::Logger::eBasic, shown when a device's level is 1 or more.
 *  \param ioLogger Logger to log into (a Beagle::Logger, not a handle).
 *  \param inLog Message: one value, or several joined with `<<`.
 *  \ingroup Sys
 *
 *  Works as Beagle_LogM at this level.
 */
#define Beagle_LogBasicM(ioLogger, inLog) \
	{ \
		Beagle::Logger& lBeagleLogger = (ioLogger); \
		if(lBeagleLogger.isLogged(Beagle::Logger::eBasic)) { \
			Beagle::Logger::Entry lEntry(lBeagleLogger, Beagle::Logger::eBasic, __FILE__, __PRETTY_FUNCTION__); \
			lEntry << inLog; \
		} \
	}

/*!
 *  \def Beagle_LogStatsM
 *  \brief Logs a message at level Beagle::Logger::eStats, shown when a device's level is 2 or more.
 *  \param ioLogger Logger to log into (a Beagle::Logger, not a handle).
 *  \param inLog Message: one value, or several joined with `<<`.
 *  \ingroup Sys
 *
 *  Works as Beagle_LogM at this level.
 */
#define Beagle_LogStatsM(ioLogger, inLog) \
	{ \
		Beagle::Logger& lBeagleLogger = (ioLogger); \
		if(lBeagleLogger.isLogged(Beagle::Logger::eStats)) { \
			Beagle::Logger::Entry lEntry(lBeagleLogger, Beagle::Logger::eStats, __FILE__, __PRETTY_FUNCTION__); \
			lEntry << inLog; \
		} \
	}

/*!
 *  \def Beagle_LogInfoM
 *  \brief Logs a message at level Beagle::Logger::eInfo, shown when a device's level is 3 or more.
 *  \param ioLogger Logger to log into (a Beagle::Logger, not a handle).
 *  \param inLog Message: one value, or several joined with `<<`.
 *  \ingroup Sys
 *
 *  Works as Beagle_LogM at this level.
 */
#define Beagle_LogInfoM(ioLogger, inLog) \
	{ \
		Beagle::Logger& lBeagleLogger = (ioLogger); \
		if(lBeagleLogger.isLogged(Beagle::Logger::eInfo)) { \
			Beagle::Logger::Entry lEntry(lBeagleLogger, Beagle::Logger::eInfo, __FILE__, __PRETTY_FUNCTION__); \
			lEntry << inLog; \
		} \
	}

/*!
 *  \def Beagle_LogDetailedM
 *  \brief Logs a message at level Beagle::Logger::eDetailed, shown when a device's level is 4 or more.
 *  \param ioLogger Logger to log into (a Beagle::Logger, not a handle).
 *  \param inLog Message: one value, or several joined with `<<`.
 *  \ingroup Sys
 *
 *  Works as Beagle_LogM at this level.
 */
#define Beagle_LogDetailedM(ioLogger, inLog) \
	{ \
		Beagle::Logger& lBeagleLogger = (ioLogger); \
		if(lBeagleLogger.isLogged(Beagle::Logger::eDetailed)) { \
			Beagle::Logger::Entry lEntry(lBeagleLogger, Beagle::Logger::eDetailed, __FILE__, __PRETTY_FUNCTION__); \
			lEntry << inLog; \
		} \
	}

/*!
 *  \def Beagle_LogTraceM
 *  \brief Logs a message at level Beagle::Logger::eTrace, shown when a device's level is 5 or more.
 *  \param ioLogger Logger to log into (a Beagle::Logger, not a handle).
 *  \param inLog Message: one value, or several joined with `<<`.
 *  \ingroup Sys
 *
 *  Works as Beagle_LogM at this level.
 */
#define Beagle_LogTraceM(ioLogger, inLog) \
	{ \
		Beagle::Logger& lBeagleLogger = (ioLogger); \
		if(lBeagleLogger.isLogged(Beagle::Logger::eTrace)) { \
			Beagle::Logger::Entry lEntry(lBeagleLogger, Beagle::Logger::eTrace, __FILE__, __PRETTY_FUNCTION__); \
			lEntry << inLog; \
		} \
	}

/*!
 *  \def Beagle_LogVerboseM
 *  \brief Logs a message at level Beagle::Logger::eVerbose (6); compiled out unless BEAGLE_NDEBUG is undefined.
 *  \param ioLogger Logger to log into (a Beagle::Logger, not a handle).
 *  \param inLog Message: one value, or several joined with `<<`.
 *  \ingroup Sys
 *
 *  `BEAGLE_NDEBUG` is defined for every build type but Debug, so in Release
 *  builds the macro expands to nothing and \p inLog is not evaluated. In a Debug
 *  build it works as Beagle_LogM at level eVerbose.
 */
#ifndef BEAGLE_NDEBUG
#define Beagle_LogVerboseM(ioLogger, inLog) \
	{ \
		Beagle::Logger& lBeagleLogger = (ioLogger); \
		if(lBeagleLogger.isLogged(Beagle::Logger::eVerbose)) { \
			Beagle::Logger::Entry lEntry(lBeagleLogger, Beagle::Logger::eVerbose, __FILE__, __PRETTY_FUNCTION__); \
			lEntry << inLog; \
		} \
	}
#else  // BEAGLE_NDEBUG
#define Beagle_LogVerboseM(ioLogger, inLog)
#endif // BEAGLE_NDEBUG

/*!
 *  \def Beagle_LogDebugM
 *  \brief Logs a message at level Beagle::Logger::eDebug (7); compiled only in Debug builds with BEAGLE_FULL_DEBUG.
 *  \param ioLogger Logger to log into (a Beagle::Logger, not a handle).
 *  \param inLog Message: one value, or several joined with `<<`.
 *  \ingroup Sys
 *
 *  The macro expands to nothing, and \p inLog is not evaluated, unless
 *  `BEAGLE_FULL_DEBUG` is defined (CMake option of the same name) and
 *  `BEAGLE_NDEBUG` is not (Debug build). Operators use it to trace each random
 *  draw and decision.
 */
#if defined(BEAGLE_FULL_DEBUG) && !defined(BEAGLE_NDEBUG)
#define Beagle_LogDebugM(ioLogger, inLog) \
	{ \
		Beagle::Logger& lBeagleLogger = (ioLogger); \
		if(lBeagleLogger.isLogged(Beagle::Logger::eDebug)) { \
			Beagle::Logger::Entry lEntry(lBeagleLogger, Beagle::Logger::eDebug, __FILE__, __PRETTY_FUNCTION__); \
			lEntry << inLog; \
		} \
	}
#else  // defined (BEAGLE_FULL_DEBUG) && ! defined (BEAGLE_NDEBUG)
#define Beagle_LogDebugM(ioLogger, inLog)
#endif // defined (BEAGLE_FULL_DEBUG) && ! defined (BEAGLE_NDEBUG)


namespace Beagle
{

// Forward declaration
class System;

/*!
 *  \class Logger Beagle/Core/Logger.hpp "Beagle/Core/Logger.hpp"
 *  \brief Abstract message logger of a system: two devices, a console and a file, each with its level.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  Every Beagle::System has one logger, the component named `Logger`
 *  (Beagle::System::getLogger()). The library and the programs log through the
 *  Beagle_Log*M macros, which give each message a level; the logger writes the
 *  message on the console (standard output) if the console level
 *  (`lg.console.level`) is at least the message's level, and in the log file if
 *  the file level (`lg.file.level`) is at least the message's level and a file
 *  name (`lg.file.name`) is set. Logger itself only holds the parameters and the
 *  buffer; a subclass writes the messages in a format. The one shipped is
 *  Beagle::LoggerXML, the default `Logger` concept of the factory; another
 *  logger is chosen by setting that concept, and Beagle::System replaces its
 *  initial LoggerXML by it before initialization, copying the buffer.
 *
 *  \par Levels
 *  A level includes all the lower ones: a device at level 3 shows the messages
 *  of levels 1, 2 and 3.
 *  | Level | Name | Macro | Content |
 *  |---|---|---|---|
 *  | 0 | eNothing | | Device off. |
 *  | 1 | eBasic | Beagle_LogBasicM | Version, seed, start and end of the run, warnings. |
 *  | 2 | eStats | Beagle_LogStatsM | Statistics of each generation (default console level). |
 *  | 3 | eInfo | Beagle_LogInfoM | Steps of the run: operator sets applied to each deme, termination, hall of fame (default file level). |
 *  | 4 | eDetailed | Beagle_LogDetailedM | Details of operations: deme sizes, parameter changes, components initialized. |
 *  | 5 | eTrace | Beagle_LogTraceM | Trace of the algorithms: each mating, each decimation. |
 *  | 6 | eVerbose | Beagle_LogVerboseM | Everything else; the macro is compiled in Debug builds only. |
 *  | 7 | eDebug | Beagle_LogDebugM | Each random draw and decision; compiled only with `BEAGLE_FULL_DEBUG` in a Debug build. |
 *
 *  \par Messages before initialization
 *  The levels are register parameters, known only once the configuration has
 *  been read, and the devices are opened by init(). Messages logged before
 *  (during parameter registration, command-line parsing or the reading of the
 *  configuration) go to a buffer: a Logger::Entry built before init() writes its
 *  text with addToBuffer() (an object is buffered in serialized form). init()
 *  then logs the buffered messages in order, through logMessage(), so that they
 *  are filtered by the levels read from the configuration. After init(),
 *  addToBuffer() logs directly.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `lg.console.level` | UInt | 2 | Level of the console device; 0 turns it off. |
 *  | `lg.file.level` | UInt | 3 | Level of the file device. |
 *  | `lg.file.name` | String | `beagle.log` | Name of the log file; an empty string turns the file device off. |
 *  | `lg.show.level` | Bool | 0 | Writes the level of each message. |
 *  | `lg.show.file` | Bool | 0 | Writes the source file that logged each message. |
 *  | `lg.show.function` | Bool | 0 | Writes the function that logged each message. |
 *  | `lg.show.time` | Bool | 0 | Writes the local time of each message. |
 *  | `lg.flush.interval` | UInt | 100 | Shortest time in milliseconds between two flushes of a device after a message; 0 flushes after every message (see Beagle::LoggerXML). |
 *  The logger keeps handles on these values: a level changed during the run
 *  (for example by Beagle::EC::RegisterReadOp) applies from the next message.
 *
 *  \par Writing a logger
 *  A subclass implements logMessage(), logObject() and terminate(). The log
 *  methods are called for any message that at least one device might show (and
 *  directly by logCurrentTime() and init()), so they filter each message against
 *  getConsoleLevel() and getFileLevel() per device; before the logger is
 *  initialized they should add the message to the buffer, as LoggerXML does. A
 *  subclass that needs more parameters overrides registerParams() and calls the
 *  base method first. Its init() opens the devices, then calls Logger::init(),
 *  which marks the logger initialized and flushes the buffer through
 *  logMessage().
 *
 *  \par Threading and life cycle
 *  Beagle::System::initComponents() initializes the logger first, before the
 *  randomizer and the other components. The buffer is not protected: messages
 *  are buffered only during setup, which is single-threaded. After init(),
 *  messages can come from several OpenMP threads; Beagle::LoggerXML serializes
 *  its writes per device (see its Threading section).
 *
 *  \sa Beagle::LoggerXML, Beagle::Logger::Entry, Beagle::System
 */
class Logger : public Component
{

public:

	/*!
	 *  \brief Log levels; a device at a level shows the messages of that level and all lower ones.
	 *
	 *  See the table in the class description.
	 */
	enum LogLevel
	{
		eNothing = 0,   //!< Nothing: as a device level, turns the device off.
		eBasic = 1,     //!< Essential information: version, seed, start and end, warnings.
		eStats = 2,     //!< eBasic    + statistics of each generation.
		eInfo = 3,      //!< eStats    + steps of the evolution.
		eDetailed = 4,  //!< eInfo     + details of operations.
		eTrace = 5,     //!< eDetailed + trace of algorithms.
		eVerbose = 6,   //!< eTrace    + details on everything (Beagle_LogVerboseM: Debug builds only).
		eDebug = 7      //!< eVerbose  + each draw and decision (Beagle_LogDebugM: BEAGLE_FULL_DEBUG Debug builds only).
	};

	// Forward declaration of class Logger::Entry
	class Entry;


	//! Logger allocator type.
	typedef AbstractAllocT<Logger, Component::Alloc> Alloc;
	//! Logger handle type.
	typedef PointerT<Logger, Component::Handle> Handle;
	//! Logger bag type.
	typedef ContainerT<Logger, Component::Bag> Bag;

	//! Constructs a logger named `Logger`; its parameters are set by registerParams().
	Logger(void) :
		Component("Logger")
	{ }
	//! Destructor.
	virtual ~Logger()
	{ }

	/*!
	 *  \brief Writes a text message on the devices whose level is at least \p inLevel.
	 *  \param inMessage Message text.
	 *  \param inLevel Level of the message.
	 *  \param inFile Source file that logged the message (`__FILE__`).
	 *  \param inFunction Function that logged the message (`__PRETTY_FUNCTION__`).
	 *
	 *  Implemented by the subclass, which chooses the format, filters by level and
	 *  buffers the message if the logger is not initialized yet (see the class
	 *  description).
	 */
	virtual void logMessage(const std::string& inMessage,
	                        unsigned int       inLevel,
	                        const std::string& inFile,
	                        const std::string& inFunction) = 0;

	/*!
	 *  \brief Writes an object on the devices whose level is at least \p inLevel.
	 *  \param inObject Object to log, written with its own write() method.
	 *  \param inLevel Level of the message.
	 *  \param inFile Source file that logged the object.
	 *  \param inFunction Function that logged the object.
	 *
	 *  Called when an object is the whole content of a log line (see
	 *  Logger::Entry). Implemented by the subclass, with the same duties as
	 *  logMessage().
	 */
	virtual void logObject(const Object&      inObject,
	                       unsigned int       inLevel,
	                       const std::string& inFile,
	                       const std::string& inFunction) = 0;

	/*!
	 *  \brief Ends the logging: completes the output and closes the devices.
	 *
	 *  Implemented by the subclass, for example to close the documents and the
	 *  file. The library does not call it during a run; Beagle::LoggerXML calls it
	 *  from its destructor, when the system is destroyed.
	 */
	virtual void terminate() = 0;

	/*!
	 *  \brief Writes out at once what the devices hold in their buffers.
	 *
	 *  A logger may keep messages in its buffers between flushes (see
	 *  `lg.flush.interval`); this writes them out whatever the interval.
	 *  Beagle::Evolver::evolve() calls it when an exception leaves the run, so
	 *  that the messages logged before the error reach the devices. It must not
	 *  throw. The default does nothing; Beagle::LoggerXML flushes its console and
	 *  its file.
	 */
	virtual void flush()
	{ }

	/*!
	 *  \brief Returns the console level, `lg.console.level`.
	 *  \return Level of the console device; valid only after registerParams().
	 */
	inline unsigned int getConsoleLevel() const
	{
		Beagle_StackTraceBeginM();
		return mConsoleLevel->getWrappedValue();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the flush interval, `lg.flush.interval`.
	 *  \return Shortest time in milliseconds between two flushes of a device
	 *    after a message, 0 for a flush after every message; valid only after
	 *    registerParams().
	 */
	inline unsigned int getFlushInterval() const
	{
		Beagle_StackTraceBeginM();
		return mFlushInterval->getWrappedValue();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the file level, `lg.file.level`.
	 *  \return Level of the file device; valid only after registerParams().
	 */
	inline unsigned int getFileLevel() const
	{
		Beagle_StackTraceBeginM();
		return mFileLevel->getWrappedValue();
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns whether a message of a level would be written or buffered.
	 *  \param inLevel Level of the message.
	 *  \return True if the logger is not initialized yet (the message is then
	 *    buffered, whatever its level), or if the console level or the file level
	 *    is at least \p inLevel; false if no device shows the level.
	 *
	 *  The Beagle_Log*M macros call it before they build a Logger::Entry, so that
	 *  a message no device shows costs one test: neither the entry nor the
	 *  message's operands are evaluated. It reads the current levels, so a level
	 *  changed during the run (on the command line, by a configuration file or by
	 *  Beagle::EC::RegisterReadOp) applies to the next message. It is the
	 *  negation of the skipping condition of Logger::Entry.
	 */
	inline bool isLogged(unsigned int inLevel) const
	{
		Beagle_StackTraceBeginM();
		if(isInitialized() == false) return true;
		return (mConsoleLevel->getWrappedValue() >= inLevel) || (mFileLevel->getWrappedValue() >= inLevel);
		Beagle_StackTraceEndM();
	}

	void         addToBuffer(std::string  inMessage,
	                         unsigned int inLevel,
	                         std::string  inFile,
	                         std::string  inFunction);
	void         copyBuffer(const Logger& inLogger);
	void         logCurrentTime(unsigned int inLevel);
	virtual void init(System& ioSystem);
	virtual void registerParams(System& ioSystem);

protected:

	/*!
	 *  \brief A message kept in the buffer until the logger is initialized.
	 */
	struct Message
	{
		std::string  mMessage;   //!< Message text (an object is kept serialized).
		unsigned int mLevel;     //!< Level of the message.
		std::string  mFile;      //!< Source file that logged the message.
		std::string  mFunction;  //!< Function that logged the message.

		/*!
		 *  \brief Constructs a buffered message.
		 *  \param inMessage Message text.
		 *  \param inLevel Level of the message.
		 *  \param inFile Source file that logged the message.
		 *  \param inFunction Function that logged the message.
		 */
		Message(const std::string& inMessage,
		        unsigned int       inLevel,
		        const std::string& inFile,
		        const std::string& inFunction) :
			mMessage(inMessage),
			mLevel(inLevel),
			mFile(inFile),
			mFunction(inFunction)
		{ }
	};

	UInt::Handle       mConsoleLevel;     //!< Console level, `lg.console.level`.
	UInt::Handle       mFileLevel;        //!< File level, `lg.file.level`.
	String::Handle     mFileName;         //!< Log file name, `lg.file.name`; empty for no file.
	Bool::Handle       mShowLevel;        //!< Whether messages show their level, `lg.show.level`.
	Bool::Handle       mShowFile;         //!< Whether messages show their source file, `lg.show.file`.
	Bool::Handle       mShowFunction;     //!< Whether messages show their function, `lg.show.function`.
	Bool::Handle       mShowTime;         //!< Whether messages show their time, `lg.show.time`.
	UInt::Handle       mFlushInterval;    //!< Shortest time in milliseconds between two flushes after a message, `lg.flush.interval`.
	std::list<Message> mBuffer;           //!< Messages logged before init(), in order.
};

}


// Forward declarations
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, bool inValue);
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, short inValue);
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, unsigned short inValue);
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, int inValue);
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, unsigned int inValue);
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, long inValue);
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, unsigned long inValue);
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, float inValue);
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, double inValue);
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, const char* inValue);
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, std::string inValue);
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, const Beagle::Object& inObject);


namespace Beagle
{

/*!
 *  \brief One log line: a string stream that sends its content to the logger when it is destroyed.
 *  \ingroup Sys
 *
 *  The Beagle_Log*M macros build an Entry in a block of their own, stream the
 *  message into it with the `<<` operators declared in this file, and let it go
 *  out of scope, which writes the line:
 *  \code
 *  {
 *    Beagle::Logger::Entry lEntry(ioLogger, Beagle::Logger::eInfo, __FILE__, __PRETTY_FUNCTION__);
 *    lEntry << "Deme size " << lSize;
 *  }  // ~Entry() calls ioLogger.logMessage("Deme size 100", eInfo, ...)
 *  \endcode
 *
 *  \par Skipping
 *  When the logger is initialized and neither device shows the entry's level,
 *  the entry is marked to skip: the `<<` operators return at once, without
 *  formatting their argument (an object is not serialized), and the destructor
 *  writes nothing; the expressions streamed into it are still evaluated. The
 *  Beagle_Log*M macros test the same condition with Beagle::Logger::isLogged()
 *  before they build the entry, so their message is not evaluated at all; the
 *  skipping matters for entries built directly. Before initialization nothing is
 *  skipped, since the levels are not known yet.
 *
 *  \par Text and objects
 *  An entry is either a text line or one object. When an object is streamed into
 *  an empty entry, the entry only remembers it; if nothing else follows, the
 *  destructor calls Beagle::Logger::logObject(), and the object is written as
 *  XML with its own write() method (a `Stats` or an individual, for example).
 *  When text follows the object, the object is first serialized into the text,
 *  and the line is written with logMessage(); so is a second object. An object
 *  streamed after some text is serialized into the text at once. The object is referred to, not copied:
 *  it must outlive the entry, which the macros ensure.
 *
 *  \par Before initialization
 *  The destructor adds the line, or the serialized object, to the logger's
 *  buffer with Beagle::Logger::addToBuffer(); Logger::init() emits it later,
 *  filtered by level.
 *
 *  \par Errors
 *  The destructor does not throw: if the logger throws (a failing device, a full
 *  disk), the destructor writes one line to std::cerr and the program goes on.
 */
class Logger::Entry : public std::ostringstream
{

public:

	/*!
	 *  \brief Starts a log line.
	 *  \param inLogger Logger that receives the line; it must outlive the entry.
	 *  \param inLevel Level of the line.
	 *  \param inFile Source file that logs the line.
	 *  \param inFunction Function that logs the line.
	 *
	 *  Decides at once whether the line is skipped: it is when \p inLogger is
	 *  initialized and both its console and file levels are below \p inLevel.
	 */
	Entry(Logger& inLogger, Logger::LogLevel inLevel, std::string inFile, std::string inFunction) :
		mLogger(inLogger),
		mLevel(inLevel),
		mFile(inFile),
		mFunction(inFunction),
		mObject(NULL),
		mSkip(inLogger.isInitialized() &&
		      (inLogger.getConsoleLevel() < inLevel) && (inLogger.getFileLevel() < inLevel))
	{ }

	/*!
	 *  \brief Writes the line to the logger, unless it is skipped.
	 *
	 *  Before the logger is initialized, adds the text (or the serialized object)
	 *  to the buffer. After, calls Beagle::Logger::logObject() if the entry holds
	 *  only an object, Beagle::Logger::logMessage() otherwise. A destructor is
	 *  noexcept: a failure of the logging call (a full disk, a failing sink) is
	 *  reported with one line on std::cerr instead of terminating the program.
	 */
	~Entry()
	{
		if(mSkip) return;
		try {
			if(mLogger.isInitialized() == false) {
				mLogger.addToBuffer((mObject == NULL) ? str() : mObject->serialize(), mLevel, mFile, mFunction);
				return;
			}
			if(mObject == NULL)
				mLogger.logMessage(str(), mLevel, mFile, mFunction);
			else
				mLogger.logObject(*mObject, mLevel, mFile, mFunction);
		} catch(const std::exception& inException) {
			reportFailure(inException.what());
		} catch(...) {
			reportFailure("unknown exception");
		}
	}

	friend Beagle::Logger::Entry& ::operator<<(Beagle::Logger::Entry& ioEntry, bool inValue);
	friend Beagle::Logger::Entry& ::operator<<(Beagle::Logger::Entry& ioEntry, short inValue);
	friend Beagle::Logger::Entry& ::operator<<(Beagle::Logger::Entry& ioEntry, unsigned short inValue);
	friend Beagle::Logger::Entry& ::operator<<(Beagle::Logger::Entry& ioEntry, int inValue);
	friend Beagle::Logger::Entry& ::operator<<(Beagle::Logger::Entry& ioEntry, unsigned int inValue);
	friend Beagle::Logger::Entry& ::operator<<(Beagle::Logger::Entry& ioEntry, long inValue);
	friend Beagle::Logger::Entry& ::operator<<(Beagle::Logger::Entry& ioEntry, unsigned long inValue);
	friend Beagle::Logger::Entry& ::operator<<(Beagle::Logger::Entry& ioEntry, float inValue);
	friend Beagle::Logger::Entry& ::operator<<(Beagle::Logger::Entry& ioEntry, double inValue);
	friend Beagle::Logger::Entry& ::operator<<(Beagle::Logger::Entry& ioEntry, const char* inValue);
	friend Beagle::Logger::Entry& ::operator<<(Beagle::Logger::Entry& ioEntry, std::string inValue);
	friend Beagle::Logger::Entry& ::operator<<(Beagle::Logger::Entry& ioEntry, const Beagle::Object& inObject);

private:

	//! Write one line on std::cerr about a failed log write; never throws.
	static void reportFailure(const char* inWhat) noexcept
	{
		try {
			std::cerr << "Open BEAGLE: a log message could not be written: " << inWhat << std::endl;
		} catch(...) { }
	}

	Logger&               mLogger;    //!< Logger that receives the line.
	Logger::LogLevel      mLevel;     //!< Level of the line.
	std::string           mFile;      //!< Source file that logs the line.
	std::string           mFunction;  //!< Function that logs the line.
	Beagle::Object const* mObject;    //!< Object streamed into the empty entry and not yet serialized, or NULL.
	bool                  mSkip;      //!< True if no device shows the line: nothing is formatted or written.
};

}


/*!
 *  \brief Appends a bool to the log line.
 *  \param ioEntry Log line.
 *  \param inValue Value appended, formatted as by std::ostream.
 *  \return \p ioEntry, so that insertions can be chained.
 *
 *  Does nothing if the line is skipped. If the line holds only an object so far,
 *  the object is first serialized into the text (see Beagle::Logger::Entry).
 */
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, bool inValue)
{
	Beagle_StackTraceBeginM();
	if(ioEntry.mSkip) return ioEntry;
	std::ostringstream& lOSS = ioEntry;
	if(ioEntry.mObject != NULL) {
		lOSS << ioEntry.mObject->serialize();
		ioEntry.mObject = NULL;
	}
	lOSS << inValue;
	return ioEntry;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends a short to the log line.
 *  \param ioEntry Log line.
 *  \param inValue Value appended, formatted as by std::ostream.
 *  \return \p ioEntry, so that insertions can be chained.
 *
 *  Does nothing if the line is skipped. If the line holds only an object so far,
 *  the object is first serialized into the text (see Beagle::Logger::Entry).
 */
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, short inValue)
{
	Beagle_StackTraceBeginM();
	if(ioEntry.mSkip) return ioEntry;
	std::ostringstream& lOSS = ioEntry;
	if(ioEntry.mObject != NULL) {
		lOSS << ioEntry.mObject->serialize();
		ioEntry.mObject = NULL;
	}
	lOSS << inValue;
	return ioEntry;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends an unsigned short to the log line.
 *  \param ioEntry Log line.
 *  \param inValue Value appended, formatted as by std::ostream.
 *  \return \p ioEntry, so that insertions can be chained.
 *
 *  Does nothing if the line is skipped. If the line holds only an object so far,
 *  the object is first serialized into the text (see Beagle::Logger::Entry).
 */
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, unsigned short inValue)
{
	Beagle_StackTraceBeginM();
	if(ioEntry.mSkip) return ioEntry;
	std::ostringstream& lOSS = ioEntry;
	if(ioEntry.mObject != NULL) {
		lOSS << ioEntry.mObject->serialize();
		ioEntry.mObject = NULL;
	}
	lOSS << inValue;
	return ioEntry;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends an int to the log line.
 *  \param ioEntry Log line.
 *  \param inValue Value appended, formatted as by std::ostream.
 *  \return \p ioEntry, so that insertions can be chained.
 *
 *  Does nothing if the line is skipped. If the line holds only an object so far,
 *  the object is first serialized into the text (see Beagle::Logger::Entry).
 */
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, int inValue)
{
	Beagle_StackTraceBeginM();
	if(ioEntry.mSkip) return ioEntry;
	std::ostringstream& lOSS = ioEntry;
	if(ioEntry.mObject != NULL) {
		lOSS << ioEntry.mObject->serialize();
		ioEntry.mObject = NULL;
	}
	lOSS << inValue;
	return ioEntry;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends an unsigned int to the log line.
 *  \param ioEntry Log line.
 *  \param inValue Value appended, formatted as by std::ostream.
 *  \return \p ioEntry, so that insertions can be chained.
 *
 *  Does nothing if the line is skipped. If the line holds only an object so far,
 *  the object is first serialized into the text (see Beagle::Logger::Entry).
 */
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, unsigned int inValue)
{
	Beagle_StackTraceBeginM();
	if(ioEntry.mSkip) return ioEntry;
	std::ostringstream& lOSS = ioEntry;
	if(ioEntry.mObject != NULL) {
		lOSS << ioEntry.mObject->serialize();
		ioEntry.mObject = NULL;
	}
	lOSS << inValue;
	return ioEntry;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends a long to the log line.
 *  \param ioEntry Log line.
 *  \param inValue Value appended, formatted as by std::ostream.
 *  \return \p ioEntry, so that insertions can be chained.
 *
 *  Does nothing if the line is skipped. If the line holds only an object so far,
 *  the object is first serialized into the text (see Beagle::Logger::Entry).
 */
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, long inValue)
{
	Beagle_StackTraceBeginM();
	if(ioEntry.mSkip) return ioEntry;
	std::ostringstream& lOSS = ioEntry;
	if(ioEntry.mObject != NULL) {
		lOSS << ioEntry.mObject->serialize();
		ioEntry.mObject = NULL;
	}
	lOSS << inValue;
	return ioEntry;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends an unsigned long to the log line.
 *  \param ioEntry Log line.
 *  \param inValue Value appended, formatted as by std::ostream.
 *  \return \p ioEntry, so that insertions can be chained.
 *
 *  Does nothing if the line is skipped. If the line holds only an object so far,
 *  the object is first serialized into the text (see Beagle::Logger::Entry).
 */
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, unsigned long inValue)
{
	Beagle_StackTraceBeginM();
	if(ioEntry.mSkip) return ioEntry;
	std::ostringstream& lOSS = ioEntry;
	if(ioEntry.mObject != NULL) {
		lOSS << ioEntry.mObject->serialize();
		ioEntry.mObject = NULL;
	}
	lOSS << inValue;
	return ioEntry;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends a float to the log line.
 *  \param ioEntry Log line.
 *  \param inValue Value appended, formatted as by std::ostream.
 *  \return \p ioEntry, so that insertions can be chained.
 *
 *  Does nothing if the line is skipped. If the line holds only an object so far,
 *  the object is first serialized into the text (see Beagle::Logger::Entry).
 */
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, float inValue)
{
	Beagle_StackTraceBeginM();
	if(ioEntry.mSkip) return ioEntry;
	std::ostringstream& lOSS = ioEntry;
	if(ioEntry.mObject != NULL) {
		lOSS << ioEntry.mObject->serialize();
		ioEntry.mObject = NULL;
	}
	lOSS << inValue;
	return ioEntry;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends a double to the log line.
 *  \param ioEntry Log line.
 *  \param inValue Value appended, formatted as by std::ostream.
 *  \return \p ioEntry, so that insertions can be chained.
 *
 *  Does nothing if the line is skipped. If the line holds only an object so far,
 *  the object is first serialized into the text (see Beagle::Logger::Entry).
 */
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, double inValue)
{
	Beagle_StackTraceBeginM();
	if(ioEntry.mSkip) return ioEntry;
	std::ostringstream& lOSS = ioEntry;
	if(ioEntry.mObject != NULL) {
		lOSS << ioEntry.mObject->serialize();
		ioEntry.mObject = NULL;
	}
	lOSS << inValue;
	return ioEntry;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends a C string to the log line.
 *  \param ioEntry Log line.
 *  \param inValue Value appended, formatted as by std::ostream.
 *  \return \p ioEntry, so that insertions can be chained.
 *
 *  Does nothing if the line is skipped. If the line holds only an object so far,
 *  the object is first serialized into the text (see Beagle::Logger::Entry).
 */
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, const char* inValue)
{
	Beagle_StackTraceBeginM();
	if(ioEntry.mSkip) return ioEntry;
	std::ostringstream& lOSS = ioEntry;
	if(ioEntry.mObject != NULL) {
		lOSS << ioEntry.mObject->serialize();
		ioEntry.mObject = NULL;
	}
	lOSS << inValue;
	return ioEntry;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends a std::string to the log line.
 *  \param ioEntry Log line.
 *  \param inValue Value appended, formatted as by std::ostream.
 *  \return \p ioEntry, so that insertions can be chained.
 *
 *  Does nothing if the line is skipped. If the line holds only an object so far,
 *  the object is first serialized into the text (see Beagle::Logger::Entry).
 */
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, std::string inValue)
{
	Beagle_StackTraceBeginM();
	if(ioEntry.mSkip) return ioEntry;
	std::ostringstream& lOSS = ioEntry;
	if(ioEntry.mObject != NULL) {
		lOSS << ioEntry.mObject->serialize();
		ioEntry.mObject = NULL;
	}
	lOSS << inValue;
	return ioEntry;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends a Beagle::Object to the log line.
 *  \param ioEntry Log line.
 *  \param inObject Object to log; it must outlive the line.
 *  \return \p ioEntry, so that insertions can be chained.
 *
 *  Does nothing if the line is skipped. If the line's text is empty, the entry
 *  remembers the object, to be logged as XML by Beagle::Logger::logObject() if
 *  nothing else follows; otherwise the object's serialize() text is appended. A
 *  second object streamed into a line that holds only an object turns the line
 *  into text: both objects are serialized into it, in order.
 */
inline Beagle::Logger::Entry& operator<<(Beagle::Logger::Entry& ioEntry, const Beagle::Object& inObject)
{
	Beagle_StackTraceBeginM();
	if(ioEntry.mSkip) return ioEntry;
	if(ioEntry.str().empty() && (ioEntry.mObject == NULL))
		ioEntry.mObject = &inObject;
	else {
		std::ostringstream& lOSS = ioEntry;
		if(ioEntry.mObject != NULL) {
			lOSS << ioEntry.mObject->serialize();
			ioEntry.mObject = NULL;
		}
		lOSS << inObject.serialize();
	}
	return ioEntry;
	Beagle_StackTraceEndM();
}


#endif // Beagle_Core_Logger_hpp
