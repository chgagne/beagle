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
 *  \file   beagle/src/IfThenElseOp.cpp
 *  \brief  Source code of class IfThenElseOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.13 $
 *  $Date: 2003/03/19 21:21:54 $
 */

#include "beagle/IfThenElseOp.hpp"
#include "beagle/System.hpp"
#include "beagle/Register.hpp"
#include "beagle/Context.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a if-then-else operator.
 *  \param inConditionTag Tag in the register of the parameter to test.
 *  \param inConditionValue Value the test of the value.
 *  \param inName Name of the operator.
 */
IfThenElseOp::IfThenElseOp(std::string    inConditionTag,
                           Object::Handle inConditionValue,
                           std::string    inName) :
  Operator(inName),
  mConditionTag(inConditionTag),
  mConditionValue(inConditionValue)
{ }


/*!
 *  \brief Initialize the if-then-else operator.
 *  \param ioSystem System to use to initialize the operator.
 */
void IfThenElseOp::initialize(System& ioSystem)
{
  Register& lRegister = ioSystem.getRegister();
  for(unsigned int i=0; i<mPositiveOpSet.size(); i++) {
    if(lRegister.isOperatorRegistered(mPositiveOpSet[i]->getName()) == false) {
      lRegister.addOperator(mPositiveOpSet[i]);
      mPositiveOpSet[i]->initialize(ioSystem);
    }
  }
  for(unsigned int j=0; j<mNegativeOpSet.size(); j++) {
    if(lRegister.isOperatorRegistered(mNegativeOpSet[j]->getName()) == false) {
      lRegister.addOperator(mNegativeOpSet[j]);
      mNegativeOpSet[j]->initialize(ioSystem);
    }
  }
}


/*!
 *  Insert your operators before the initialization!
 *  \brief Insert an operator in the positive set of the if-then-else operator.
 *  \param inOperator Operator inserted.
 *  \throw AssertException If the operator handle given is NULL.
 */
void IfThenElseOp::insertPositiveOp(Operator::Handle inOperator)
{
  Beagle_NonNullPointerAssertM(inOperator);
  mPositiveOpSet.push_back(inOperator);
}


/*!
 *  Insert your operators before the initialization!
 *  \brief Insert an operator in the negative set of the if-then-else operator.
 *  \param inOperator Operator inserted.
 *  \throw AssertException If the operator handle given is NULL.
 */
void IfThenElseOp::insertNegativeOp(Operator::Handle inOperator)
{
  Beagle_NonNullPointerAssertM(inOperator);
  mNegativeOpSet.push_back(inOperator);
}


/*!
 *  The operator first look for the tagged parameter in the register. If the parameter
 *  is not in the register, the operation terminate. If the value is registered,
 *  a test is made with the value contained in the operator. If the values are equal,
 *  then the positive operator set is executed, else the negative operator set is executed.
 *  \brief Apply the if-then-else operation.
 *  \param ioDeme Actual deme of the evolution.
 *  \param ioContext Context of the evolution.
 */
void IfThenElseOp::operate(Deme& ioDeme, Context& ioContext)
{
  if(ioContext.getSystem().getRegister().isRegistered(mConditionTag) == false) return;
  Object::Handle lTestedValue = ioContext.getSystem().getRegister().getEntry(mConditionTag);
  if(lTestedValue->isEqual(*mConditionValue)) {
    for(unsigned int i=0; i<mPositiveOpSet.size(); i++) {
      mPositiveOpSet[i]->operate(ioDeme, ioContext);
    }
  }
  else {
    for(unsigned int i=0; i<mNegativeOpSet.size(); i++) {
      mNegativeOpSet[i]->operate(ioDeme, ioContext);
    }
  }
}


