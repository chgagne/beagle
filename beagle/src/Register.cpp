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
 *  \file   beagle/src/Register.cpp
 *  \brief  Source code of class Register.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.36 $
 *  $Date: 2003/04/30 18:28:42 $
 */

#include <cstdio>
#include <cstring>
#include <algorithm>
#include <fstream>

#include "beagle/Register.hpp"
#include "beagle/castObjectT.hpp"
#include "beagle/IsEqualMapPairPredicate.hpp"
#include "beagle/IsLessMapPairPredicate.hpp"
#include "beagle/IOException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"
#include "beagle/PipedInputStream.hpp"
#include "beagle/PipedOutputStream.hpp"
#include "beagle/ValidationException.hpp"
#include "beagle/System.hpp"
#include "beagle/Logger.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a new filename handler of a register.
 *  \param inSystem Reference to the associated system.
 *  \param inName File name value.
 */
Register::FileName::FileName(System& inSystem, std::string inName) :
  String(inName),
  mSystem(inSystem)
{ }


/*!
 *  \brief Read the file name and then read the parameters from it if necessary.
 *  \param ioIS Input stream to read the file name from.
 */
void Register::FileName::read(InputStream& ioIS)
{
  std::string lOldName = getWrappedValue();
  String::read(ioIS);
  if(getWrappedValue().empty()) return;
  if(getWrappedValue() == "") return;
  if(getWrappedValue() == lOldName) return;
  mSystem.getRegister().readParametersFile(getWrappedValue(), mSystem);
}


/*!
 *  \brief Construct a parameter file dumper of a register.
 *  \param inSystem Reference to the associated system.
 *  \param inName File name value.
 */
Register::FileDumper::FileDumper(System& inSystem, std::string inName) :
  String(inName),
  mSystem(inSystem)
{ }


/*!
 *  \brief Read the file name and then dump the parameters in it.
 *  \param ioIS Input stream to read the file name from.
 */
void Register::FileDumper::read(InputStream& ioIS)
{
  String::read(ioIS);
  if((getWrappedValue().empty() == true) || (getWrappedValue().size() == 0))
    throw ValidationException("The parameter dump filename must be specified!");
  std::ofstream lOFStream(getWrappedValue().c_str());
  std::cerr << "A typical parameter file named \"";
  std::cerr << getWrappedValue() << "\" is created." << std::endl << std::flush;                                                 
  PipedOutputStream lPipedOStream(lOFStream);
  mSystem.getRegister().write(lPipedOStream);
  lPipedOStream.close();
  lOFStream.close();
  std::cerr << "Exiting..." << std::endl << std::flush;  
  exit(0);
}


/*!
 *  \brief Default constructor of Register::Description.
 */
Register::Description::Description() :
  mBrief("[No brief]"),
  mType(""),
  mDefaultValue(""),
  mDescription("[No description]")
{ }


/*!
 *  \brief Construct a Register::Description instance.
 *  \param inBrief Brief desccription of the parameter.
 *  \param inType Type of the parameter contained.
 *  \param inDefaultValue Default value of the parameter.
 *  \param inDescription Long description of the parameter.
 */
Register::Description::Description(std::string inBrief,
                                   std::string inType,
                                   std::string inDefaultValue,
                                   std::string inDescription) :
  mBrief(inBrief),
  mType(inType),
  mDefaultValue(inDefaultValue),
  mDescription(inDescription)
{ }


/*!
 *  \brief Add a new description in the register.
 *  \param inTag Tag of the entry.
 *  \param inDescription Description of the entry.
 *  \throw ValidationException If the entry is already described.
 */
void  Register::addDescription(std::string inTag, const Description& inDescription)
{
  std::map<std::string, Description>::const_iterator lIterDescrip = mDescriptions.find(inTag);
  if(lIterDescrip != mDescriptions.end()) {
    std::string lMessage = "The entry \"";
    lMessage += inTag;
    lMessage += "\" is already described!";
    throw ValidationException(lMessage);
  }
  mDescriptions[inTag] = inDescription;
}


