/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagne and Marc Parizeau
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
 *  $Revision: 1.9 $
 *  $Date: 2002/07/17 21:05:42 $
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

using namespace Beagle;


/*!
 *  \brief Construct a new filename handler of a register.
 *  \param inRegister Reference to the associated register.
 *  \param inName File name value.
 */
Register::FileName::FileName(Register& inRegister, std::string inName) :
  String(inName),
  mRegister(inRegister)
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
  mRegister.readParametersFile(getWrappedValue());
}


/*!
 *  \brief Construct a parameter file dumper of a register.
 *  \param inRegister Reference to the associated register.
 *  \param inName File name value.
 */
Register::FileDumper::FileDumper(Register& inRegister, std::string inName) :
  String(inName),
  mRegister(inRegister)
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
  PipedOutputStream lPipedOStream(lOFStream);
  mRegister.write(lPipedOStream);
  lPipedOStream.close();
  lOFStream.close();
  std::cout << "A typical configuration file named \"" << getWrappedValue()
            << "\" has been created." << std::endl
            << "Exiting..." << std::endl;
  std::exit(0);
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
 *  \brief Construct an empty register.
 */
Register::Register() :
  mFileName(new FileName(*this, "")),
  mFileDumper(new FileDumper(*this, ""))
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
  else return lIterDescrip->second;
}


/*!
 *  \brief Erase an argument from the command-line.
 *  \param inN Index of the argument to remove.
 *  \param ioArgc Number of elements on the command-line.
 *  \param ioArgv Elements of the comamnd-line.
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
  Description lUsageDescription(
    "Show program usage",
    "",
    "",
    "Show program EC-specific usage."
  );
  addDescription("usage", lUsageDescription);

  Description lHelpDescription(
    "Show program help",
    "",
    "",
    "Show program EC-specific usage and detailed parameters descriptions."
  );
  addDescription("help", lHelpDescription);

  Description lFileNameDescription(
    "Register file name",
    "String",
    "\"\"",
    "Register file name, ignored when the value is \"\"."
  );
  addEntry("register.filename", mFileName, lFileNameDescription);

  std::string lLongDescrip = "The file name in which the register should be dump. ";
  lLongDescrip += "No dump done when the value is \"\".";
  Description lFileDumperDescription(
    "Register dumper file name",
    "String",
    "\"\"",
    lLongDescrip
  );
  addEntry("register.dump", mFileDumper, lFileDumperDescription);
}


/*!
 *  \brief Interpret the command-line to extract the appropriated arguments.
 *  \param ioArgc Number of elements of the command-line.
 *  \param ioArgv Elements of the command-line.
 */
