/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Lesser General Public License as
 *  published by the Free Software Foundation, version 3 of the License.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU Lesser General Public License and GNU General Public License for
 *  more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License and GNU General Public License along with this library.
 *  If not, see <http://www.gnu.org/licenses/>.
 *
 *  Contact:
 *  Christian Gagne
 *  Laboratoire de vision et systemes numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec (Quebec), Canada  G1V 0A6
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Core/BreederNode.cpp
 *  \brief  Source code of class BreederNode.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs a breeder node.
 *  \param inBreederOp Operator of the node, or NULL.
 *  \param inFirstChild First child, or NULL for a leaf.
 *  \param inNextSibling Next sibling, or NULL.
 */
BreederNode::BreederNode(PointerT<BreederOp, Operator::Handle> inBreederOp,
                         PointerT<BreederNode, Object::Handle> inFirstChild,
                         PointerT<BreederNode, Object::Handle> inNextSibling) :
	mBreederOp(inBreederOp),
	mChild(inFirstChild),
	mSibling(inNextSibling)
{ }


/*!
 *  \brief Registers the parameters of the operators of this node, its children and
 *    its next siblings.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls BreederOp::registerParams() on this node's operator (logging its name at
 *  trace level), then registerParams() on the first child and on the next sibling,
 *  so that the subtrees of all the following siblings are covered. The
 *  operators' registered flags are not checked or set here.
 */
void BreederNode::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	if(mBreederOp != NULL) {
		Beagle_AddToLogBufferM(
			ioSystem.getLogger(),
			Beagle::Logger::eTrace,
			std::string("Initializing operator '") + mBreederOp->getName() + "'");
		mBreederOp->registerParams(ioSystem);
	}
	if(mChild != NULL) mChild->registerParams(ioSystem);
	if(mSibling != NULL) mSibling->registerParams(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the operators of this node, its children and its next siblings.
 *  \param ioSystem System of the evolution.
 *
 *  Same traversal as registerParams(), calling BreederOp::init(). Called after the
 *  configuration has been read, so the operators see the final parameter values.
 */
void BreederNode::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	if(mBreederOp != NULL) {
		Beagle_LogTraceM(
			ioSystem.getLogger(),
			std::string("Calling post-initialization hook of operator '") +
				mBreederOp->getName() + "'");
		mBreederOp->init(ioSystem);
	}
	if(mChild != NULL) mChild->init(ioSystem);
	if(mSibling != NULL) mSibling->init(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Always throws: a breeder node needs the system's factory to be read.
 *  \param inIter Ignored.
 *  \throw Beagle::InternalException Always; use readWithSystem() instead.
 */
void BreederNode::read(Beagle::XML::ConstIterator)
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("read", "BreederNode", getName());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads this node and its subtree from the element of its operator.
 *  \param inIter Element of the node's operator, such as `<SelectTournamentOp/>`.
 *  \param ioSystem System whose factory creates the operators.
 *  \throw Beagle::IOException If an element names a type unknown to the factory, or
 *    a type that is not a Beagle::BreederOp (checked in every build).
 *
 *  The node is cleared (no operator, no child, no sibling). If \p inIter is an
 *  element, a new operator is allocated from the factory under the element name,
 *  reads the element with its own readWithSystem() (under the name as written, so
 *  that the operator's check of its tag accepts a legacy type name), and is then renamed with the current type
 *  name (Factory::resolveTypeName()). Each child element then becomes a child node,
 *  appended at the end of the chain of children, and is read recursively. Text and
 *  comment children are skipped. The next sibling of this node is set by the
 *  caller.
 */
void BreederNode::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	setBreederOp(NULL);
	setFirstChild(NULL);
	setNextSibling(NULL);

	if(inIter->getType() == Beagle::XML::eData) {
		std::string       lOpName = inIter->getValue();
		Allocator::Handle lOpAlloc = ioSystem.getFactory().getAllocator(lOpName);
		if(lOpAlloc == NULL) {
			std::ostringstream lOSS;
			lOSS << "Operator named '" << lOpName << "' is unknown to the object factory!";
			throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
		}
		// Checked here: castHandleT does not check the type in a Release build.
		Object::Handle lObject = lOpAlloc->allocate();
		if(dynamic_cast<BreederOp*>(lObject.getPointer()) == NULL) {
			std::ostringstream lOSS;
			lOSS << "Operator '" << lOpName << "' is not a breeder operator!";
			throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
		}
		mBreederOp = castHandleT<BreederOp>(lObject);
		mBreederOp->setName(lOpName);
		mBreederOp->readWithSystem(inIter, ioSystem);
		// Read under the name as written, keep the current name
		mBreederOp->setName(ioSystem.getFactory().resolveTypeName(lOpName));
	}

	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if(lChild->getType() == Beagle::XML::eData) {
			std::string       lOpName = lChild->getValue();
			Allocator::Handle lOpAlloc = ioSystem.getFactory().getAllocator(lOpName);
			if(lOpAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "Operator named '" << lOpName << "' is unknown to the object factory!";
				throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
			}

			// Checked here: castHandleT does not check the type in a Release build.
			Object::Handle lObject = lOpAlloc->allocate();
			if(dynamic_cast<BreederOp*>(lObject.getPointer()) == NULL) {
				std::ostringstream lOSS;
				lOSS << "Operator '" << lOpName << "' is not a breeder operator!";
				throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
			}
			PointerT<BreederOp, Operator::Handle> lOp = castHandleT<BreederOp>(lObject);
			lOp->setName(ioSystem.getFactory().resolveTypeName(lOpName));
			if(getFirstChild() == NULL) {
				setFirstChild(new BreederNode(lOp));
				getFirstChild()->readWithSystem(lChild, ioSystem);
			} else {
				PointerT<BreederNode, Object::Handle> lBreederChild;
				for(lBreederChild = getFirstChild(); lBreederChild->getNextSibling() != NULL;
				    lBreederChild = lBreederChild->getNextSibling());
				lBreederChild->setNextSibling(new BreederNode(lOp));
				lBreederChild->getNextSibling()->readWithSystem(lChild, ioSystem);
			}
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes this node and its children (not its siblings) as XML.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 *
 *  Opens the element of the operator (its name), writes the operator's attributes
 *  and content with BreederOp::writeContent(), writes each child node in order,
 *  and closes the element. A node without operator writes only its children.
 *  The parent writes the siblings, so that they appear at the same level.
 */
void BreederNode::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	if(mBreederOp != NULL) {
		ioStreamer.openTag(mBreederOp->getName(), inIndent);
		mBreederOp->writeContent(ioStreamer, inIndent);
	}
	for(BreederNode::Handle lChild = getFirstChild(); lChild != NULL;
	    lChild = lChild->getNextSibling()) {
		lChild->write(ioStreamer, inIndent);
	}
	if(mBreederOp != NULL) ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
