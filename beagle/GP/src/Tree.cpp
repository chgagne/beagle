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
 *  \file   beagle/GP/src/Tree.cpp
 *  \brief  Implementation of the type GP::Tree.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.25 $
 *  $Date: 2003/05/28 14:15:37 $
 */

#include <algorithm>

#include "beagle/GP/Tree.hpp"
#include "beagle/GP/Context.hpp"
#include "beagle/GP/System.hpp"
#include "beagle/GP/Primitive.hpp"
#include "beagle/GP/PrimitiveInline.hpp"
#include "beagle/IOException.hpp"
#include "beagle/ObjectException.hpp"
#include "beagle/AssertException.hpp"
#include "beagle/InternalException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"

using namespace Beagle;


/*!
 *  \brief Construct a GP node.
 *  \param inPrimitive Handle to the primitive refered by the node.
 *  \param inSubTreeSize Sub-tree size, including actual node.
 */
GP::Node::Node(GP::Primitive::Handle inPrimitive, unsigned int inSubTreeSize) :
  mPrimitive(inPrimitive),
  mSubTreeSize(inSubTreeSize)
{ }


/*!
 *  \brief Compare equality of two GP tree's nodes.
 *  \param inRightNode Right node to be compare to.
 *  \return True if nodes are identical, false if not.
 */
bool GP::Node::operator==(const GP::Node& inRightNode) const
{
  return (mPrimitive == inRightNode.mPrimitive) && (mSubTreeSize == inRightNode.mSubTreeSize);
}


/*!
 *  \brief Construct a GP tree of the size given.
 *  \param inSize Size of the tree.
 */
GP::Tree::Tree(unsigned int inSize) :
  std::vector<Node>(inSize)
{ }


/*!
 *  \brief Get the maximum depth of a sub-tree.
 *  \param inNodeIndex Index of the node root to the sub-tree.
 *  \return Depth to the given sub-tree.
 *  \throw Beagle::AssertException If the node index given is to out-of-bound.
 */
unsigned int GP::Tree::getTreeDepth(unsigned int inNodeIndex) const
{
  Beagle_BoundCheckAssertM(inNodeIndex, 0, size()-1);
  unsigned int lDepth = 1;
  unsigned int lChildNodeIndex = inNodeIndex + 1;
  for(unsigned int i=0; i<(*this)[inNodeIndex].mPrimitive->getNumberArguments(); i++) {
    unsigned int lChildDepth = getTreeDepth(lChildNodeIndex);
    lDepth = maxOf<unsigned int>(lDepth, lChildDepth+1);
    lChildNodeIndex += (*this)[lChildNodeIndex].mSubTreeSize;
  }
  return lDepth;
}


/*!
 *  \brief Interpret the GP tree.
 *  \param outResult Datum containing the result of the interpretation.
 *  \param ioContext GP evolutionary context.
 *  \throw Beagle::ObjectException When tree is empty or not in contextual individual.
 *  \throw Beagle::AssertException When the contextual individual is a NULL pointer.
 */
void GP::Tree::interpret(GP::Datum& outResult, GP::Context& ioContext)
{
  if(empty()) throw Beagle_ObjectExceptionM("Could not interpret, tree is empty!");
  GP::Individual::Handle lIndiv = ioContext.getIndividualHandle();
  Beagle_NonNullPointerAssertM(lIndiv.getPointer());
  unsigned int lTreeIndex = 0;
  for(; lTreeIndex < lIndiv->size(); lTreeIndex++) {
    if(this == (*lIndiv)[lTreeIndex].getPointer()) break;
  }
  if(lTreeIndex == lIndiv->size())
    throw Beagle_ObjectExceptionM("Interpreted tree is not in the actual individual of the context!");
    
  Tree::Handle lOldTreeHandle = ioContext.getGenotypeHandle();
  unsigned int lOldTreeIndex  = ioContext.getGenotypeIndex();
  ioContext.setGenotypeIndex(lTreeIndex);
  ioContext.setGenotypeHandle(Handle(this));
  Beagle_LogVerboseM(
    ioContext.getSystem().getLogger(),
    "gptree", "Beagle::GP::Tree",
    std::string("Interpreting the ")+uint2ordinal(lTreeIndex+1)+
    std::string(" tree of the ")+uint2ordinal(ioContext.getIndividualIndex()+1)+
    std::string(" individual")
  );
  Beagle_LogDebugM(
    ioContext.getSystem().getLogger(),
    "gptree", "Beagle::GP::Tree",
    std::string("The individual is: ")+ioContext.getIndividual().serialize()
  );  
  Beagle_LogDebugM(
    ioContext.getSystem().getLogger(),
    "gptree", "Beagle::GP::Tree",
    std::string("Executing the tree root node \"")+
    (*this)[0].mPrimitive->getName()+"\""
  );
  ioContext.pushCallStack(0);  
  (*this)[0].mPrimitive->execute(outResult, ioContext);
  ioContext.popCallStack();
  Beagle_LogDebugM(
    ioContext.getSystem().getLogger(),
    "gptree", "Beagle::GP::Tree",
    std::string("Result of execution: ")+outResult.serialize()
  );
  ioContext.setGenotypeIndex(lOldTreeIndex);
  ioContext.setGenotypeHandle(lOldTreeHandle);
}


