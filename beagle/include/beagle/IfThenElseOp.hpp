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
 *  \file    beagle/IfThenElseOp.hpp
 *  \brief   Definition of the class IfThenElseOp.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.7 $
 *  $Date: 2002/06/12 16:47:58 $
 */

#ifndef Beagle_IfThenElseOp_hpp
#define Beagle_IfThenElseOp_hpp

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Operator.hpp"


namespace Beagle {

/*!
 *  \brief If-then-else operator class.
 */
class IfThenElseOp : public Operator {

public:

  // Nested standard Beagle Object types
  //! IfThenElseOp allocator type
  typedef AllocatorT<IfThenElseOp,Operator::Alloc>
          Alloc;
  //! IfThenElseOp handle type.
  typedef PointerT<IfThenElseOp,Operator::Handle>
          Handle;
  //! IfThenElseOp bag type.
  typedef ContainerT<IfThenElseOp,Operator::Bag>
          Bag;

  explicit IfThenElseOp(std::string    inConditionTag=std::string(""),
                        Object::Handle inConditionValue=NULL,
                        std::string    inName=std::string("IfThenElseOp"));
  virtual ~IfThenElseOp() { }

  virtual void initialize(System& ioSystem);
          void insertPositiveOp(Operator::Handle inOperator);
          void insertNegativeOp(Operator::Handle inOperator);
  virtual void operate(Deme& ioDeme, Context& ioContext);

private:
  Operator::Bag  mPositiveOpSet;   //!< Operator set to execute when the condition is true.
  Operator::Bag  mNegativeOpSet;   //!< Operator set to execute when the condition is false.
  std::string    mConditionTag;    //!< Parameter tag to test.
  Object::Handle mConditionValue;  //!< Parameter value for a positive condition.

};

}

#endif // Beagle_IfThenElseOp_hpp
