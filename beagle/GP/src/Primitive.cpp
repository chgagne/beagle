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
 *  \file    beagle/GP/src/Primitive.cpp
 *  \brief   Implementation of the type GP::Primitive.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.13 $
 *  $Date: 2002/06/12 21:09:17 $
 */

#include "beagle/GP/Primitive.hpp"
#include "beagle/GP/PrimitiveInline.hpp"
#include "beagle/IOException.hpp"
#include "beagle/ObjectException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a primitive.
 *  \param inNumberArguments Number of arguments of the primitive.
 *  \param inName Name of the primitive.
 */
GP::Primitive::Primitive(unsigned int inNumberArguments, const char* inName) :
  mName(inName),
  mNumberArguments(inNumberArguments)
{ }


/*!
 *  \brief Construct a primitive.
 *  \param inNumberArguments Number of arguments of the primitive.
 *  \param inName Name of the primitive.
 */
GP::Primitive::Primitive(unsigned int inNumberArguments, std::string inName) :
  mName(inName),
  mNumberArguments(inNumberArguments)
{ }


/*!
 *  \brief  Return the nth argument requested return type.
 *  \param  inN Index of the argument to get the type.
 *  \return Char string with the argument's node type.
 *  \throw  Beagle::ObjectException If the method is not overdefined is a subclass.
 */
std::string GP::Primitive::getArgType(unsigned int inN) const
{
  throw Beagle_UndefinedMethodInternalExceptionM("getArgType","GP::Primitive");
  return std::string("");
}

/*!
 *  \brief Get the attribute of the primitive.
 *  \return The attribute of the primitive.
 */
std::string GP::Primitive::getAttribute() const
{
  return std::string("");
}


/*!
 *  \brief  Return the children's node index.
 *  \param  inN Index of the children as arguments (index 0 is first arguments).
 *  \param  ioContext Actual evolutionary context.
 *  \return Index of the given nth children.
 *  \throw  Beagle::AssertException If the children index is out-of-bound.
 */
unsigned int GP::Primitive::getChildrenNodeIndex(unsigned int inN, GP::Context& ioContext) const
{
  Beagle_BoundCheckAssertM(inN, 0, mNumberArguments-1);
  GP::Tree& lActualTree = ioContext.getGenotype();
  unsigned int lNodeIndex = ioContext.getCallStackTop() + 1;
  for(unsigned int i=0; i<inN; i++) lNodeIndex += lActualTree[lNodeIndex].mSubTreeSize;
  return lNodeIndex;
}


/*!
 *  \brief  Return the current primitive node return type.
 *  \return Char the primitive's returning type (a char).
 *  \throw  Beagle::ObjectException If the method is not overdefined is a subclass.
 */
std::string GP::Primitive::getReturnType() const
{
  throw Beagle_UndefinedMethodInternalExceptionM("getReturnType","GP::Primitive");
  return std::string("");
}


/*!
 *  \brief Get the primitive value.
 *  \param outValue Object in which the actual primitive value is written.
 *  \throw Beagle::ObjectException If the method is not overdefined is a subclass.
 */
void GP::Primitive::getValue(Object& outValue)
{
  throw Beagle_UndefinedMethodInternalExceptionM("getValue","GP::Primitive");
}


/*!
 *  \brief Give a reference to the current primitive.
 *  \param ioContext Reference to the evolution context.
 *  \return Handle to the refered primitive.
 */
GP::Primitive::Handle GP::Primitive::giveReference(GP::Context& ioContext)
{
  return GP::Primitive::Handle(this);
}


/*!
 *  \brief Initialize the primitive.
 *  \param ioSystem Evolutionary system used.
 */
void GP::Primitive::initialize(GP::System& ioSystem)
{ }


/*!
 *  \brief Compare equality of two primitives. Name, number of args. and attribute must be the same.
 *  \param inRightObj Primitive to compare to the actual one.
 *  \return True if primitive are identical, false if not.
 */
bool GP::Primitive::isEqual(const Object& inRightObj) const
{
  const GP::Primitive& lRightPrimit = castObjectT<const GP::Primitive&>(inRightObj);
  if((mName != lRightPrimit.mName) ||
     (mNumberArguments != lRightPrimit.mNumberArguments) ||
     (getAttribute() != lRightPrimit.getAttribute())) return false;
  return true;
}


