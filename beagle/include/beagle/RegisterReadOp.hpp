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
 *  \file   beagle/RegisterReadOp.hpp
 *  \brief  Definition of the class RegisterReadOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.12 $
 *  $Date: 2003/04/16 20:17:58 $
 */

#ifndef Beagle_RegisterReadOp_hpp
#define Beagle_RegisterReadOp_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Operator.hpp"
#include "beagle/UInt.hpp"


namespace Beagle {

/*!
 *  \class RegisterReadOp beagle/RegisterReadOp.hpp "beagle/RegisterReadOp.hpp"
 *  \brief Read evolution parameters operator class.
 *  \ingroup ECF
 *  \ingroup Op
 *  \ingroup Sys
 */
class RegisterReadOp : public Operator {

public:

  //! RegisterReadOp allocator type
  typedef AllocatorT<RegisterReadOp,Operator::Alloc>
          Alloc;
  //! RegisterReadOp handle type.
  typedef PointerT<RegisterReadOp,Operator::Handle>
          Handle;
  //! RegisterReadOp bag type.
  typedef ContainerT<RegisterReadOp,Operator::Bag>
          Bag;

  explicit RegisterReadOp(std::string inName="RegisterReadOp");
  virtual ~RegisterReadOp() { }

  virtual void initialize(System& ioSystem);
  virtual void operate(Deme& ioDeme, Context& ioContext);

private:
  UInt::Handle mReadingInterval;  //!< Parameters reading interval (in generation).

};

}

#endif // Beagle_RegisterReadOp_hpp
