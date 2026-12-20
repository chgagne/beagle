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
 *  https://christiangagne.net
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle/GP/Primitive.cpp
 *  \brief  Implementation of the type GP::Primitive.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  \author Matthew Walker
 */

#include "Beagle/GP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs a primitive.
 *  \param inNumberArguments Arity of the primitive, the number of children of its
 *    nodes. The default, eAny, is a placeholder for primitives whose arity is set
 *    later with setNumberArguments().
 *  \param inName Name of the primitive: XML tag of its nodes and key in the
 *    primitive sets.
 */
GP::Primitive::Primitive(unsigned int inNumberArguments, std::string inName) :
	NamedObject(inName),
	mNumberArguments(inNumberArguments)
{ }


/*!
 *  \brief Writes the node as a function call, `NAME(a,b,...)`.
 *  \param lSubTrees Expressions of the children, already deparsed, in order; their
 *    number must be the arity (checked in Debug builds only).
 *  \return The name followed by the children's expressions, separated by commas,
 *    in parentheses; `NAME()` for a terminal.
 *
 *  Used by Beagle::GP::Tree::deparse(). Primitives with an infix or a literal form
 *  (the arithmetic operators, the tokens) override it.
 */
std::string GP::Primitive::deparse(std::vector<std::string>& lSubTrees) const
{
	std::ostringstream lOSS;
	lOSS << getName() << "(";
	unsigned int lNumArgs = getNumberArguments();
	Beagle_AssertM(lNumArgs == lSubTrees.size());

	for(unsigned int i = 0; i < lNumArgs; i++) {
		lOSS << lSubTrees[i];
		if(i < lNumArgs - 1) lOSS << ",";
	}
	lOSS << ")";
	return lOSS.str();
}


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type required of an argument (strongly typed GP).
 *  \param inN Index of the argument, from 0.
 *  \param ioContext Context set to this node.
 *  \return The type_info of the value the child at \p inN must return, or NULL for
 *    any type.
 *  \throw Beagle::InternalException Always: a primitive used with typing must
 *    override this method.
 */
