/*
 *  Open Beagle
 *  Copyright (C) 2001-2002 by Christian Gagné and Marc Parizeau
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
 *  \file    beagle/Map.hpp
 *  \brief   Definition of class Map.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.4 $
 *  $Date: 2002/06/12 16:48:00 $
 */

#ifndef Beagle_Map_hpp
#define Beagle_Map_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/Container.hpp"
#include "beagle/ContainerT.hpp"

#if Beagle_UseSGISTL == 1
#include <hash_map>
#else  // Beagle_UseSGISTL == 1
#include <map>
#endif // Beagle_UseSGISTL == 1


namespace Beagle {


#if Beagle_UseSGISTL == 1

/*!
 *  \brief Hash function for std::string.
 */
class HashString : public std::hash<const char*> {
public:

  HashString() { }

  /*!
   * \brief  std::string Hash function, implemented as call to std::hash<const char*> function.
   * \param  inString String to hash.
   * \return Hashed value.
   */
  inline size_t operator()(const std::string& inString) const
  {
    return std::hash<const char*>::operator()(inString.c_str());
  }
};

#endif // Beagle_UseSGISTL == 1


/*!
 *  The Beagle::Map inherits from std::map<const char*,Object::Handle>, if the
 *  Beagle_UseSGISTL preprocessing flag is define to 0, or from
 *  std::hash_map<const char*,Object::Handle>, if the flag is defined to 1.
 *
 *  \brief Associative container using a const char* as key accessors to the
 *          Object::Handle instances.
 */
class Map : public Object,
#if Beagle_UseSGISTL == 1
            public std::hash_map<std::string,Object::Handle,HashString> {
#else  // Beagle_UseSGISTL == 1
            public std::map<std::string,Object::Handle> {
#endif // Beagle_UseSGISTL == 1

public:

  // Nested standard Beagle Object types
  //! Map allocator type.
  typedef AllocatorT<Map,Object::Alloc>
          Alloc;
  //! Map handle type.
  typedef PointerT<Map,Object::Handle>
          Handle;
  //! Map bag type.
  typedef ContainerT<Map,Object::Bag>
          Bag;

           Map() { }
  virtual ~Map() { }

  virtual bool isEqual(const Object& inRightObj) const;
  virtual bool isLess(const Object& inRightObj) const;
  virtual void read(InputStream& ioIS);
  virtual void write(OutputStream& ioOS) const;

};

}

#endif // Beagle_Map_hpp

