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
 *  \file   beagle/GP/src/PrimitiveSet.cpp
 *  \brief  Implementation of the type GP::PrimitiveSet.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.1.1.1 $
 *  $Date: 2003/09/30 19:43:47 $
 */

#include "beagle/GP/PrimitiveSet.hpp"
#include "beagle/GP/Primitive.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/AssertException.hpp"
#include "beagle/RunTimeException.hpp"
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
 *  \throw RunTimeException If a primitive of the same name is already in the set.
 */
void GP::PrimitiveSet::insert(GP::Primitive::Handle inPrimitive)
{
  Beagle_NonNullPointerAssertM(inPrimitive);
  if(mNameLUT.find(inPrimitive->getName()) != mNameLUT.end()) {
    std::string lMessage = "A primitive named \"";
    lMessage += inPrimitive->getName();
    lMessage += "\" is already in the primitive set.";
    throw Beagle_RunTimeExceptionM(lMessage);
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
 *  \brief Read a primitive set from a XML node.
 *  \param inNode XML node to read the primitive set from.
 *  \throw IOException If size atribute not present or if the size mismatch.
 */
void GP::PrimitiveSet::read(XMLNode::Handle& inNode)
{
  if((inNode->getType() != XMLNode::eTag) || (inNode->getTagName() != "PrimitiveSet"))
    throw Beagle_IOExceptionNodeM(*inNode, "tag <PrimitiveSet> expected!");
  for(XMLNode::Handle lChild=inNode->getFirstChild();
      lChild != NULL; lChild=lChild->getNextSibling()) {
    if(lChild->getType() == XMLNode::eTag) {
      Primitive::Handle lPrimitive = getPrimitiveByName(lChild->getTagName());
      if(lPrimitive == NULL) {
        std::ostringstream lOSS;
        lOSS << "primitive \"" << lChild->getTagName();
        lOSS << "\" is not in the primitive set!";
        throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
      }
      lPrimitive->read(lChild);
    }
  }
}


/*!
 *  \brief Write a primitive set into a XML streamer.
 *  \param ioStreamer XML streamer to use to read the primitive set into.
 */
void GP::PrimitiveSet::write(XMLStreamer& ioStreamer) const
{
  ioStreamer.openTag("PrimitiveSet");
  for(size_type i=0; i<size(); i++) (*this)[i]->write(ioStreamer);
  ioStreamer.closeTag();
}