/*!
 *  \brief Compare the equality of two GP trees.
 *  \param inRightObj Right tree to be compare to tha actual one.
 *  \return True if the trees are identical, false if not.
 */
bool GP::Tree::isEqual(const Object& inRightObj) const
{
  const GP::Tree& lRightTree = castObjectT<const GP::Tree&>(inRightObj);
  if(size() != lRightTree.size()) return false;
  return std::equal(begin(), end(), lRightTree.begin());
}


/*!
 *  \brief This method is not defined for GP::Tree. Use method readWithContext instead.
 *  \throw Beagle::InternalException As the method is not defined. Use readWithContext instead.
 */
void GP::Tree::read(InputStream& ioIS)
{
  std::string lMessage = "Method \"read\" of the class \"GP::Tree\" is not defined. ";
  lMessage += "Use the method \"readWithContext\" instead to read a tree from a stream.";
  throw Beagle_InternalExceptionM(lMessage);
}


/*!
 *  \brief Read a GP tree from an input stream.
 *  \param ioIS Input stream to read the tree from.
 *  \param ioContext Context to use to read the tree.
 */
void GP::Tree::readWithContext(InputStream& ioIS, GP::Context& ioContext)
{
  ioIS.extractStartTag("Tree");
  std::string lSizeStr;
  bool lSizePresent = ioIS.extractAttribute("size", lSizeStr);
  if(lSizePresent == false) throw IOException(ioIS, "Size attribute not present!");
  unsigned int lSize = str2uint(lSizeStr);
  resize(lSize);
  std::string lStringTree;
  ioIS >> lStringTree;
  readTree(lStringTree, ioContext);
  ioIS.extractEndTag();
}


/*!
 *  \brief Read a GP sub-tree from a std::string.
 *  \param inStr String to read the sub-tree from.
 *  \param ioStrN Actual position in to string.
 *  \param inN Actual index in the node vector.
 *  \param ioContext Context to use to map the node to the appropriate primitive.
 *  \return Read sub-tree size.
 *  \throw Beagle::InternalException When the the sub-tree format is incorrect.
 *  \throw Beagle::AssertException When the the index in the node vector is out-of-bound.
 */
