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
 *  \file    beagle/GP/Log.hpp
 *  \brief   Definition of the templated class GP::Log.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.3 $
 *  $Date: 2002/06/13 04:06:59 $
 */

#ifndef Beagle_GP_Log_hpp
#define Beagle_GP_Log_hpp

#include <string>

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Double.hpp"
#include "beagle/GP/Primitive.hpp"
#include "beagle/GP/PrimitiveInline.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/GP/Datum.hpp"


namespace Beagle {
namespace GP {

/*!
 *  \brief GP neperian logarithm primitive class.
 */
class Log : public Primitive {

public:

  // Standard Beagle Object member types
  //! GP::Log allocator type.
  typedef AllocatorT<Log,Primitive::Alloc>
          Alloc;
  //! GP::Log handle type.
  typedef PointerT<Log,Primitive::Handle>
          Handle;
  //! GP::Log bag type.
  typedef ContainerT<Log,Primitive::Bag>
          Bag;

  explicit Log(std::string inName=std::string("LOG"));
  virtual ~Log() { }

  virtual std::string getArgType(unsigned int inN) const;
  virtual std::string getReturnType() const;
  virtual void        execute(GP::Datum& outDatum, GP::Context& ioContext);

};

}
}


#endif // Beagle_GP_Log_hpp