/*!
 *  \brief Add a new entry in the register.
 *  \param inTag Tag of the entry.
 *  \param inEntry Value of the entry.
 *  \param inDescription Description of the entry.
 *  \throw ValidationException If the entry is already in the register.
 */
void Register::addEntry(std::string inTag, Object::Handle inEntry,
                        const Register::Description& inDescription)
{
  const_iterator lIterObj = Map::find(inTag);
  if(lIterObj != end()) {
    std::string lMessage = "The entry \"";
    lMessage += inTag;
    lMessage += "\" is already in the register!";
    throw ValidationException(lMessage);
  }
  Map::operator[](inTag) = inEntry;
  addDescription(inTag,inDescription);
}


/*!
 *  \brief Add an operator to the register.
 *  \param inOperator Handle to the operator to add.
 *  \throw ValidationException If the operator is already in the register.
 */
void Register::addOperator(Operator::Handle inOperator)
{
  std::map<std::string,Operator::Handle>::const_iterator lIterOp =
    mOperatorMap.find(inOperator->getName());
  if(lIterOp != mOperatorMap.end()) {
    std::string lMessage = "The operator named \"";
    lMessage += inOperator->getName();
    lMessage += "\" is already registered!";
    throw ValidationException(lMessage);
  }
  mOperatorMap[inOperator->getName()] = inOperator;  
}


/*!
 *  \brief Delete an entry of the register.
 *  \param inTag Tag of the entry.
 *  \return Smart pointer to the deleted object.
 *  \throw ValidationException If the entry is not in the register.
 */
Object::Handle Register::deleteEntry(std::string inTag)
{
  iterator lIterObj = Map::find(inTag);
  if(lIterObj == end()) {
    std::string lMessage = "The entry \"";
    lMessage += inTag;
    lMessage += "\" is not registered!";
    throw ValidationException(lMessage);
  }
  Object::Handle lObjHandle = lIterObj->second;
  Map::erase(lIterObj);
  std::map<std::string,Description>::iterator lIterDescrip = mDescriptions.find(inTag);
  if(lIterDescrip == mDescriptions.end()) {
    std::string lMessage = "No description for entry \"";
    lMessage += inTag;
    lMessage += "\"!";
    throw ValidationException(lMessage);
  }
  mDescriptions.erase(lIterDescrip);
  return lObjHandle;
}


/*!
 *  \brief Delete a given operator from the register.
 *  \param inOpName Name of the operator to delete.
 *  \return An handle to the operator deleted from the register.
 *  \throw ValidationException If no operator with the name given is registered.
 */
Operator::Handle Register::deleteOperator(std::string inOpName)
{
  std::map<std::string,Operator::Handle>::iterator lIterOp = mOperatorMap.find(inOpName);
  if(lIterOp == mOperatorMap.end()) {
    std::string lMessage = "The operator named \"";
    lMessage += inOpName;
    lMessage += "\" is not registered!";
    throw ValidationException(lMessage);
  }
  Operator::Handle lOpTmp = lIterOp->second;
  mOperatorMap.erase(lIterOp);
  return lOpTmp; 
}
  

/*!
 *  \brief Get the description of the given entry.
 *  \param inTag Tag name of the entry.
 *  \throw ValidationException If the tag is not registred.
 */
const Register::Description& Register::getDescription(std::string inTag) const
{
  std::map<std::string,Description>::const_iterator lIterDescrip = mDescriptions.find(inTag);
  if(lIterDescrip == mDescriptions.end()) {
    std::string lMessage = "No description for entry \"";
    lMessage += inTag;
    lMessage += "\"!";
    throw ValidationException(lMessage);
  }
  return lIterDescrip->second;
}


/*!
 *  \brief Get a registered operator.
 *  \param inOpName The name of the operator registered.
 *  \return An handle to the registered operator
 *  \throw ValidationException If the named operator is not registered.
 */
