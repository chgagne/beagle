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
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1V 4J7
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/src/IfThenElseOp.cpp
 *  \brief  Source code of class IfThenElseOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.1.1.1 $
 *  $Date: 2003/09/30 19:43:48 $
 */

#include "beagle/IfThenElseOp.hpp"
#include "beagle/System.hpp"
#include "beagle/Register.hpp"
#include "beagle/Context.hpp"
#include "beagle/OperatorMap.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a if-then-else operator.
 *  \param inConditionTag Tag in the register of the parameter to test.
 *  \param inConditionValue Value the test of the value.
 *  \param inName Name of the operator.
 */
IfThenElseOp::IfThenElseOp(std::string inConditionTag,
                           std::string inConditionValue,
                           std::string inName) :
  Operator(inName),
  mConditionTag(inConditionTag),
  mConditionValue(inConditionValue)
{ }


/*!
 *  \brief Return a new copy of if-then-else operator.
 *  \return Handle to new copy of if-then-else operator.
 */
Operator::Handle IfThenElseOp::giveReference()
{
  return new IfThenElseOp;
}


/*!
 *  \brief Initialize the if-then-else operator.
 *  \param ioSystem System to use to initialize the operator.
 */
void IfThenElseOp::initialize(System& ioSystem)
{
  for(unsigned int i=0; i<mPositiveOpSet.size(); i++) {
    if(mPositiveOpSet[i]->isInitialized() == false) {
      Beagle_LogTraceM(
        ioSystem.getLogger(),
        "if-then-else", "Beagle::Evolver",
        std::string("Initializing operator \"") + mPositiveOpSet[i]->getName() + "\""
      );
      mPositiveOpSet[i]->initialize(ioSystem);
      mPositiveOpSet[i]->setInitialized();
    }
  }
  for(unsigned int j=0; j<mNegativeOpSet.size(); j++) {
    if(mNegativeOpSet[j]->isInitialized() == false) {
      Beagle_LogTraceM(
        ioSystem.getLogger(),
        "if-then-else", "Beagle::IfThenElseOp",
        std::string("Initializing operator \"") + mNegativeOpSet[j]->getName() + "\""
      );
      mNegativeOpSet[j]->initialize(ioSystem);
      mNegativeOpSet[j]->setInitialized();
    }
  }
}


/*!
 *  \brief Insert an operator in the positive set of the if-then-else operator.
 *  \param inName Name of operator to insert.
 *  \param inOpMap Operator map to use to get the operator.
 *  \throw RunTimeOperator If named operator is not found in operator map.
 *  \warning Insert your operators before the initialization!
 */
void IfThenElseOp::insertPositiveOp(std::string inName, OperatorMap& inOpMap)
{
  OperatorMap::iterator lIterOp = inOpMap.find(inName);
  if(lIterOp == inOpMap.end()) {
    std::ostringstream lOSS;
    lOSS << "Operator \"" << inName << "\" not found in operator map!";
    throw Beagle_RunTimeExceptionM(lOSS.str());
  }
  Operator::Handle lOpHdl = castHandleT<Operator>(lIterOp->second);
  mPositiveOpSet.push_back(lOpHdl->giveReference());
}


/*!
 *  \brief Insert an operator in the negative set of the if-then-else operator.
 *  \param inName Name of operator to insert.
 *  \param inOpMap Operator map to use to get the operator.
 *  \throw RunTimeOperator If named operator is not found in operator map.
 *  \warning Insert your operators before the initialization!
 */
void IfThenElseOp::insertNegativeOp(std::string inName, OperatorMap& inOpMap)
{
  OperatorMap::iterator lIterOp = inOpMap.find(inName);
  if(lIterOp == inOpMap.end()) {
    std::ostringstream lOSS;
    lOSS << "Operator \"" << inName << "\" not found in operator map!";
    throw Beagle_RunTimeExceptionM(lOSS.str());
  }
  Operator::Handle lOpHdl = castHandleT<Operator>(lIterOp->second);
  mNegativeOpSet.push_back(lOpHdl->giveReference());
}