const std::type_info* GP::Primitive::getArgType(unsigned int /*inN*/, GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	throw Beagle::InternalException(std::string("Method 'getArgType' of class 'GP::Primitive'").append(" is called but is not properly overdefined in primitive '").append(getName()).append("'"));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type of the primitive's value (strongly typed GP).
 *  \param ioContext Context set to this node.
 *  \return The type_info of the value execute() writes, or NULL for any type.
 *  \throw Beagle::InternalException Always: a primitive used with typing must
 *    override this method.
 */
const std::type_info* GP::Primitive::getReturnType(GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	throw Beagle::InternalException(std::string("Method 'getReturnType' of class 'GP::Primitive'").append(" is called but is not properly overdefined in primitive '").append(getName()).append("'"));
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Returns the index in the tree of a child of the current node.
 *  \param inN Index of the child, from 0 (first argument).
 *  \param ioContext Context set to the parent node: the top of its call stack is the
 *    parent's index in the context's current tree.
 *  \return Index of the root of the \p inN-th child's subtree.
 *  \throw Beagle::AssertException If \p inN is not below the arity (Debug builds
 *    only).
 *
 *  Skips subtrees in the packed vector: the first child is the node after the
 *  parent, each next one is found by adding the subtree size of the previous one
 *  (see Beagle::GP::Tree). Same computation as getArgumentIndex(), public.
 */
unsigned int GP::Primitive::getChildrenNodeIndex(unsigned int inN, GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	// Checked first: mNumberArguments - 1 wraps around for a terminal.
	Beagle_AssertM(mNumberArguments > 0);
	Beagle_UpperBoundCheckAssertM(inN, mNumberArguments - 1);
	GP::Tree&    lActualTree = ioContext.getGenotype();
	unsigned int lNodeIndex = ioContext.getCallStackTop() + 1;
	for(unsigned int i = 0; i < inN; i++) lNodeIndex += lActualTree[lNodeIndex].mSubTreeSize;
	return lNodeIndex;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the weight of the primitive in a draw for a given number of arguments.
 *  \param inNumberArguments The arity asked for: an exact number, eBranch or eAny.
 *  \param ioContext Evolutionary context.
 *  \return 1 when the primitive matches the request, 0 when it does not.
 *
 *  The primitive matches eAny always, eBranch when its arity is greater than 0,
 *  and an exact number when its arity is that number. Beagle::GP::PrimitiveSet
 *  multiplies the weight by the primitive's bias; a weight of 0 excludes the
 *  primitive from the draw. Generators whose arity varies (arguments, invokers)
 *  override it.
 */
double GP::Primitive::getSelectionWeight(unsigned int inNumberArguments, GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	if(inNumberArguments == GP::Primitive::eAny)
		return 1.0;
	else if(inNumberArguments == GP::Primitive::eBranch) {
		if(mNumberArguments > 0)
			return 1.0;
		else
			return 0.0;
	} else if(inNumberArguments == mNumberArguments)
		return 1.0;
	return 0.0;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Copies the value held by the primitive (see haveValue()).
 *  \param outValue Receives the value.
 *  \throw Beagle::InternalException Always: only primitives that hold a value override
 *    this method.
 */
void GP::Primitive::getValue(Object& /*outValue*/)
{
	Beagle_StackTraceBeginM();
	throw Beagle::InternalException(std::string("Method 'getValue' of class 'GP::Primitive'").append(" is called but is not properly overdefined in primitive '").append(getName()).append("'"));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the primitive to store in a new node.
 *  \param inNumberArguments The arity asked for (an exact number, eBranch or eAny).
 *  \param ioContext Evolutionary context.
 *  \return A handle to this primitive.
 *
 *  The default shares this instance between all the nodes; generators override it
 *  to return a new instance (see the class description).
 */
GP::Primitive::Handle GP::Primitive::giveReference(unsigned int /*inNumberArguments*/,
                                                   GP::Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	return GP::Primitive::Handle(this);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether the primitive holds a value (getValue() and setValue() work).
 *  \return False; primitives that hold a value override it.
 */
bool GP::Primitive::haveValue() const
{
	Beagle_StackTraceBeginM();
	return false;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the parameters of the primitive; the default registers none.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Called by Beagle::GP::PrimitiveSet::registerParams() for each primitive of the
 *  set.
 */
void GP::Primitive::registerParams(System& /*ioSystem*/)
{ }


/*!
 *  \brief Compares two primitives by name and arity.
 *  \param inRightObj Primitive to compare with; it must be a Beagle::GP::Primitive.
 *  \return True if both primitives have the same name and the same number of
 *    arguments. Values and other attributes are not compared, unless a subclass
 *    overrides this method.
 */
bool GP::Primitive::isEqual(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const GP::Primitive& lRightPrimitive = castObjectT<const GP::Primitive&>(inRightObj);
	if((getName() != lRightPrimitive.getName()) ||
	   (mNumberArguments != lRightPrimitive.mNumberArguments)) return false;
	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether getSelectionWeight() always returns the same value for a request.
 *  \param inNumberArguments The arity asked for.
 *  \return True. Beagle::GP::PrimitiveSet builds the roulette of a request once when
 *    all its primitives are stable, and at every draw otherwise; primitives whose
 *    weight depends on the context (arguments, invokers) return false.
 */
bool GP::Primitive::isSelectionWeightStable(unsigned int /*inNumberArguments*/) const
{
	Beagle_StackTraceBeginM();
	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the node's element; the default only checks its tag.
 *  \param inIter Element of the node, named after the primitive.
 *  \param ioContext Context of the tree being read.
 *  \throw Beagle::IOException If \p inIter is not an element or its tag is not the
 *    primitive's name.
 *
 *  Called by Beagle::GP::Tree on the handle returned by giveReference(). Primitives
 *  that write attributes in writeContent() override it to read them; the children
 *  elements are read by the tree.
 */
void GP::Primitive::readWithContext(Beagle::XML::ConstIterator inIter, GP::Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	if(inIter->getType() != Beagle::XML::eData)
		throw Beagle_IOExceptionNodeM(*inIter, "tag expected!");

	if(inIter->getValue() != getName()) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected, but ";
		lOSS << "got tag <" << inIter->getValue() << "> instead!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the number of threads that will execute this primitive.
 *  \param inCount Number of threads of the coming parallel evaluations.
 *
 *  Primitives with state written during execution (terminal values, stacks) keep it in
 *  a Beagle::PerThreadT and override this method to resize it. GP::EvaluationOp calls it,
 *  through the primitive super set, before each evaluation of a deme, outside parallel
 *  regions. The default does nothing.
 */
void GP::Primitive::setNumberOfThreads(unsigned int /*inCount*/)
{ }


/*!
 *  \brief Sets the value held by the primitive (see haveValue()).
 *  \param inValue New value.
 *  \throw Beagle::InternalException Always: only primitives that hold a value override
 *    this method.
 */
void GP::Primitive::setValue(const Object& /*inValue*/)
{
	Beagle_StackTraceBeginM();
	throw Beagle::InternalException(std::string("Method 'setValue' of class 'GP::Primitive'").append(" is called but is not properly overdefined in primitive '").append(getName()).append("'"));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the value held by the primitive, for the thread of a context.
 *  \param inValue New value.
 *  \param ioContext Context of the caller, normally that of the evaluation in
 *    progress. A context bound to a thread (Beagle::Context::getThreadIndex())
 *    tells a primitive with per-thread values which slot to write without asking
 *    the OpenMP runtime.
 *  \throw Beagle::InternalException If the primitive does not override setValue()
 *    (the default calls it).
 *
 *  Called by Beagle::GP::EvaluationOp::setValue() and
 *  Beagle::Coev::GPEvaluationOp::setValue(), by name or by input slot, since
 *  4.1.0. The default calls setValue(inValue), so a primitive that holds one
 *  value for all threads needs no change; Beagle::GP::TokenT overrides it. A new
 *  virtual member: code compiled against 4.0 must be recompiled.
 */
void GP::Primitive::setInputValue(const Object& inValue, GP::Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	setValue(inValue);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks that the node's type fits its place in the tree (strongly typed GP).
 *  \param ioContext Context set to the node: its call stack holds the path from the
 *    root, the node on top.
 *  \return True if the node is valid. Without RTTI, always true.
 *  \throw Beagle::AssertException If the call stack is empty, or does not describe a
 *    path to a child of the parent (Debug builds only).
 *
 *  Called by Beagle::GP::Tree::validateSubTree() for each node. For the root, the
 *  node is valid if the tree has no root type (Beagle::GP::Tree::getRootType()
 *  returns NULL) or if getReturnType() is that type; when the tree has a root type,
 *  a NULL return type is rejected, unlike below the root. For another node, the method finds which argument of its parent the
 *  node is (by walking the parent's children), asks the parent for that
 *  argument's type with getArgType() (with the call stack temporarily popped to
 *  the parent), and accepts the node if either type is NULL or both are equal.
 *  A rejection is logged at the verbose level.
 *  The invokers (Beagle::GP::Invoker, Beagle::GP::ADF, Beagle::GP::Module) override
 *  it with their own checks and then call it.
 */
bool GP::Primitive::validate(GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
#ifdef BEAGLE_HAVE_RTTI

	Beagle_AssertM(ioContext.getCallStackSize() != 0);
	GP::Tree& lActualTree = ioContext.getGenotype();

	// If the primitive is the root of the tree, check its type is correct.
	if(ioContext.getCallStackTop() == 0) {
		const std::type_info* lTreeRootType = lActualTree.getRootType(ioContext);
		const std::type_info* lReturnType = getReturnType(ioContext);
		if((lTreeRootType == NULL) || ((lReturnType != NULL) && ((*lTreeRootType) == (*lReturnType)))) {
			// Valid.
			return true;
		} else {
			// Not valid.
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				std::string("Validation of '").append(getName()).append("' primitive failed. ").append("The primitive is at the root of the ").append(uint2ordinal(ioContext.getGenotypeIndex() + 1)).append(" tree and its type ('").append((lReturnType == NULL) ? "NULL" : lReturnType->name()).append("') does not match the type required as tree root ").append("('").append(lTreeRootType->name()).append("')."));
			return false;
		}
	}

	unsigned int lParentIndex = ioContext.getCallStackElement(ioContext.getCallStackSize() - 2);
	unsigned int lChildIndex = lParentIndex + 1;
	unsigned int lArgsIndexChild = 0;
	while(lChildIndex != ioContext.getCallStackTop()) {
		lChildIndex += lActualTree[lChildIndex].mSubTreeSize;
		Beagle_AssertM(lChildIndex < lActualTree.size());
		lArgsIndexChild++;
		Beagle_AssertM(lArgsIndexChild < lActualTree[lParentIndex].mPrimitive->getNumberArguments());
	}

	// Check that the return type of this node matches the type expected by this node's parent.
	unsigned int lActualNodeIndex = ioContext.getCallStackTop();
	ioContext.popCallStack();
	const std::type_info* lDesiredType =
		lActualTree[lParentIndex].mPrimitive->getArgType(lArgsIndexChild, ioContext);
	ioContext.pushCallStack(lActualNodeIndex);
	const std::type_info* lReturnedType = getReturnType(ioContext);
	if((lDesiredType == NULL) || (lReturnedType == NULL) || ((*lDesiredType) == (*lReturnedType))) {
		// Valid.
		return true;
	} else {
		// Not valid.
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			std::string("Validation of '").append(getName()).append("' primitive failed.").append(" The primitive is at the ").append(uint2ordinal(ioContext.getCallStackTop() + 1)).append(" node of the ").append(uint2ordinal(ioContext.getGenotypeIndex() + 1)).append(" tree and its type ('").append(lReturnedType->name()).append("') does not match the desired type ('").append(lDesiredType->name()).append("') required by its parent ('").append(lActualTree[lParentIndex].mPrimitive->getName()).append("') at the ").append(uint2ordinal(lParentIndex + 1)).append(" node of the same tree."));
		return false;
	}

#else // BEAGLE_HAVE_RTTI

	return true;

#endif // BEAGLE_HAVE_RTTI
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the primitive as an element named after it, with the attributes of
 *    writeContent() and no children.
 *  \param ioStreamer XML streamer to write the primitive into.
 *  \param inIndent Whether XML output should be indented.
 *
 *  Used by serialize(), for logs and statistics; trees write their nodes
 *  themselves (see the class description).
 */
void GP::Primitive::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag(getName(), inIndent);
	writeContent(ioStreamer, inIndent);
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the attributes of the node's element; the default writes none.
 *  \param ioStreamer XML streamer, positioned inside the open element of the node.
 *  \param inIndent Whether XML output should be indented.
 *
 *  Primitives holding per-node data (the value of an ephemeral, the index of an
 *  argument) override it, and readWithContext() to read it back.
 */
void GP::Primitive::writeContent(Beagle::XML::Streamer& /*ioStreamer*/, bool /*inIndent*/) const
{ }
