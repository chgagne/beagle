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
 *  \file    beagle/GP/src/PrimitiveSet.cpp
 *  \brief   Implementation of the type GP::PrimitiveSet.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  $Revision: 1.10 $
 *  $Date: 2002/06/12 21:09:17 $
 */

#include "beagle/GP/PrimitiveSet.hpp"
#include "beagle/GP/Primitive.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/AssertException.hpp"
#include "beagle/ValidationException.hpp"
#include "beagle/System.hpp"
#include "beagle/Randomizer.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a new primitive set.
 *  \param inRootType Associated tree's root type. Used only with strongly-typed GP.
 */
GP::PrimitiveSet::PrimitiveSet(std::string inRootType) :
  mRootType(inRootType)
{ }


/*!
 *  \brief Get the associated tree's root type. Used only with strongly-typed GP.
 *  \return Associated tree's root type.
 */
std::string GP::PrimitiveSet::getRootType() const
{
  return mRootType;
}


/*!
 *  \brief Get the primitive of the name given.
 *  \param inName Name of the primitive to get.
 *  \return Handle to the named primitive, a NULL handle if there is no primitive of the given name.
 */
GP::Primitive::Handle GP::PrimitiveSet::getPrimitiveByName(std::string inName) const
{
  Map::const_iterator lMapIter = mNameLUT.find(inName);
  if(lMapIter == mNameLUT.end()) return GP::Primitive::Handle(NULL);
  return castHandleT<GP::Primitive>(lMapIter->second);
}


/*!
 *  \brief Initialize the set of primitive.
 *  \param ioSystem System used to initialize the primitive set.
 */
void GP::PrimitiveSet::initialize(GP::System& ioSystem)
{
  for(unsigned int i=0; i<size(); i++) (*this)[i]->initialize(ioSystem);
}


/*!
 *  \brief Insert a new primitive in the set.
 *  \param inPrimitive Handle to the primitive to insert.
 *  \throw AssertException If the given handle is NULL.
 *  \throw ValidationException If a primitive of the same name is already in the set.
 */
void GP::PrimitiveSet::insert(GP::Primitive::Handle inPrimitive)
{
  Beagle_NonNullPointerAssertM(inPrimitive);
  if(mNameLUT.find(inPrimitive->getName()) != mNameLUT.end()) {
    throw ValidationException(
      std::string("A primitive named \"")+inPrimitive->getName()+
      std::string("\" is already in the primitive set.")
    );
  }
  mNameLUT[inPrimitive->getName()] = inPrimitive;
  (*this).push_back(inPrimitive);
  if(inPrimitive->getNumberArguments() == 0) mLeavesLUT.push_back(inPrimitive);
  else mBranchesLUT.push_back(inPrimitive);
}


/*!
 *  \brief Select randomly a primitive.
 *  \param ioSystem Reference to the evolution system.
 *  \return Handle to the selected primitive.
 */
GP::Primitive::Handle GP::PrimitiveSet::selectPrimitive(GP::System& ioSystem) const
{
  if(empty()) return GP::Primitive::Handle(NULL);
  return (*this)[ioSystem.getRandomizer().rollInteger(0,size()-1)];
}


/*!
 *  \brief Select randomly a primitive with arguments, a branch.
 *  \param ioSystem Reference to the evolution system.
 *  \return Handle to the selected primitive, a NULL handle if no branches are in the set.
 */
GP::Primitive::Handle GP::PrimitiveSet::selectPrimitiveWithArguments(GP::System& ioSystem) const {
  if(mBranchesLUT.empty()) return GP::Primitive::Handle(NULL);
  return mBranchesLUT[ioSystem.getRandomizer().rollInteger(0,mBranchesLUT.size()-1)];
}


/*!
 *  \brief Select randomly a primitive with exactly k arguments.
 *  \param inK Number of arguments of the primitive to select.
 *  \param ioSystem Reference to the evolution system.
 *  \return Handle to the selected primitive, a NULL handle if there is no primitive with k args.
 */
GP::Primitive::Handle
GP::PrimitiveSet::selectPrimitiveWithKArguments(unsigned int inK, GP::System& ioSystem) const {
  if(inK==0) return selectPrimitiveWithoutArgument(ioSystem);
  GP::Primitive::Bag lKArgsPrimitSet;
  for(unsigned int i=0; i<mBranchesLUT.size(); i++) {
    if(mBranchesLUT[i]->getNumberArguments() == inK) lKArgsPrimitSet.push_back(mBranchesLUT[i]);
  }
  if(lKArgsPrimitSet.size() == 0) return GP::Primitive::Handle(NULL);
  return lKArgsPrimitSet[ioSystem.getRandomizer().rollInteger(0,lKArgsPrimitSet.size()-1)];
}


/*!
 *  \brief Select randomly a primitive without arguments, a leaf.
 *  \param ioSystem Reference to the evolution system.
 *  \return Handle to the selected primitive. a NULL handle if there is no leaf in the set.
 */
GP::Primitive::Handle GP::PrimitiveSet::selectPrimitiveWithoutArgument(GP::System& ioSystem) const
{
  if(mLeavesLUT.empty()) return GP::Primitive::Handle(NULL);
  return mLeavesLUT[ioSystem.getRandomizer().rollInteger(0,mLeavesLUT.size()-1)];
}


/*!
 *  \brief Read a primitive set from a Beagle stream.
 *  \param ioIS Input stream to read the primitive set from.
 *  \throw IOException If size atribute not present or if the size mismatch.
 */
void GP::PrimitiveSet::read(InputStream& ioIS)
{
  ioIS.extractStartTag(std::string("PrimitiveSet"));
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute(std::string("size"), lSizeStr);
  if(lSizePresent == false) throw IOException(ioIS, "Size attribute of primitive set not present!");
  if(str2uint(lSizeStr) != size())
   throw IOException(ioIS, "Number of primitives in the set mismatch");
  for(unsigned int i=0; i<size(); i++) (*this)[i]->read(ioIS);
  ioIS.extractEndTag();
}


/*!
 *  \brief Write a primitive set into a Beagle stream.
 *  \param ioOS Output stream to read the primitive set into.
 */
void GP::PrimitiveSet::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag(std::string("PrimitiveSet"));
  ioOS.insertAttribute(std::string("size"), uint2str(size()));
  for(unsigned int i=0; i<size(); i++) (*this)[i]->write(ioOS);
  ioOS.insertEndTag();
}