/*!
 *  \brief Apply the if-then-else operation.
 *  \param ioDeme Actual deme of the evolution.
 *  \param ioContext Context of the evolution.
 *  \throw RunTimeException If condition tag does not to valid parameter.
 *  \par Note:
 *    The operator first look for the tagged parameter in the register. If the parameter
 *    is not in the register, RunTimeException is throw. If the value is registered,
 *    a test is made with the value contained in the operator. If the values are equal,
 *    then the positive operator set is executed, else the negative operator set is executed.
 */
void IfThenElseOp::operate(Deme& ioDeme, Context& ioContext)
{
  if(ioContext.getSystem().getRegister().isRegistered(mConditionTag) == false) {
    std::ostringstream lOSS;
    lOSS << "Tag \"" << mConditionTag << "\" does not refer to a registered parameter!";
    throw Beagle_RunTimeExceptionM(lOSS.str());
  }
  Object::Handle lTestedValue = ioContext.getSystem().getRegister().getEntry(mConditionTag);
  if(lTestedValue->serialize() == mConditionValue) {
    Beagle_LogTraceM(
      ioContext.getSystem().getLogger(),
      "if-then-else", "Beagle::IfThenElseOp",
      std::string("Value of Boolean parameter \"")+
      mConditionTag + std::string("\" is equal to the condition \"")+
      mConditionValue + "\""
    );
    Beagle_LogDetailedM(
      ioContext.getSystem().getLogger(),
      "if-then-else", "Beagle::IfThenElseOp",
      "Applying positive operator set"
    );  
    for(unsigned int i=0; i<mPositiveOpSet.size(); i++) {
      Beagle_LogDetailedM(
        ioContext.getSystem().getLogger(),
        "if-then-else", "Beagle::IfThenElseOp",
        std::string("Applying \"")+mPositiveOpSet[i]->getName()+std::string("\"")
      ); 
      mPositiveOpSet[i]->operate(ioDeme, ioContext);
    }
  }
  else {
    Beagle_LogTraceM(
      ioContext.getSystem().getLogger(),
      "if-then-else", "Beagle::IfThenElseOp",
      std::string("Value of Boolean parameter \"")+mConditionTag+
      std::string("\" is not equal to the condition (")+
      mConditionValue + ")"
    );
    Beagle_LogDetailedM(
      ioContext.getSystem().getLogger(),
      "if-then-else", "Beagle::IfThenElseOp",
      "Applying negative operator set"
    ); 
    for(unsigned int i=0; i<mNegativeOpSet.size(); i++) {
      Beagle_LogDetailedM(
        ioContext.getSystem().getLogger(),
        "if-then-else", "Beagle::IfThenElseOp",
        std::string("Applying \"")+mNegativeOpSet[i]->getName()+std::string("\"")
      ); 
      mNegativeOpSet[i]->operate(ioDeme, ioContext);
    }
  }
}


/*!
 *  \brief Post-initialization hook the if-then-else operator.
 *  \param ioSystem System to use to post-init the operator.
 */
void IfThenElseOp::postInit(System& ioSystem)
{
  for(unsigned int i=0; i<mPositiveOpSet.size(); i++) {
    if(mPositiveOpSet[i]->isPostInitialized() == false) {
      Beagle_LogTraceM(
        ioSystem.getLogger(),
        "if-then-else", "Beagle::IfThenElseOp",
        std::string("Calling post-initialization hook of operator \"") +
        mPositiveOpSet[i]->getName() + "\""
      );
      mPositiveOpSet[i]->postInit(ioSystem);
      mPositiveOpSet[i]->setPostInitialized();
    }
  }
  for(unsigned int j=0; j<mNegativeOpSet.size(); j++) {
    if(mNegativeOpSet[j]->isPostInitialized() == false) {
      Beagle_LogTraceM(
        ioSystem.getLogger(),
        "if-then-else", "Beagle::IfThenElseOp",
        std::string("Calling post-initialization hook of operator \"") +
        mNegativeOpSet[j]->getName() + "\""
      );
      mNegativeOpSet[j]->postInit(ioSystem);
      mNegativeOpSet[j]->setPostInitialized();
    }
  }
}


