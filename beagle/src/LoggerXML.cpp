/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2003 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 */

/*!
 *  \file   beagle/src/LoggerXML.cpp
 *  \brief  Implementation of class LoggerXML.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.8 $
 *  $Date: 2003/04/29 19:26:51 $
 */
   
#include <iomanip>
#include <fstream>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/LoggerXML.hpp"
#include "beagle/System.hpp"
#include "beagle/Register.hpp" 
#include "beagle/PipedOutputStream.hpp"

using namespace Beagle;

/*!
 *  \brief Construct a new LoggerXML.
 */
LoggerXML::LoggerXML() :
  mActualFileName(""),
  mLogOutStream(NULL)
{ }


/*!
 *  \brief Copy construct a logger.
 *  \param inLoggerXML Logger to copy.
 */
LoggerXML::LoggerXML(const LoggerXML& inLoggerXML) :
  Logger(inLoggerXML),
  mLogFileName(inLoggerXML.mLogFileName),
  mConsoleEnabled(inLoggerXML.mConsoleEnabled),
  mShowLevel(inLoggerXML.mShowLevel),
  mShowType(inLoggerXML.mShowType),
  mShowClass(inLoggerXML.mShowClass),
  mActualFileName(inLoggerXML.mActualFileName),
  mLogOutStream(NULL)
{
  if(inLoggerXML.mLogOutStream) {
    if((mLogFileName != NULL) && (mLogFileName->getWrappedValue().empty() == false)) {
      mLogOutStream = new std::ofstream(mLogFileName->getWrappedValue().c_str());
    }
  }
}


/*!
 *  \brief Destruct a LoggerXML.
 */
LoggerXML::~LoggerXML()
{
  if(mLogOutStream) {
    mLogOutStream->close();
    delete mLogOutStream;
    mLogOutStream = NULL;
  }
}


/*!
 *  \brief Copy operator.
 *  \param inLoggerXML Logger to copy into actual logger.
 *  \return Reference to the actual logger.
 */
LoggerXML& LoggerXML::operator=(const LoggerXML& inLoggerXML)
{
  if(this == &inLoggerXML) return *this;
  Logger::operator=(inLoggerXML);
  mLogFileName    = inLoggerXML.mLogFileName;
  mConsoleEnabled = inLoggerXML.mConsoleEnabled;
  mShowLevel      = inLoggerXML.mShowLevel;
  mShowType       = inLoggerXML.mShowType;
  mShowClass      = inLoggerXML.mShowClass;
  mActualFileName = inLoggerXML.mActualFileName;
  if(mLogOutStream) {
    mLogOutStream->close();
    delete mLogOutStream;
    mLogOutStream = NULL;
  }
  if((mLogFileName != false) && (mLogFileName->getWrappedValue().empty() == false)) {
    mLogOutStream = new std::ofstream(mLogFileName->getWrappedValue().c_str());
  }
  return *this;
}


/*!
 *  \brief Initialize logger by registering its parameters.
 *  \param ioSystem Reference to the system to use for initialization.
 */