Operator::Handle Register::getOperator(std::string inOpName) const
{
  std::map<std::string,Operator::Handle>::const_iterator lIterOp = mOperatorMap.find(inOpName);
  if(lIterOp == mOperatorMap.end()) {
    std::string lMessage = "No operator named \"";
    lMessage += inOpName;
    lMessage += "\" found in the register!";
    throw ValidationException(lMessage);
  }
  return lIterOp->second;
}


/*!
 *  \brief Erase an argument from the command-line.
 *  \param inN Index of the argument to remove.
 *  \param ioArgc Number of elements on the command-line.
 *  \param ioArgv Elements of the command-line.
 *  \return Removed element of the command-line.
 */
char* Register::eraseArg(int inN, int& ioArgc, char** ioArgv) const
{
  Beagle_BoundCheckAssertM(inN, 1, (ioArgc-1));
  char *lTemp = ioArgv[inN];
  for(int i=inN; i<ioArgc-1; i++) ioArgv[i] = ioArgv[i+1];
  ioArgv[ioArgc-1] = NULL;
  ioArgc--;
  return lTemp;
}


/*!
 *  \brief Initialize the register.
 *  \param ioSystem System used.
 */
void Register::initialize(System& ioSystem)
{
  Beagle_LogDetailedM(
    ioSystem.getLogger(),
    "register", "Beagle::Register",
    "Initializing the register"
  );
  
  Description lUsageDescription(
    "Print program usage",
    "",
    "",
    "Shows the Open BEAGLE specific command-line usage."
  );
  addDescription("usage", lUsageDescription);

  Description lHelpDescription(
    "Print detailed help",
    "",
    "",
    "Shows the Open BEAGLE specific command-line usage and detailed parameter descriptions."
  );
  addDescription("help", lHelpDescription);

  mFileName = new FileName(ioSystem, "");
  std::string lLongDescripFN = "The name of a configuration file containing ";
  lLongDescripFN += "parameter values. A typical configuration file can be created with ";
  lLongDescripFN += "parameter \"rg.dump.filename\".";
  Description lFileNameDescription(
    "Register filename",
    "String",
    "\"\"",
    lLongDescripFN
  );
  addEntry("rg.read.filename", mFileName, lFileNameDescription);

  mFileDumper = new FileDumper(ioSystem, "");
  std::string lLongDescripDump = "Filename used to dump the register. ";
  lLongDescripDump += "A register dump means that a configuration file is ";
  lLongDescripDump += "written with all existing parameters and their ";
  lLongDescripDump += "default values. No evolution is conducted on a register dump. ";
  lLongDescripDump += "An empty string means no dump.";
  Description lFileDumperDescription(
    "Register dump filename",
    "String",
    "\"\"",
    lLongDescripDump
  );
  addEntry("rg.dump.filename", mFileDumper, lFileDumperDescription);
}


/*!
 *  \brief Interpret the command-line to extract the appropriated arguments.
 *  \param ioSystem System to use to log messages.
 *  \param ioArgc Number of elements of the command-line.
 *  \param ioArgv Elements of the command-line.
 */