unsigned int GP::Tree::readSubTree(const std::string& inStr, unsigned int& ioStrN,
                                   unsigned int inN, GP::Context& ioContext) {
  Beagle_AssertM(inN < size());
  Beagle_AssertM(ioStrN < inStr.size());

  // Get the first token with the name of the associated primitive.
  unsigned int lStrFound = inStr.find_first_of("(),[]", ioStrN);
  if(inStr.size() <= lStrFound) throw Beagle_InternalExceptionM("Bad GP tree string format!");
  if((*(inStr.begin()+lStrFound)) == ']')
    throw Beagle_InternalExceptionM("Badly placed \']\'!");

  // Extract the name of the primitive and takes a reference to it.
  std::string lName;
  lName.assign(inStr, ioStrN, (lStrFound-ioStrN));
  GP::PrimitiveSet::Handle lPrimitiveSet =
    ioContext.getSystem().getPrimitiveSuperSet()[ioContext.getGenotypeIndex()];
  GP::Primitive::Handle lPrimitive = lPrimitiveSet->getPrimitiveByName(lName);
  if(!lPrimitive) {
    std::string lMessage = "No primitive named \"";
    lMessage += lName;
    lMessage += "\" found!";
    throw Beagle_InternalExceptionM(lMessage);
  }
  (*this)[inN].mPrimitive = lPrimitive->giveReference(ioContext);

  // Extract the attribute of the primitive, if any are present.
  if(inStr[lStrFound] == '[') {
    Beagle_AssertM((lStrFound+1) < inStr.size());
    unsigned int lStrFound2 = inStr.find_first_of("(),[]", lStrFound+1);
    Beagle_AssertM(lStrFound2 < inStr.size());
    if(inStr[lStrFound2] != ']')
      throw Beagle_InternalExceptionM("Attribute must be closed by \']\'!");
    std::string lAttribute;
    lAttribute.assign(inStr, lStrFound+1, (lStrFound2-(lStrFound+1)));
    if(lAttribute.empty() == false) (*this)[inN].mPrimitive->setAttribute(lAttribute);
    lStrFound = lStrFound2 + 1;
    Beagle_AssertM(lStrFound < inStr.size());
  }

  // Read the rest of the subtree.
  unsigned int lSubTreeSize = 1;
  unsigned int lNumberArguments = (*this)[inN].mPrimitive->getNumberArguments();
  Beagle_AssertM(lStrFound < inStr.size());
  ioStrN = lStrFound;
  if( (inStr[ioStrN] == ',') || (inStr[ioStrN] == ')') ) {
    if(lNumberArguments != 0)
      throw Beagle_InternalExceptionM("Bad format, suppose to read some primitives arguments!");
  }
  else if(inStr[ioStrN] == '(') {
    if(lNumberArguments == 0)
      throw Beagle_InternalExceptionM("Begining with a \'(\' while there is no argument!");
    Beagle_AssertM((ioStrN+1) < inStr.size());
    ioStrN++;
    for(unsigned int i=0; i<lNumberArguments; i++) {
      lSubTreeSize += readSubTree(inStr, ioStrN, (inN+lSubTreeSize), ioContext);
      if(i < (lNumberArguments-1)) {
        if(inStr[ioStrN] != ',')
          throw Beagle_InternalExceptionM("No comma to separate arguments in tree!");
        Beagle_AssertM((ioStrN+1) < inStr.size());
        ioStrN++;
      }
    }
    if(inStr[ioStrN] != ')')
      throw Beagle_InternalExceptionM("Opening parenthesis not closed in tree!");
    Beagle_AssertM((ioStrN+1) < inStr.size());
    ioStrN++;
  }
  else throw Beagle_InternalExceptionM("Bad GP tree string format!");

  // Set the sub-tree size and return it.
  (*this)[inN].mSubTreeSize = lSubTreeSize;
  return lSubTreeSize;
}


/*!
 *  \brief Read a GP tree from a std::string.
 *  \param inStr String to read the sub-tree from.
 *  \param ioContext Context to use to map the node to the appropriate primitive.
 *  \return Read sub-tree size.
 *  \throw Beagle::InternalException When the the tree format is incorrect.
 */
unsigned int GP::Tree::readTree(const std::string& inStr, GP::Context& ioContext)
{
  unsigned int lStrFound = 1;
  if(lStrFound >= inStr.size()) throw Beagle_InternalExceptionM("Bad GP tree string format!");
  unsigned int lTreeSize = readSubTree(inStr, lStrFound, 0u, ioContext);
  if((*(inStr.begin()+lStrFound)) != ')')
    throw Beagle_InternalExceptionM("Parenthesis in the GP tree string doesn't match!");
  if(++lStrFound != inStr.size()) throw Beagle_InternalExceptionM("Junk in the GP tree string!");
  if(lTreeSize != size()) throw Beagle_InternalExceptionM("The tree read is not of the good size!");
  return lTreeSize;
}


/*!
 *  \brief Set the context to the node given.
 *  \param inNodeIndex Index of the node to use to set the context.
 *  \param ioContext Evolutionary context to set to the given node.
 *  \throw Beagle::AssertException If the tree is in a bad state.
 */
