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
 *  \file    Register.hpp
 *  \brief   Definition of the class Register.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 04, 2002
 *
 *  $Id: Register.hpp,v 1.6 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_Register_hpp
#define Beagle_Register_hpp

#include <map>
#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Map.hpp"
#include "beagle/WrapperT.hpp"

namespace Beagle {

// Forward declaration
class System;


/*!
 *  \brief Register implementation, where all the parameters of the framework are centralized.
 */
class Register : public Map {

public:

  /*!
   *  \brief Register file name parameter.
   */
  class FileName : public String {
  public:
    // Nested standard Beagle Object types
    typedef AllocatorT<FileName,String::Alloc>    Alloc;    //!< Register::FileName allocator.
    typedef PointerT<FileName,String::Handle>     Handle;   //!< Register::FileName handle.
    typedef BagT<FileName,String::MixedBag>       MixedBag; //!< Register::FileName mixed bag.
    typedef UniformBagT<FileName,String::UnifBag> UnifBag;  //!< Register::FileName uniform bag.

    explicit FileName(Register& inRegister, std::string inName=std::string(""));
    virtual ~FileName() { } //!< Destructor

    virtual void read(InputStream& ioIS);

  protected:
    Register& mRegister;     //!< Reference to the associated register.

  };

  /*!
   *  \brief Register dumper class parameter.
   */
  class FileDumper : public String {
  public:
    // Nested standard Beagle Object types
    typedef AllocatorT<FileDumper,String::Alloc>    Alloc;    //!< Register::FileDumper allocator.
    typedef PointerT<FileDumper,String::Handle>     Handle;   //!< Register::FileDumper handle.
    typedef BagT<FileDumper,String::MixedBag>       MixedBag; //!< Register::FileDumper mixed bag.
    typedef UniformBagT<FileDumper,String::UnifBag> UnifBag;  //!< Register::FileDumper uniform bag.

    explicit FileDumper(Register& inRegister, std::string inName=std::string(""));
    virtual ~FileDumper() { } //!< Destructor

    virtual void read(InputStream& ioIS);

  protected:
    Register& mRegister;     //!< Reference to the associated register.

  };

  /*!
   *  \brief Parameter extensive description.
   */
  struct Description {
    std::string mBrief;        //!< Brief description of the parameter.
    std::string mType;         //!< Type of the parameter.
    std::string mDefaultValue; //!< Default value of the parameter.
    std::string mDescription;  //!< Long description of the parameter.

             Description();
    explicit Description(std::string inBrief, std::string inType,
                         std::string inDefaultValue, std::string inDescription);
  };

  // Nested standard Beagle Object types
  //! Register allocator type.
  typedef AllocatorT<Register,Map::Alloc>
          Alloc;
  //! Register handle type.
  typedef PointerT<Register,Map::Handle>
          Handle;
  //! Register mixed bag type.
  typedef BagT<Register,Map::MixedBag>
          MixedBag;
  //! Register uniform bag type.
  typedef UniformBagT<Register,Map::UnifBag>
          UnifBag;

           Register();
  virtual ~Register() { }  //!< \brief Destruct a register object.

  /*!
   *  \brief Get an entry of the register.
   *  \param inTag Tag of the parameter.
   *  \return Smart pointer to the entry. Return a NULL pointer if there is no entry
   *          associated with the tag.
   */
  inline Object::Handle operator[](std::string inTag)
  {
    iterator lIterObj = Map::find(inTag);
    if(lIterObj == end()) return Object::Handle(NULL);
    else return lIterObj->second;
  }

  /*!
   *  \brief Get an entry of the register.
   *  \param inTag Tag of the parameter.
   *  \return Constant smart pointer to the entry. Return a NULL pointer if there is no entry
   *          associated with the tag.
   */
  inline const Object::Handle operator[](std::string inTag) const
  {
    const_iterator lIterObj = Map::find(inTag);
    if(lIterObj == end()) return Object::Handle(NULL);
    else return lIterObj->second;
  }

  /*!
   *  \brief Get an entry of the register.
   *  \param inTag Tag of the parameter.
   *  \return Smart pointer to the entry. Return a NULL pointer if there is no entry
   *          associated with the tag.
   */
  inline Object::Handle operator[](const char* inTag)
  {
    iterator lIterObj = Map::find(std::string(inTag));
    if(lIterObj == end()) return Object::Handle(NULL);
    else return lIterObj->second;
  }

  /*!
   *  \brief Get an entry of the register.
   *  \param inTag Tag of the parameter.
   *  \return Constant smart pointer to the entry. Return a NULL pointer if there is no entry
   *          associated with the tag.
   */
  inline const Object::Handle operator[](const char* inTag) const
  {
    const_iterator lIterObj = Map::find(std::string(inTag));
    if(lIterObj == end()) return Object::Handle(NULL);
    else return lIterObj->second;
  }

  /*!
   *  \brief Get an entry of the register.
   *  \param inTag Tag of the parameter.
   *  \return Smart pointer to the entry. Return a NULL pointer if there is no entry
   *          associated with the tag.
   */
  inline Object::Handle getEntry(std::string inTag)
  {
    iterator lIterObj = Map::find(inTag);
    if(lIterObj == end()) return Object::Handle(NULL);
    else return lIterObj->second;
  }

  /*!
   *  \brief Get an entry of the register.
   *  \param inTag Tag of the parameter.
   *  \return Constant smart pointer to the entry. Return a NULL pointer if there is no entry
   *          associated with the tag.
   */
  inline const Object::Handle getEntry(std::string inTag) const
  {
    const_iterator lIterObj = Map::find(inTag);
    if(lIterObj == end()) return Object::Handle(NULL);
    else return lIterObj->second;
  }

  void               addEntry(std::string inTag,Object::Handle inEntry,
                              const Description& inDescription);
  Object::Handle     deleteEntry(std::string inTag);
  const Description& getDescription(std::string inTag) const;
  virtual void       initialize(System& ioSystem);
  bool               isRegistered(std::string inTag) const;
  Object::Handle     modifyEntry(std::string inTag, Object::Handle inNewEntry);
  Description        modifyDescription(std::string inTag, const Description& inDescription);
  virtual void       parseCommandLine(int& ioArgc, char** ioArgv);
  virtual void       read(InputStream& ioIS);
  virtual void       readParametersFile(std::string inFileName);
  virtual void       write(OutputStream& ioOS) const;

protected:
  void  addDescription(std::string inTag, const Description& inDescription);
  char* eraseArg(int inN, int& ioArgc, char** ioArgv) const;
  void  interpretArgs(int& ioArgc, char** ioArgv);
  void  showHelp(char** ioArgv, std::ostream& ioOs=std::cerr) const;
  void  showUsage(char** ioArgv, std::ostream& ioOs=std::cerr) const;

  std::map<std::string, Description>  mDescriptions;  //!< Parameters descriptions.
  FileName::Handle                    mFileName;      //!< Register file name.
  FileDumper::Handle                  mFileDumper;    //!< Register dumper file name.

};

}

#endif // Beagle_Register_hpp