void LoggerXML::initialize(System& ioSystem)
{
  Logger::initialize(ioSystem);

  if(ioSystem.getRegister().isRegistered("lg.file.name")) {
    mLogFileName = castHandleT<String>(ioSystem.getRegister().getEntry("lg.file.name"));
  } else {
    mLogFileName = new String("beagle.log");
    std::string lLongDescrip("Filename in which messages are outputed. ");
    lLongDescrip += "\"\" means no output is done to a file.";
    Register::Description lDescription(
      "Log filename",
      "String",
      "\"beagle.log\"",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("lg.file.name", mLogFileName, lDescription);
  }

  if(ioSystem.getRegister().isRegistered("lg.console.enabled")) {
    mConsoleEnabled = castHandleT<Bool>(ioSystem.getRegister().getEntry("lg.console.enabled"));
  } else {
    mConsoleEnabled = new Bool(true);
    std::string lLongDescrip("Flag whether logging is done to the console (STDOUT).");
    Register::Description lDescription(
      "Console logging switch",
      "Bool",
      "1",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("lg.console.enabled", mConsoleEnabled, lDescription);
  }
  
  if(ioSystem.getRegister().isRegistered("lg.show.level")) {
    mShowLevel = castHandleT<Bool>(ioSystem.getRegister().getEntry("lg.show.level"));
  } else {
    mShowLevel = new Bool(false);
    std::string lLongDescrip("Flag whether logging level in outputed in the logs.");
    Register::Description lDescription(
      "Show level in logs",
      "Bool",
      "0",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("lg.show.level", mShowLevel, lDescription);
  }

  if(ioSystem.getRegister().isRegistered("lg.show.type")) {
    mShowType = castHandleT<Bool>(ioSystem.getRegister().getEntry("lg.show.type"));
  } else {
    mShowType = new Bool(false);
    std::string lLongDescrip("Flag whether message type is outputed in the logs.");
    Register::Description lDescription(
      "Show message type in logs",
      "Bool",
      "0",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("lg.show.type", mShowType, lDescription);
  }

  if(ioSystem.getRegister().isRegistered("lg.show.class")) {
    mShowClass = castHandleT<Bool>(ioSystem.getRegister().getEntry("lg.show.class"));
  } else {
    mShowClass = new Bool(false);
    std::string lLongDescrip("Flag whether class name is outputed in the logs.");
    Register::Description lDescription(
      "Show class name in logs",
      "Bool",
      "0",
      lLongDescrip
    );
    ioSystem.getRegister().addEntry("lg.show.class", mShowClass, lDescription);
  }
}


/*!
 *  \brief Write message to the output device.
 *  \param inLevel Log level of the message
 *  \param inType Type of the message to log.
 *  \param inClass Class associated to the message.
 *  \param inMessage Message to log in the output device.
 */
void LoggerXML::outputMessage(unsigned int inLevel,
                              std::string inType,
                              std::string inClass,
                              std::string inMessage)
{
  if(mActualFileName != mLogFileName->getWrappedValue()) {
    mActualFileName = mLogFileName->getWrappedValue();
    if(mLogOutStream) {
      mLogOutStream->close();
      delete mLogOutStream;
    }
    mLogOutStream = NULL;
    if(mLogFileName->getWrappedValue().empty() == false) {
      mLogOutStream = new std::ofstream(mLogFileName->getWrappedValue().c_str());
    }
  }

  if(mLogOutStream) {
    PipedOutputStream lPipedOS(*mLogOutStream);
    lPipedOS.insertStartTag("Log");
    if(mShowLevel->getWrappedValue()) lPipedOS.insertAttribute("level", uint2str(inLevel));
    if(mShowType->getWrappedValue())  lPipedOS.insertAttribute("type",  inType);
    if(mShowClass->getWrappedValue()) lPipedOS.insertAttribute("class", inClass);
    lPipedOS << inMessage;
    lPipedOS.insertEndTag();
    lPipedOS.close();
  }

  if(mConsoleEnabled->getWrappedValue()) {
    PipedOutputStream lPipedConsole(std::cout);
    lPipedConsole.insertStartTag("Log");
    if(mShowLevel->getWrappedValue()) lPipedConsole.insertAttribute("level", uint2str(inLevel));
    if(mShowType->getWrappedValue())  lPipedConsole.insertAttribute("type",  inType);
    if(mShowClass->getWrappedValue()) lPipedConsole.insertAttribute("class", inClass);
    lPipedConsole << inMessage;
    lPipedConsole.insertEndTag();
    lPipedConsole.close();
  }
}


/*!
 *  \brief Write Beagle object to the output device.
 *  \param inLevel Log level of the message
 *  \param inType Type of the message to log.
 *  \param inClass Class associated to the message.
 *  \param inObject Beagle object to log in the output device.
 */
void LoggerXML::outputObject(unsigned int inLevel,
                             std::string inType,
                             std::string inClass,
                             const Object& inObject)
{
  if(mActualFileName != mLogFileName->getWrappedValue()) {
    mActualFileName = mLogFileName->getWrappedValue();
    if(mLogOutStream) {
      mLogOutStream->close();
      delete mLogOutStream;
    }
    mLogOutStream = NULL;
    if(mLogFileName->getWrappedValue().empty() == false) {
      mLogOutStream = new std::ofstream(mLogFileName->getWrappedValue().c_str());
    }
  }

  if(mLogOutStream) {
    PipedOutputStream lPipedOS(*mLogOutStream);
    lPipedOS.insertStartTag("Log");
    if(mShowLevel->getWrappedValue()) lPipedOS.insertAttribute("level", uint2str(inLevel));
    if(mShowType->getWrappedValue())  lPipedOS.insertAttribute("type",  inType);
    if(mShowClass->getWrappedValue()) lPipedOS.insertAttribute("class", inClass);
    lPipedOS << inObject;
    lPipedOS.insertEndTag();
    lPipedOS.close();
  }

  if(mConsoleEnabled->getWrappedValue()) {
    PipedOutputStream lPipedConsole(std::cout);
    lPipedConsole.insertStartTag("Log");
    if(mShowLevel->getWrappedValue()) lPipedConsole.insertAttribute("level", uint2str(inLevel));
    if(mShowType->getWrappedValue())  lPipedConsole.insertAttribute("type",  inType);
    if(mShowClass->getWrappedValue()) lPipedConsole.insertAttribute("class", inClass);
    lPipedConsole << inObject;
    lPipedConsole.insertEndTag();
    lPipedConsole.close();
  }
}