void GP::Tree::setContextToNode(unsigned int inNodeIndex, GP::Context& ioContext) const
{
  Beagle_AssertM(inNodeIndex < size());
  ioContext.emptyCallStack();
  unsigned int lIndex = 0;
  ioContext.pushCallStack(lIndex);
  while(lIndex < inNodeIndex) {
    unsigned int lChildIndex = lIndex + 1;
    unsigned int lArgument=0;
    for(; lArgument<(*this)[lIndex].mPrimitive->getNumberArguments(); lArgument++) {
      if((lChildIndex+(*this)[lChildIndex].mSubTreeSize) > inNodeIndex) break;
      lChildIndex += (*this)[lChildIndex].mSubTreeSize;
    }
    Beagle_AssertM(lArgument < (*this)[lIndex].mPrimitive->getNumberArguments());
    Beagle_AssertM(lChildIndex < size());
    lIndex = lChildIndex;
    ioContext.pushCallStack(lIndex);
  }
  Beagle_AssertM(lIndex == inNodeIndex);
}


/*!
 *  \brief Validate the topology of a sub-tree the a given node.
 *  \param inNodeIndex Index in the tree of the root node of the sub-tree to validate.
 *  \param ioContext Evolutionary context.
 *  \throw Beagle::AssertException When the evolutionary context is badly configured.
 */
bool GP::Tree::validateSubTree(unsigned int inNodeIndex, GP::Context& ioContext) const
{
  Beagle_AssertM(inNodeIndex < size());
  Beagle_AssertM(inNodeIndex == ioContext.getCallStackTop());
  if((*this)[inNodeIndex].mPrimitive->validate(ioContext) == false) return false;
  unsigned int lChildNodeIndex = inNodeIndex + 1;
  for(unsigned int i=0; i<(*this)[inNodeIndex].mPrimitive->getNumberArguments(); i++) {
    ioContext.pushCallStack(lChildNodeIndex);
    bool lChildValidation = validateSubTree(lChildNodeIndex, ioContext);
    ioContext.popCallStack();
    if(lChildValidation == false) return false;
    lChildNodeIndex += (*this)[lChildNodeIndex].mSubTreeSize;
  }
  return true;
}


/*!
 *  \brief Write a GP tree into an output stream.
 *  \param ioOS Output stream to write the tree into.
 */
void GP::Tree::write(OutputStream& ioOS) const
{
  ioOS.insertStartTag("Tree");
  ioOS.insertAttribute("size", uint2str(size()));
  if(size()>0) {
    std::string lStringTree;
    writeTree(lStringTree);
    ioOS << lStringTree;
  }
  ioOS.insertEndTag();
}


/*!
 *  \brief Write a GP sub-tree into std::string.
 *  \param ioStr String containing the string expression of the sub-tree.
 *  \param inN Index of the actual sub-tree root node in the vector.
 *  \return Size of sub-tree written.
 *  \throw Beagle::AssertException When sub-tree size doesn't match.
 */
unsigned int GP::Tree::writeSubTree(std::string& ioStr, unsigned int inN) const {
  ioStr += (*this)[inN].mPrimitive->getName();
  std::string lAttribute = (*this)[inN].mPrimitive->getAttribute();
  if(lAttribute.empty() == false) {
    ioStr += "[";
    ioStr += lAttribute;
    ioStr += "]";
  }
  unsigned int lNumberArguments = (*this)[inN].mPrimitive->getNumberArguments();
  unsigned int lSubTreeSize = 1;
  if(lNumberArguments > 0) ioStr += "(";
  for(unsigned int i=0; i<lNumberArguments; i++) {
    lSubTreeSize += writeSubTree(ioStr, (lSubTreeSize+inN));
    if(i<(lNumberArguments-1)) ioStr += ",";
    else ioStr += ")";
  }
  Beagle_AssertM(lSubTreeSize == (*this)[inN].mSubTreeSize);
  return lSubTreeSize;
}


/*!
 *  \brief Write a GP tree into a std::string.
 *  \param ioStr String to write the tree into.
 *  \throw Beagle::AssertException When tree size doesn't match.
 */
unsigned int GP::Tree::writeTree(std::string& ioStr) const
{
  ioStr = "(";
  unsigned int lTreeSize = writeSubTree(ioStr, 0);
  ioStr += ")";
  Beagle_AssertM(lTreeSize == size());
  return lTreeSize;
}

