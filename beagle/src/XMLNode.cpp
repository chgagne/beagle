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
 *  \file   beagle/src/XMLNode.cpp
 *  \brief  Source code of class XMLNode.
 *  \author Marc Parizeau
 *  \author Christian Gagne
 *  $Revision: 1.5 $
 *  $Date: 2003/09/24 15:38:14 $
 */

#include <stdexcept>
#include <fstream>
#include <sstream>

#include "beagle/Tokenizer.hpp"
#include "beagle/XMLNode.hpp"
#include "beagle/XMLParser.hpp"
#include "beagle/XMLStreamer.hpp"
#include "beagle/IOException.hpp"

using namespace Beagle;


/*!
 *  \brief Initializes with first child and next sibling.
 *  \param inChild First child.
 *  \param inSibling Next sibling.
 */
XMLNode::XMLNode(XMLNode::Handle inChild, XMLNode::Handle inSibling) :
  mChild(inChild),
  mSibling(inSibling)
{ }

/*!
 *  \brief Copy construct a XML node.
 *  \param inNode XML node to copy.
 */
XMLNode::XMLNode(const XMLNode& inNode) :
  mType(inNode.mType),
  mValue(inNode.mValue),
  mAttributes(inNode.mAttributes),
  mChild((inNode.mChild != NULL) ? (new XMLNode(inNode.mChild)) : NULL),
  mSibling((inNode.mSibling != NULL) ? (new XMLNode(inNode.mSibling)) : NULL)
{ }


/*!
 *  \brief Node assignment by deep copy of a subtree.
 *  \param inNode Subtree to deep copy.
 */
XMLNode& XMLNode::operator=(const XMLNode& inNode)
{
   if(this == &inNode) return *this;
   mType = inNode.mType;
   mValue = inNode.mValue;
   mAttributes = inNode.mAttributes;
   mChild = ((inNode.mChild != NULL) ? (new XMLNode(inNode.mChild)) : NULL);
   mSibling = ((inNode.mSibling != NULL) ? (new XMLNode(inNode.mSibling)) : NULL);
   return *this;
}


/*!
 *  \brief Adds a child node to this node.
 *  \param inNode Child node to add.
 */
void XMLNode::addChild(XMLNode::Handle inNode)
{
  if(mChild == NULL) mChild = inNode;
  else {
    XMLNode::Handle lChild;
    for(lChild = mChild; (lChild->mSibling != NULL); lChild = lChild->mSibling);
    lChild->mSibling = inNode;
  }
}


/*!
 *  \brief Adds a sibling node to this node.
 *  \param inNode Sibling node to add.
 */
void XMLNode::addSibling(XMLNode::Handle inNode)
{
  XMLNode::Handle lSibling;
  for(lSibling = this; (lSibling->mSibling != NULL); lSibling = lSibling->mSibling);
  lSibling->mSibling = inNode;
}


/*!
 *  \brief Get the value of an attribute.
 *  \param inName Name of the attribute to get the value.
 *  \return Value of attribute \c inName, or empty string if attribute does not exist.
 *  \warning Valid only fBeagle_XMLNode_hppor tag nodes (\see XMLNode::getType).
 */
std::string XMLNode::getTagAttribute(const std::string& inName) const
{
  std::map<std::string,std::string>::const_iterator lAttr = mAttributes.find(inName);
  return (lAttr != mAttributes.end() ? (*lAttr).second : "");
}


/*!
 *  \brief Parses next tag.
 *  \param inTokenizer Tokenizer used to parse the stream.
 *  \return Root of corresponding sub-tree.
 *  \throw Beagle::IOException
 */
XMLNode::Handle XMLNode::parse(Tokenizer& inTokenizer)
{
  XMLNode::Handle lNode = NULL;
  // look for start tag
  std::string lToken;
  inTokenizer.setWhiteSpace("");
  inTokenizer.setSingleCharTokens("<");
  if(!inTokenizer.getNextToken(lToken)) return false;
  if(lToken.find_first_not_of(" \t\n\r") == std::string::npos) {
    // flush any leading white space
    if(!inTokenizer.getNextToken(lToken)) return 0;
  }
  if(lToken == "<") {
    // check for end tag
    char lChar;
    inTokenizer.getStreamPtr()->get(lChar);
    if(lChar == '/') {
       // found end tag;
       return 0;
    }
    inTokenizer.getStreamPtr()->putback(lChar);
    // found start tag
    lNode = new XMLNode;
    lNode->parseStartTag(inTokenizer, lToken);
    if(lToken == "/") {
       // found empty tag; next token must be '>'
       inTokenizer.setWhiteSpace("");
       inTokenizer.setSingleCharTokens(">");
       if(!inTokenizer.getNextToken(lToken))
         throw Beagle_IOExceptionTokenizerM(*lNode, inTokenizer, "Unexpected eof");
       if(lToken != ">")
         throw Beagle_IOExceptionTokenizerM(*lNode, inTokenizer, "Invalid start tag");
    }
    else if(lNode->getType() == eTag) {
      XMLNode::Handle lChild;
      while((lChild = parse(inTokenizer)) != NULL) lNode->addChild(lChild);
      // test for valid end tag
      inTokenizer.setWhiteSpace("");
      inTokenizer.setSingleCharTokens(" \t\n\r>");
      if(!inTokenizer.getNextToken(lToken))
        throw Beagle_IOExceptionTokenizerM(*lNode, inTokenizer, "Unexpected eof");
      if(lToken != lNode->mValue)
        throw Beagle_IOExceptionTokenizerM(*lNode, inTokenizer, "Invalid end tag");
      // next token must be '>'
      inTokenizer.setWhiteSpace(" \t\n\r");
      inTokenizer.setSingleCharTokens(">");
      if(!inTokenizer.getNextToken(lToken))
        throw Beagle_IOExceptionTokenizerM(*lNode, inTokenizer, "Unexpected eof");
      if(lToken != ">")
        throw Beagle_IOExceptionTokenizerM(*lNode, inTokenizer, "Invalid end tag");
    }
  }
  else {
    // found a string node
    lNode = new XMLNode;
    lNode->mType = eString;
    lNode->mValue = lToken;
  }
  return lNode;
}


