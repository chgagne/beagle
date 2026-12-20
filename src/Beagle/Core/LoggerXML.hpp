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
 *  \file   Beagle/Core/LoggerXML.hpp
 *  \brief  Definition of the class LoggerXML.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::LoggerXML, the logger that writes its messages as XML on the
 *  console and in the log file.
 */

#ifndef Beagle_Core_LoggerXML_hpp
#define Beagle_Core_LoggerXML_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Logger.hpp"

#include <mutex>


namespace Beagle
{

/*!
 *  \class LoggerXML Beagle/Core/LoggerXML.hpp "Beagle/Core/LoggerXML.hpp"
 *  \brief Logger that writes each device as an XML document, one `Log` element per message.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  LoggerXML is the logger of every Beagle::System unless the factory's `Logger`
 *  concept names another one. It implements the output of Beagle::Logger: the
 *  levels, the buffering before initialization and the register parameters are
 *  described there.
 *
 *  \par Output
 *  Each active device (the console when `lg.console.level` is not 0, the file
 *  when `lg.file.name` is not empty) receives one XML document, opened by init()
 *  and closed by terminate(). A text message is a `Log` element on one line; an
 *  object logged alone (see Beagle::Logger::Entry) is a `Log` element holding
 *  the object's own XML, indented. The attributes `level`, `file`, `function`
 *  and `time` (local time, "%X" format) are present only when `lg.show.level`,
 *  `lg.show.file`, `lg.show.function` and `lg.show.time` are set. With
 *  `lg.show.level` set, a log file starts and ends as:
 *  \code{.xml}
 *  <?xml version="1.0"?>
 *  <Beagle version="4.0.0">
 *    <Logger>
 *      <Log level="1">Open BEAGLE, version 4.0.0</Log>
 *      <Log level="1">Setting console log level 2</Log>
 *      ...
 *      <Log level="2">
 *        <Stats type="Stats" id="deme0" generation="0" popsize="100">
 *          ...
 *        </Stats>
 *      </Log>
 *      ...
 *      <Log level="1">End of (unsuccessful) evolution</Log>
 *    </Logger>
 *  </Beagle>
 *  \endcode
 *
 *  Each device's stream is flushed once per message, when the `Log` element is
 *  complete: a message is visible on the console and in the file when the call
 *  that logs it returns, even if the program aborts afterwards. Outside the
 *  messages (init(), terminate()) the streamers flush after each element, as
 *  Beagle::XML::Streamer does by default.
 *
 *  \par The log file
 *  init() renames an existing file of the same name to the name followed by `~`
 *  (removing an earlier backup first), then creates the file; a file that cannot
 *  be opened stops the initialization with an exception. A device turned on
 *  later in the run (a console level raised from 0, a file name given) gets its
 *  document, and the file is created, at its first message; turned off, its
 *  document stays open and is closed by terminate().
 *
 *  \par Threading and life cycle
 *  Beagle::System::initComponents() calls init() first among the components.
 *  Writes to the log file are serialized by #mFileMutex, a mutex of this
 *  logger: OpenMP threads of one system can log concurrently, and loggers of
 *  systems run in separate std::thread (Beagle::Coev, Beagle::Island) write
 *  their own files without waiting for each other. Writes to the console are
 *  serialized by the named OpenMP critical section `Beagle_Logger_Log_Console`,
 *  shared by every LoggerXML of the program since std::cout is shared; in a
 *  build without OpenMP the pragma is ignored and nothing serializes the console
 *  writes of loggers run in separate std::thread. A message must not be logged
 *  to a logger from inside the write() of an object that logger is writing:
 *  the locks are not recursive. The library never calls terminate() during a run: the destructor
 *  does, which closes the documents and the file when the system is destroyed.
 *  The logger cannot be copied.
 *
 *  \sa Beagle::Logger, Beagle::Logger::Entry, Beagle::XML::Streamer
 */
class LoggerXML : public Logger
{

public:

	//! LoggerXML allocator type.
	typedef AllocatorT<LoggerXML, Logger::Alloc> Alloc;
	//! LoggerXML handle type.
	typedef PointerT<LoggerXML, Logger::Handle> Handle;
	//! LoggerXML bag type.
	typedef ContainerT<LoggerXML, Logger::Bag> Bag;

	LoggerXML();
	virtual ~LoggerXML();

	virtual void init(System& ioSystem);
	virtual void logMessage(const std::string& inMessage,
	                        unsigned int       inLevel,
	                        const std::string& inFile,
	                        const std::string& inFunction);
	virtual void logObject(const Object&      inObject,
	                       unsigned int       inLevel,
	                       const std::string& inFile,
	                       const std::string& inFunction);
	virtual void terminate();

protected:

	std::ofstream         mStream;           //!< Log file, opened by init() or by the first message to the file.
	Beagle::XML::Streamer mStreamerConsole;  //!< XML streamer on std::cout.
	Beagle::XML::Streamer mStreamerFile;     //!< XML streamer on the log file, \c mStream.
	bool                  mConsoleOpen;      //!< True while the console document is open.
	bool                  mFileOpen;         //!< True while the log file and its document are open.
	bool                  mTerminated;       //!< True after terminate(): no document is opened until the next init().
	std::mutex            mFileMutex;        //!< Serializes the writes to the log file of this logger.

	void openConsoleDocument();
	void openFileDocument();

	friend class AllocatorT<LoggerXML, Logger::Alloc>;  // Necessary to instanciate allocators
	LoggerXML(const LoggerXML&);                       // Disable copy constructor
	void operator=(const LoggerXML&);                  // Disable copy operator
};

}

#endif // Beagle_Core_LoggerXML_hpp