void Register::interpretArgs(int& ioArgc, char** ioArgv)
{
  for(int i=1; i<ioArgc; i++) {
    char lPrefix[4] = "???";
    std::strncpy(lPrefix, ioArgv[i], 3);
    std::string lPrefixStr = lPrefix;
    if(lPrefixStr == "-EC") {
      char *lArg = eraseArg(i,ioArgc,ioArgv)+3;
      while(true) {
        std::string lTag(lArg);

        char *lDelimiter = std::strchr(lArg, '=');
        if(lDelimiter == NULL) {
          if(lTag == "usage") {
            showUsage(ioArgv, std::cout);
            std::exit(0);
          }
          else if(lTag == "help") {
            showHelp(ioArgv, std::cout);
            std::exit(0);
          }
          else {
            std::cerr << "Bad command-line format!" << std::endl;
            showUsage(ioArgv, std::cerr);
            std::exit(1);
          }
        }

        *lDelimiter = '\0';
        lTag = lArg;

        iterator lIterTag = Map::find(lTag);
        if(lIterTag == end()) {
          std::cerr << "Bad command-line format!" << std::endl
                    << "The parameter \"" << lTag << "\" is not registred." << std::endl;
          showUsage(ioArgv, std::cerr);
          std::exit(1);
        }

        char *lNext = std::strchr(lDelimiter+1,',');
        if(lNext!=NULL) *lNext = '\0';
        std::string lStringValue(lDelimiter+1);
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
 *  \param ioSystem Reference to the system of the evolution.
 *  \param ioArgc Number of arguments on the command-line.
 *  \param ioArgv Arguments of the command-line.
 *  \throw Exception If something bad occured ;).
 */
void Register::parseCommandLine(int& ioArgc, char** ioArgv)
{
  std::string lFileName = ioArgv[0];
  lFileName += ".conf";
  std::ifstream lDefaultParamIS(lFileName.c_str());
  bool lGoodFile = lDefaultParamIS.good();
  lDefaultParamIS.close();
  if(lGoodFile) {
    mFileName->setWrappedValue(lFileName);
    readParametersFile(lFileName);
  }
  interpretArgs(ioArgc, ioArgv);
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
 */
void Register::readParametersFile(std::string inFileName)
{
  std::ifstream lIFStream(inFileName.c_str());
  if(lIFStream.good() == false) {
    std::string lMessage = "The filename \"";
    lMessage += inFileName;
    lMessage += "\" doesn't refer to a valid parameter file!";
    throw ValidationException(lMessage);
  }
  PipedInputStream lPipedIStream(lIFStream);
  read(lPipedIStream);
  lPipedIStream.close();
  lIFStream.close();
}


/*!
 *  \brief Display the program usage in the output stream.
 *  \param ioArgv Elements of the command-line.
 *  \param ioOs C++ output stream to write the usage into.
 */
void Register::showHelp(char** ioArgv, std::ostream& ioOs) const
{
  ioOs << "usage: " << ioArgv[0] << " [-ECparameter=value] ..." << std::endl
       << "       " << ioArgv[0] << " [-ECparam1=value1,param2=value2, ... ,paramN=valueN] ..."
       << std::endl << std::endl;

  ioOs << "Supported parameters:" << std::endl;
  for(std::map<std::string,Description>::const_iterator lIter=mDescriptions.begin();
      lIter!=mDescriptions.end(); ++lIter) {
    ioOs << "  " << lIter->first;
    unsigned int lCountSize = lIter->first.size() + 2;
    Beagle_AssertM(lCountSize <= 46);
    std::string lTmpStr1(46-lCountSize, ' ');
    ioOs << lTmpStr1;
    ioOs << lIter->second.mBrief << std::endl;

    if(lIter->second.mType.empty() == false) {
      ioOs << "  <" << lIter->second.mType << ">";
      lCountSize = lIter->second.mType.size() + 3;
      Beagle_AssertM(lCountSize <= 46);
      std::string lTmpStr2(46-lCountSize, ' ');
      ioOs << lTmpStr2;
      ioOs << "(default: " << lIter->second.mDefaultValue << ")" << std::endl;
    }
    std::string lDescription = lIter->second.mDescription;
    wrapString(lDescription, 74);
    std::string lBlank("    ");
    lDescription = lBlank + lDescription;
    for(unsigned int i=0; i<lDescription.size(); i++) {
      if(lDescription[i] == '\n') lDescription.insert(i+1, "    ");
    }
    ioOs << lDescription << std::endl;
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
  ioOs << "usage: " << ioArgv[0] << " [-ECparameter=value] ..." << std::endl
       << "       " << ioArgv[0] << " [-ECparam1=value1,param2=value2, ... ,paramN=valueN] ..."
       << std::endl << std::endl;

  for(std::map<std::string,Description>::const_iterator lIter=mDescriptions.begin();
      lIter!=mDescriptions.end(); ++lIter) {
    ioOs << " -EC" << lIter->first;
    unsigned int lCountSize = lIter->first.size() + 4;
    if(lIter->second.mType.empty() == false) {
      ioOs << "=<" << lIter->second.mType << ">";
      lCountSize += lIter->second.mType.size() + 3;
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

  for(const_iterator lIter = begin(); lIter != end(); ++lIter) {
    if(lIter->first != "register.dump") {
      ioOS.insertStartTag("Entry");
      ioOS.insertAttribute("key", lIter->first);
      lIter->second->write(ioOS);
      ioOS.insertEndTag();
    }
  }
  ioOS.insertEndTag();
}