void Register::interpretArgs(System& ioSystem, int& ioArgc, char** ioArgv)
{
  if(ioSystem.getLogger().getLogLevel() >= Logger::eInfo) {
    std::string lCommandLine;
    for(int i=0; i<ioArgc; ++i) lCommandLine += std::string(" ") + ioArgv[i];
    Beagle_LogDetailedM(
      ioSystem.getLogger(),
      "register", "Beagle::Register",
      std::string("Command-line used is:")+lCommandLine
    );
  }
  for(int i=1; i<ioArgc; i++) {
    char lPrefix[4] = "???";
    strncpy(lPrefix, ioArgv[i], 3);
    std::string lPrefixStr = lPrefix;
    if((lPrefixStr == "-OB") || (lPrefixStr == "-EC")) {
      if(lPrefixStr == "-EC") {
        Beagle_LogBasicM(
          ioSystem.getLogger(),
          "register", "Beagle::Register",
          std::string("The prefix -EC for Open BEAGLE command-line directives is DEPRECATED, ")+
          std::string("please use the prefix -OB instead.")
        );
      }
      char *lArg = eraseArg(i--,ioArgc,ioArgv)+3;
      while(true) {
        std::string lTag(lArg);

        char *lDelimiter = strchr(lArg, '=');
        if(lDelimiter == NULL) {
          if(lTag == "usage") {
            showUsage(ioArgv, std::cerr);
            exit(0);
          }
          else if(lTag == "help") {
            showHelp(ioArgv, std::cerr);
            exit(0);
          }
          else {
            std::cerr << "Bad command-line format!" << std::endl;
            showUsage(ioArgv, std::cerr);
            exit(1);
          }
        }

        *lDelimiter = '\0';
        lTag = lArg;

        iterator lIterTag = Map::find(lTag);
        if(lIterTag == end()) {
          std::cerr << "Bad command-line format!" << std::endl
                    << "The parameter \"" << lTag << "\" is not registred." << std::endl;
          showUsage(ioArgv, std::cerr);
          exit(1);
        }

        char *lNext = strchr(lDelimiter+1,',');
        if(lNext!=NULL) *lNext = '\0';
        std::string lStringValue(lDelimiter+1);
        Beagle_LogDetailedM(
          ioSystem.getLogger(),
          "register", "Beagle::Register",
          std::string("Parameter tag \"")+lTag+std::string("\" with associated value \"")+
          lStringValue+"\" read on the command-line"
        );
        
        std::istringstream lISStream(lStringValue);
        PipedInputStream lPipedIStream(lISStream);
        try {
          lIterTag->second->read(lPipedIStream);
        } catch(Exception& inException) {
          std::string lMessage = "An exception of the type \"";
          lMessage += inException.getExceptionName();
          lMessage += "\" had been thrown during the command-line parsing. ";
          lMessage += "The reason is: ";
          lMessage += inException.getMessage();
          throw ValidationException(lMessage);
        }
        lPipedIStream.close();

        if(lNext != NULL) lArg = lNext+1;
        else break;
      }
    }
  }
}


/*!
 *  \brief To check whether a given operator is registered.
 *  \param inOpName NAme of the operator to check.
 *  \return True if the operator is registered, false if not.
 */
bool Register::isOperatorRegistered(std::string inOpName) const
{
  std::map<std::string, Operator::Handle>::const_iterator lIterOp = mOperatorMap.find(inOpName);
  if(lIterOp == mOperatorMap.end()) return false;
  return true;
}


/*!
 *  \brief To check whether a given tag-entry is registered.
 *  \param inTag Tag of the entry.
 *  \return True if an entry with the given tag is registred, false if not.
 */
bool Register::isRegistered(std::string inTag) const
{
  const_iterator lIterObj = Map::find(inTag);
  if(lIterObj == end()) return false;
  return true;
}


/*!
 *  \brief Modify the smart pointer of an entry in the register.
 *  \param inTag Tag of the entry.
 *  \param inNewEntry New entry that will replace to old one.
 *  \return Handle to the old entry.
 *  \throw ValidationException If the entry is not found in the register.
 */
Object::Handle Register::modifyEntry(std::string inTag, Object::Handle inNewEntry)
{
  iterator lIterObj = Map::find(inTag);
  if(lIterObj == end()) {
    std::string lMessage = "The entry \"";
    lMessage += inTag;
    lMessage += "\" is not registered!";
    throw ValidationException(lMessage);
  }
  Object::Handle lObjHandle = lIterObj->second;
  lIterObj->second = inNewEntry;
  return lObjHandle;
}