/*!
 *  \brief Read the primitive.
 *  \param ioIS Input stream to read the primitive from.
 *  \throw IOException If primitive format is not respected.
 *  \throw ObjectException If the data extracted does not match the primitive ones.
 */
void GP::Primitive::read(InputStream& ioIS)
{
  ioIS.extractStartTag(std::string("Primitive"));
  std::string lBuf;
  bool lNamePresent = ioIS.extractAttribute(std::string("name"), lBuf);
  if(lNamePresent == false) throw Beagle_IOExceptionM(ioIS, "No primitive name attribute present!");
  if(lBuf != mName) throw Beagle_ObjectExceptionM(
    std::string("The name extracted (\"") + lBuf + std::string("\") does not match the name of ") +
    std::string("the primitive one (\"") + mName + std::string("\")!")
  );
  bool lNbArgsPresent = ioIS.extractAttribute(std::string("nbargs"), lBuf);
  if(lNbArgsPresent == false)
    throw Beagle_IOExceptionM(ioIS, "No number of arguments primitive attribute present!");
  if(str2uint(lBuf) != mNumberArguments) throw Beagle_ObjectExceptionM(
    std::string("The number of arguments extracted (\"") + lBuf +
    std::string("\") does not match the number of arguments of ") +
    std::string("the primitive (\"") + uint2str(mNumberArguments) + std::string("\")!")
  );
  bool lAttributePresent = ioIS.extractAttribute(std::string("attribute"), lBuf);
  if(lAttributePresent) setAttribute(lBuf);
  ioIS.extractEndTag();
}


/*!
 *  \brief Set the attribute of the primitive.
 *  \param inAttribute The value of the attribute.
 *  \throw Beagle::ObjectException If the method is not overdefined is a subclass.
 */
void GP::Primitive::setAttribute(std::string inAttribute)
{
  throw Beagle_UndefinedMethodInternalExceptionM("setAttribute","GP::Primitive");
}


/*!
 *  \brief Set the value of a primitive.
 *  \param inValue Value of the primitive.
 *  \throw Beagle::ObjectException If the method is not overdefined is a subclass.
 */
void GP::Primitive::setValue(const Object& inValue)
{
  throw Beagle_UndefinedMethodInternalExceptionM("setValue","GP::Primitive");
}


/*!
 *  \brief Validate the primitive connections in the tree when using contrained or strongly-typed GP.
 *  \param ioContext Evolutionary context.
 *  \return True if the tree topology is correct, false if not.
 *  \throw Beagle::AssertException If the context is in a bad state.
 */
bool GP::Primitive::validate(GP::Context& ioContext) const
{
  Beagle_AssertM(ioContext.getCallStackSize() != 0);
  if(ioContext.getCallStackTop() == 0) {
    PrimitiveSet& lPrimitSet =
      *ioContext.getSystem().getPrimitiveSuperSet()[ioContext.getGenotypeIndex()];
    return (getReturnType() == lPrimitSet.getRootType());
  }
  GP::Tree& lActualTree        = ioContext.getGenotype();
  unsigned int lParentIndex    = ioContext.getCallStackElement(ioContext.getCallStackSize()-2);
  unsigned int lChildIndex     = lParentIndex + 1;
  unsigned int lArgsIndexChild = 0;
  while(lChildIndex != ioContext.getCallStackTop()) {
    lChildIndex += lActualTree[lChildIndex].mSubTreeSize;
    Beagle_AssertM(lChildIndex < lActualTree.size());
    lArgsIndexChild++;
    Beagle_AssertM(lArgsIndexChild < lActualTree[lParentIndex].mPrimitive->getNumberArguments());
  }
  std::string lTyping = lActualTree[lParentIndex].mPrimitive->getArgType(lArgsIndexChild);
  return (getReturnType() == lTyping);
}


/*!
 *  \brief Write the primitive.
 *  \param ioOS Output stream to write the primitive into.
 */
void GP::Primitive::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("Primitive"));
  ioOS.insertAttribute(std::string("name"), mName);
  ioOS.insertAttribute(std::string("nbargs"), uint2str(mNumberArguments));
  std::string lAttribute = getAttribute();
  if(lAttribute.empty() == false) ioOS.insertAttribute(std::string("attribute"), lAttribute);
  ioOS.insertEndTag();
}

