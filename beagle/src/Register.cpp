/*
 *  Open Beagle v0.16.1
 *  Copyright (C) 2001 by Christian Gagné and Marc Parizeau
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
 *  \file    Register.cpp
 *  \brief   Source code of class Register.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 05, 2002
 *
 *  $Id: Register.cpp,v 1.9 2002/03/20 21:00:01 cgagne Exp cgagne $
 */

#include <cstdio>
#include <cstring>
#include <algorithm>
#include <fstream>

#include "beagle/Register.hpp"
#include "beagle/object_cast.hpp"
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
  if(getWrappedValue() == std::string("")) return;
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
    throw ValidationException(std::string("The parameter dump filename must be specified!"));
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
  mFileName(new FileName(*this, std::string(""))),
  mFileDumper(new FileDumper(*this, std::string("")))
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
  if(lIterDescrip != mDescriptions.end())
    throw ValidationException(std::string("The entry \"")+inTag+
                              std::string("\" is already described!"));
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
  if(lIterObj != end()) throw ValidationException(std::string("The entry \"")+inTag+
                                                  std::string("\" is already in the register!"));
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
  if(lIterObj == end()) throw ValidationException(std::string("The entry \"")+inTag+
                                                  std::string("\" is not registered!"));
  Object::Handle lObjHandle = lIterObj->second;
  Map::erase(lIterObj);
  std::map<std::string,Description>::iterator lIterDescrip = mDescriptions.find(inTag);
  if(lIterDescrip == mDescriptions.end()) throw ValidationException(
    std::string("No description for entry \"")+inTag+std::string("\"!"));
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
  if(lIterDescrip == mDescriptions.end()) throw ValidationException(
    std::string("No description for entry \"")+inTag+std::string("\"!"));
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
    std::string("Show program usage"),
    std::string(""),
    std::string(""),
    std::string("Show program EC-specific usage.")
  );
  addDescription(std::string("usage"), lUsageDescription);

  Description lHelpDescription(
    std::string("Show program help"),
    std::string(""),
    std::string(""),
    std::string("Show program EC-specific usage and detailed parameters descriptions.")
  );
  addDescription(std::string("help"), lHelpDescription);

  Description lFileNameDescription(
    std::string("Register file name"),
    std::string("String"),
    std::string("\"\""),
    std::string("Register file name, ignored when the value is \"\".")
  );
  addEntry(std::string("register.filename"), mFileName, lFileNameDescription);

  Description lFileDumperDescription(
    std::string("Register dumper file name"),
    std::string("String"),
    std::string("\"\""),
    std::string("The file name in which the register should be dump. ")+
    std::string("No dump done when the value is \"\".")
  );
  addEntry(std::string("register.dump"), mFileDumper, lFileDumperDescription);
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
    if(std::strcmp(lPrefix,"-EC") == 0) {
      char *lArg = eraseArg(i,ioArgc,ioArgv)+3;
      while(true) {
        std::string lTag(lArg);

        char *lDelimiter = std::strchr(lArg, '=');
        if(lDelimiter == NULL) {
          if(lTag == std::string("usage")) {
            showUsage(ioArgv, std::cout);
            std::exit(0);
          }
          else if(lTag == std::string("help")) {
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
        lTag = std::string(lArg);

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
          std::string lMessage =
            std::string("An exception of the type \"") +
            inException.getExceptionName() +
            std::string("\" had been thrown during the command-line parsing. ") +
            std::string("The reason is: ") +
            inException.getMessage();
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
  if(lIterObj == end()) throw ValidationException(
    std::string("The entry \"") + inTag + std::string("\" is not registered!"));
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
  if(lIterDescrip == mDescriptions.end()) throw ValidationException(
    std::string("The entry \"") + inTag + std::string("\" is not registered!"));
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
  std::string lFileName = std::string(ioArgv[0]) + std::string(".conf");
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
  ioIS.extractStartTag(std::string("Register"));
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute(std::string("size"), lSizeStr);
  if(!lSizePresent) throw Beagle_IOExceptionM(ioIS,"Size of map attribute is not present!");
  unsigned int lSizeUInt = str2uint(lSizeStr);

  for(size_type i=0; i<lSizeUInt; ++i) {
    std::string lEntryKey;
    ioIS.extractStartTag(std::string("Entry"));
    bool lKeyPresent = ioIS.extractAttribute(std::string("key"), lEntryKey);
    if(lKeyPresent == false) throw Beagle_IOExceptionM(ioIS, "No key given for actual entry!");
    if(find(lEntryKey) == end())
      throw Beagle_IOExceptionM(ioIS,std::string("Entry \"") + lEntryKey +
                                     std::string("\" doesn't exist in current map!"));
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
  if(lIFStream.good() == false)
    throw ValidationException(std::string("The filename \"") + inFileName +
                              std::string("\" doesn't refer to a valid parameter file!"));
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
    ioOs << std::string(46-lCountSize, ' ');
    ioOs << lIter->second.mBrief << std::endl;

    if(lIter->second.mType.empty() == false) {
      ioOs << "  <" << lIter->second.mType << ">";
      lCountSize = lIter->second.mType.size() + 3;
      Beagle_AssertM(lCountSize <= 46);
      ioOs << std::string(46-lCountSize, ' ');
      ioOs << "(default: " << lIter->second.mDefaultValue << ")" << std::endl;
    }
    std::string lDescription = lIter->second.mDescription;
    wrapString(lDescription, 74);
    lDescription = std::string("    ") + lDescription;
    for(unsigned int i=0; i<lDescription.size(); i++) {
      if(lDescription[i] == '\n') lDescription.insert(i+1, std::string("    "));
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
    ioOs << std::string(46-lCountSize, ' ');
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
  ioOS.insertStartTag(std::string("Register"));
  ioOS.insertAttribute(std::string("size"), uint2str(size()-1));

  for(const_iterator lIter = begin(); lIter != end(); ++lIter) {
    if(lIter->first != std::string("register.dump")) {
      ioOS.insertStartTag(std::string("Entry"));
      ioOS.insertAttribute(std::string("key"), lIter->first);
      lIter->second->write(ioOS);
      ioOS.insertEndTag();
    }
  }
  ioOS.insertEndTag();
}

