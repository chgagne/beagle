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
 *  \file    ReadParametersOp.hpp
 *  \brief   Definition of the class ReadParametersOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    February 12, 2002
 *
 *  $Id: ReadParametersOp.hpp,v 1.4 2002/03/18 19:54:45 cgagne Exp cgagne $
 */

#ifndef Beagle_ReadParametersOp_hpp
#define Beagle_ReadParametersOp_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Operator.hpp"


namespace Beagle {

/*!
 *  \brief Read evolution parameters operator class.
 */
class ReadParametersOp : public Operator {

public:

  // Nested standard Beagle Object types
  //! ReadParametersOp allocator type
  typedef AllocatorT<ReadParametersOp,Operator::Alloc>
          Alloc;
  //! ReadParametersOp handle type.
  typedef PointerT<ReadParametersOp,Operator::Handle>
          Handle;
  //! ReadParametersOp mixed bag type.
  typedef BagT<ReadParametersOp,Operator::MixedBag>
          MixedBag;
  //! ReadParametersOp uniform bag type.
  typedef UniformBagT<ReadParametersOp,Operator::UnifBag>
          UnifBag;

  explicit ReadParametersOp(std::string inName=std::string("ReadParametersOp"));
  virtual ~ReadParametersOp() { }   //!< \brief Destructor.

  virtual void initialize(System& ioSystem);
  virtual void operate(Deme& ioDeme, Context& ioContext);

private:
  UInt::Handle mReadingInterval;  //!< Parameters reading interval (in generation).

};

}

#endif // Beagle_ReadParametersOp_hpp