/*!
 *  \brief Modify the description of an entry in the register.
 *  \param inTag Tag of the entry.
 *  \param inNewDescription New description that will replace to old one.
 *  \return Old description.
 *  \throw ValidationException If the entry is not found in the register.
 */
Register::Description Register::modifyDescription(std::string inTag,
                                                  const Register::Description& inNewDescription)
{
  std::map<std::string,Description>::iterator lIterDescrip = mDescriptions.find(inTag);
  if(lIterDescrip == mDescriptions.end()) {
    std::string lMessage = "The entry \"";
    lMessage += inTag;
    lMessage += "\" is not registered!";
    throw ValidationException(lMessage);
  }
  Description lDescription = lIterDescrip->second;
  lIterDescrip->second = inNewDescription;
  return lDescription;
}


/*!
 *  \brief Read the parameters from the command-line and files.
 *  \param ioSystem System to use to log messages.
 *  \param ioArgc Number of arguments on the command-line.
 *  \param ioArgv Arguments of the command-line.
 *  \throw Exception If something bad occured ;).
 */
void Register::parseCommandLine(System& ioSystem, int& ioArgc, char** ioArgv)
{
  if(ioSystem.getLogger().getLogLevel() >= (unsigned int)Logger::eInfo) {
    std::string lCommandLine = ioArgv[0];
    for(int i=1; i<ioArgc; ++i) lCommandLine += std::string(" ") + ioArgv[i];
    Beagle_LogInfoM(
      ioSystem.getLogger(),
      "register", "Beagle::Register",
      std::string("Parsing command-line \"")+lCommandLine+std::string("\"")
    );
  }
  std::string lFileName = ioArgv[0];
  lFileName += ".conf";
  std::ifstream lDefaultParamIS(lFileName.c_str());
  bool lGoodFile = lDefaultParamIS.good();
  lDefaultParamIS.close();
  if(lGoodFile) {
    mFileName->setWrappedValue(lFileName); 
    readParametersFile(lFileName, ioSystem);
  }
  interpretArgs(ioSystem, ioArgc, ioArgv);
}


/*!
 *  \brief Read a register from a Beagle input stream.
 *  \param ioIS Input stream to read the register from.
 *  \throw Beagle::IOException If reading from the stream problems occured.
 */
void Register::read(InputStream& ioIS)
{
  ioIS.extractStartTag("Register");
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute("size", lSizeStr);
  if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size of map attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);

  for(size_type i=0; i<lSizeUInt; ++i) {
    std::string lEntryKey;
    ioIS.extractStartTag("Entry");
    bool lKeyPresent = ioIS.extractAttribute("key", lEntryKey);
    if(lKeyPresent == false) throw Beagle_IOExceptionM(ioIS, "No key given for actual entry!");
    if(find(lEntryKey) == end()) {
      std::string lMessage = "Entry \"";
      lMessage += lEntryKey;
      lMessage += "\" doesn't exist in current map!";
      throw Beagle_IOExceptionM(ioIS, lMessage);
    }
    (*this)[lEntryKey]->read(ioIS);
    ioIS.extractEndTag();
  }
  ioIS.extractEndTag();
}


/*!
 *  \brief Read parameters from a file.
 *  \param inFileName File name of the parameters to read.
 *  \param ioSystem Evolutionary system.
 */
void Register::readParametersFile(std::string inFileName, System& ioSystem)
{
  std::ifstream lIFStream(inFileName.c_str());
  if(lIFStream.good() == false) {
    std::string lMessage = "The filename \"";
    lMessage += inFileName;
    lMessage += "\" doesn't refer to a valid parameter file!";
    throw ValidationException(lMessage);
  }
  Beagle_LogInfoM(
    ioSystem.getLogger(),
    "register", "Beagle::Register",
    std::string("Reading parameter file named \"")+inFileName+"\""
  );
  PipedInputStream lPipedIStream(lIFStream);
  read(lPipedIStream);
  lPipedIStream.close();
  lIFStream.close();
  Beagle_LogObjectM(
    ioSystem.getLogger(),
    Logger::eDetailed,
    "register", "Beagle::Register",
    (*this)
  );
}