/*!
 *  \brief Read if-then-else operator from XML node and operator map.
 *  \param inNode XML node from which the operator is read.
 *  \param inOpMap Operator map to use to read operator.
 *  \throw IOException If a reading error occurs.
 */
void IfThenElseOp::readWithMap(XMLNode::Handle& inNode, OperatorMap& inOpMap)
{
  if((inNode->getType() != XMLNode::eTag) || (inNode->getTagName() != getName())) {
    std::ostringstream lOSS;
    lOSS << "tag <" << getName() << "> expected!" << std::flush;
    throw Beagle_IOExceptionNodeM(*inNode, lOSS.str());
  }
  mConditionTag = inNode->getTagAttribute("parameter");
  if(mConditionTag.empty()) {
    std::ostringstream lOSS;
    lOSS << "attribute \"parameter\" for operator " << getName() << " expected!" << std::flush;
    throw Beagle_IOExceptionNodeM(*inNode, lOSS.str());
  }
  mConditionValue = inNode->getTagAttribute("value");
  
  for(XMLNode::Handle lChild=inNode->getFirstChild();
      lChild != NULL; lChild=lChild->getNextSibling()) {
    if(lChild->getType() == XMLNode::eTag) {
      if(lChild->getTagName() == "PositiveOpSet") {
        mPositiveOpSet.clear();
        for(XMLNode::Handle lChild2=lChild->getFirstChild();
            lChild2 != NULL; lChild2=lChild2->getNextSibling()) {
          if(lChild2->getType() == XMLNode::eTag) {
            OperatorMap::iterator lIterOp = inOpMap.find(lChild2->getTagName());
            if(lIterOp == inOpMap.end()) {
              std::ostringstream lOSS;
              lOSS << "Operator \"" << lChild2->getTagName() << "\" not found in operator map!";
              throw Beagle_RunTimeExceptionM(lOSS.str());
            }
            Operator::Handle lOp = castHandleT<Operator>(lIterOp->second);
            lOp = lOp->giveReference();
            mPositiveOpSet.push_back(lOp);
            lOp->readWithMap(lChild2, inOpMap);
          }
        }
      }
      else if(lChild->getTagName() == "NegativeOpSet") {
        mNegativeOpSet.clear();
        for(XMLNode::Handle lChild2=lChild->getFirstChild();
            lChild2 != NULL; lChild2=lChild2->getNextSibling()) {
          if(lChild2->getType() == XMLNode::eTag) {
            OperatorMap::iterator lIterOp = inOpMap.find(lChild2->getTagName());
            if(lIterOp == inOpMap.end()) {
              std::ostringstream lOSS;
              lOSS << "Operator \"" << lChild2->getTagName() << "\" not found in operator map!";
              throw Beagle_RunTimeExceptionM(lOSS.str());
            }
            Operator::Handle lOp = castHandleT<Operator>(lIterOp->second);
            lOp = lOp->giveReference();
            mNegativeOpSet.push_back(lOp);
            lOp->readWithMap(lChild2, inOpMap);
          }
        }
      }
    }
  }
}


/*!
 *  \brief Write if-then-else operator into an output stream.
 *  \param ioStreamer Output stream in which the operator is written.
 */
void IfThenElseOp::write(XMLStreamer& ioStreamer) const
{
  ioStreamer.openTag(getName());
  ioStreamer.insertAttribute("parameter", mConditionTag);
  ioStreamer.insertAttribute("value", mConditionValue);
  ioStreamer.openTag("PositiveOpSet");
  for(unsigned int i=0; i<mPositiveOpSet.size(); ++i) mPositiveOpSet[i]->write(ioStreamer);
  ioStreamer.closeTag();
  ioStreamer.openTag("NegativeOpSet");
  for(unsigned int i=0; i<mNegativeOpSet.size(); ++i) mNegativeOpSet[i]->write(ioStreamer);
  ioStreamer.closeTag();
  ioStreamer.closeTag();
}