/*!
 *  \brief Parses the attribute list.
 *  \param inTokenizer Tokenizer to use to parse the argument list.
 *  \param outToken Ending token parsed.
 *  \throw Beagle::IOException
 */
void XMLNode::parseAttributeList(Tokenizer& inTokenizer, std::string& outToken)
{
  inTokenizer.setWhiteSpace(" \t\n\r");
  inTokenizer.setSingleCharTokens("=/>");
  // next token should be an attribute name
  if(!inTokenizer.getNextToken(outToken))
    throw Beagle_IOExceptionTokenizerM(*this, inTokenizer, "Unexpected eof");
  // parse all attributes
  while(outToken != "/" && outToken != ">")
  {
    // ok, found an attribute name!
    std::string lName = outToken;
    // next token should be '='
    inTokenizer.setSingleCharTokens("=");
    if(!inTokenizer.getNextToken(outToken))
      throw Beagle_IOExceptionTokenizerM(*this, inTokenizer, "Unexpected eof");
    if(outToken != "=")
      throw Beagle_IOExceptionTokenizerM(*this, inTokenizer, "Invalid attribute");
    inTokenizer.setSingleCharTokens("\"");
    // next token must be '"'
    if(!inTokenizer.getNextToken(outToken))
      throw Beagle_IOExceptionTokenizerM(*this, inTokenizer, "Unexpected eof");
    if(outToken != "\"")
      throw Beagle_IOExceptionTokenizerM(*this, inTokenizer, "Invalid attribute value");
    // next token is either a value or '"'
    inTokenizer.setWhiteSpace("");
    inTokenizer.setSingleCharTokens("\"");
    if(!inTokenizer.getNextToken(outToken))
      throw Beagle_IOExceptionTokenizerM(*this, inTokenizer, "Unexpected eof");
    if(outToken == "\"") {
      // value is empty string
      mAttributes[lName] = "";
    }
    else {
      mAttributes[lName] = outToken;
      inTokenizer.getNextToken(outToken);
      if(outToken != "\"")
        throw Beagle_IOExceptionTokenizerM(*this, inTokenizer, "Unexpected eof");
    }
    inTokenizer.setWhiteSpace(" \t\n\r");
    inTokenizer.setSingleCharTokens("=/>");
    if(!inTokenizer.getNextToken(outToken))
      throw Beagle_IOExceptionTokenizerM(*this, inTokenizer, "Unexpected eof");
  }
}


/*!
 *  \brief Parses start tag, assuming that token "<" has been read.
 *  \param inTokenizer Tokenizer to use to parse the start tag.
 *  \param outToken Ending token found.
 *  \throw Beagle::IOException
 */
void XMLNode::parseStartTag(Tokenizer& inTokenizer, std::string& outToken)
{
  // parse tag name
  inTokenizer.setWhiteSpace("");
  inTokenizer.setSingleCharTokens(" \t\n\r/>");
  if(!inTokenizer.getNextToken(outToken))
    throw Beagle_IOExceptionTokenizerM(*this, inTokenizer, "Unexpected eof");
  if(outToken.find_first_of(" \t\n\r/>") != std::string::npos)
    throw Beagle_IOExceptionTokenizerM(*this, inTokenizer, "Invalid start tag name");
  switch(outToken[0]) {
  case '?':
  case '!':
    if(outToken[0] == '?') mType = eDecl;
    else mType = eSpecial;
    // parse special tag
    mValue = outToken;
    inTokenizer.setSingleCharTokens(">");
    if(!inTokenizer.getNextToken(outToken))
      throw Beagle_IOExceptionTokenizerM(*this, inTokenizer, "Unexpected eof");
    if(outToken != ">") {
      mValue += outToken;
      if(!inTokenizer.getNextToken(outToken))
        throw Beagle_IOExceptionTokenizerM(*this, inTokenizer, "Unexpected eof");
    }
    break;
  default:
    // token is regular tag name
    mType = eTag;
    mValue = outToken;
    parseAttributeList(inTokenizer, outToken);
  }
}



/*!
 *  \brief Serializes the sub-tree rooted by this node.
 *  \param outStream Serialization results.
 *  \param inIndent Indentation active or not.
 */
void XMLNode::serializeXML(XMLStreamer& outStream, bool inIndent) const
{
  bool lLastChildIsTag = true;
  switch(mType)
  {
  case eDecl:
  case eSpecial:
    outStream.insertSpecialTag(getValue());
    break;
  case eTag:
    outStream.openTag(getTagName(), inIndent);
    // serialize attribute list
    for(std::map<std::string,std::string>::const_iterator i = mAttributes.begin();
        i != mAttributes.end(); ++i)
    {
      outStream.insertAttribute((*i).first, (*i).second);
    }
    // serialize child nodes
    for(XMLNode::Handle lChild = mChild; lChild != NULL; lChild = lChild->mSibling)
    {
       lChild->serializeXML(outStream, lLastChildIsTag);
       lLastChildIsTag = (lChild->getType() != eString);
    }
    // indent closing tag only if last child is a tag
    outStream.closeTag(lLastChildIsTag);
    break;
  case eString:
    outStream.insertString(getValue());
    break;
  default:
    throw Beagle_IOExceptionNodeM((*this), "Internal error: unknown node type");
  }
}