/*!
 *  \brief Display the program usage in the output stream.
 *  \param ioArgv Elements of the command-line.
 *  \param ioOs C++ output stream to write the usage into.
 */
void Register::showHelp(char** ioArgv, std::ostream& ioOs) const
{
  ioOs << "Open BEAGLE detailed help  (package: ";
  ioOs << BEAGLE_PACKAGE << ", version: " << BEAGLE_VERSION << ")" << std::endl << std::endl;
  ioOs << "usage: " << ioArgv[0] << " [-OBparameter=value] ..." << std::endl;
  ioOs << "       " << ioArgv[0] << " [-OBparam1=value1,param2=value2, ... ,paramN=valueN] ...";
  ioOs << std::endl << std::endl;

  ioOs << "Supported parameters:" << std::endl << std::endl;
  for(std::map<std::string,Description>::const_iterator lIter=mDescriptions.begin();
      lIter!=mDescriptions.end(); ++lIter) {
    ioOs << "  " << lIter->first;

    if(lIter->second.mType.empty() == false) {
      unsigned int lCountSize = lIter->first.size()+2;
      Beagle_AssertM(lCountSize <= 46);
      std::string lTmpStr1(46-lCountSize, ' ');
      ioOs << lTmpStr1;
      ioOs << "<" << lIter->second.mType << "> (def: ";
      ioOs << lIter->second.mDefaultValue << ")";
    }
    ioOs << std::endl;

    std::string lDescription = lIter->second.mDescription;
    wrapString(lDescription, 74);
    std::string lBlank("    ");
    lDescription = lBlank + lDescription;
    for(unsigned int i=0; i<lDescription.size(); i++) {
      if(lDescription[i] == '\n') lDescription.insert(i+1, "    ");
    }
    ioOs << lDescription << std::endl << std::endl;
  }
  ioOs << std::endl << std::flush;
}


/*!
 *  \brief Display the program help in the output stream.
 *  \param ioArgv Elements of the command-line.
 *  \param ioOs C++ output stream to write the usage into.
 */
void Register::showUsage(char** ioArgv, std::ostream& ioOs) const
{
  ioOs << "usage: " << ioArgv[0] << " [-OBparameter=value] ..." << std::endl;
  ioOs << "       " << ioArgv[0] << " [-OBparam1=value1,param2=value2, ... ,paramN=valueN] ...";
  ioOs << std::endl << std::endl;

  for(std::map<std::string,Description>::const_iterator lIter=mDescriptions.begin();
      lIter!=mDescriptions.end(); ++lIter) {
    ioOs << " -OB" << lIter->first;
    unsigned int lCountSize = lIter->first.size()+4;
    if(lIter->second.mType.empty() == false) {
      ioOs << "=<" << lIter->second.mType << ">";
      lCountSize += lIter->second.mType.size()+3;
    }
    Beagle_AssertM(lCountSize <= 46);
    std::string lTmpStr3(46-lCountSize, ' ');
    ioOs << lTmpStr3;
    ioOs << lIter->second.mBrief << std::endl;
  }
  ioOs << std::endl << std::flush;
}


/*!
 *  \brief Write a register into a Beagle output stream.
 *  \param ioOS Output stream to read the register to.
 *  \throw Beagle::IOException If writing into the stream problems occured.
 */
void Register::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag("Register");
  ioOS.insertAttribute("size", uint2str(size()-1));

  for(const_iterator lIter=begin(); lIter != end(); ++lIter) {
    if(lIter->first == "rg.dump.filename") continue;
    ioOS.insertStartTag("Entry");
    ioOS.insertAttribute("key", lIter->first);
    lIter->second->write(ioOS);
    ioOS.insertEndTag();
  }
  ioOS.insertEndTag();
}

