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
 *  \file   beagle/IfThenElseOp.hpp
 *  \brief  Definition of the class IfThenElseOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.15 $
 *  $Date: 2003/04/16 20:17:57 $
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
 *  \class IfThenElseOp beagle/IfThenElseOp.hpp "beagle/IfThenElseOp.hpp"
 *  \brief If-then-else operator class.
 *  \ingroup ECF
 *  \ingroup Op
 */
class IfThenElseOp : public Operator {

public:

  //! IfThenElseOp allocator type
  typedef AllocatorT<IfThenElseOp,Operator::Alloc>
          Alloc;
  //! IfThenElseOp handle type.
  typedef PointerT<IfThenElseOp,Operator::Handle>
          Handle;
  //! IfThenElseOp bag type.
  typedef ContainerT<IfThenElseOp,Operator::Bag>
          Bag;

  explicit IfThenElseOp(std::string    inConditionTag="",
                        Object::Handle inConditionValue=NULL,
                        std::string    inName="IfThenElseOp");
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
