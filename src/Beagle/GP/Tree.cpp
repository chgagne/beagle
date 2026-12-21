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
 *  \file   Beagle/GP/Tree.cpp
 *  \brief  Implementation of the types GP::Node and GP::Tree.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

#include <algorithm>
#include <exception>

using namespace Beagle;


/*!
 *  \brief Constructs a node.
 *  \param inPrimitive Primitive of the node; NULL for an empty node.
 *  \param inSubTreeSize Number of nodes of the subtree rooted at this node, this
 *    node included (1 for a terminal); 0 for a node not yet placed in a tree.
 */
GP::Node::Node(const GP::Primitive::Handle& inPrimitive, unsigned int inSubTreeSize) :
	mPrimitive(inPrimitive),
	mSubTreeSize(inSubTreeSize)
{ }


/*!
 *  \brief Compares two nodes.
 *  \param inRightNode Node to compare with.
 *  \return True if both nodes hold the same primitive object (the same handle,
 *    not merely equal primitives) and the same subtree size.
 */
bool GP::Node::operator==(const GP::Node& inRightNode) const
{
	Beagle_StackTraceBeginM();
	return (mPrimitive == inRightNode.mPrimitive) && (mSubTreeSize == inRightNode.mSubTreeSize);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Constructs a tree.
 *  \param inSize Number of nodes, all empty (NULL primitive, subtree size 0); an
 *    initialization operator fills them.
 *  \param inPrimitiveSetIndex Index of the tree's primitive set in the system's
 *    Beagle::GP::PrimitiveSuperSet; UINT_MAX means not yet chosen.
 *  \param inNumberArguments Arity of the tree when it is used as an ADF; 0 for a
 *    main tree.
 */
GP::Tree::Tree(unsigned int inSize,
               unsigned int inPrimitiveSetIndex,
               unsigned int inNumberArguments) :
#ifdef BEAGLE_HAVE_RTTI
	std::vector<Node>(inSize),
	mPrimitiveSetIndex(inPrimitiveSetIndex),
	mNumberArguments(inNumberArguments),
	mRootType(NULL)
#else // BEAGLE_HAVE_RTTI
	std::vector<Node>(inSize),
	mPrimitiveSetIndex(inPrimitiveSetIndex),
	mNumberArguments(inNumberArguments)
#endif // BEAGLE_HAVE_RTTI
{ }


/*!
 *  \brief Makes this tree a copy of another one.
 *  \param inOriginal Tree to copy; must be a Beagle::GP::Tree.
 *  \param ioSystem Unused.
 *
 *  Copies the nodes (the primitive handles, not the primitives), the primitive set
 *  index, the number of arguments and the required root type.
 */
void GP::Tree::copy(const Member& inOriginal, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	const GP::Tree& lOriginal = castObjectT<const GP::Tree&>(inOriginal);
	(*this) = lOriginal;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether an existing tree may be overwritten by a copy (see
 *    Beagle::Member::canCopyInPlace()).
 *  \return False: GP trees are not copied in place, and GP individuals are
 *    not recycled by the breeding loops.
 *
 *  copy() overwrites the whole tree, so a copy in place would give the same
 *  values, but it is slower in a parallel breeding: overwriting the nodes
 *  releases the handles of the old primitives in the breeding threads, and the
 *  primitives of a set are shared by every tree, so their reference counts are
 *  written by all threads at once (on the parity example at 6 threads, this
 *  was slower than freeing the replaced individuals on the main thread).
 *  Copies of trees are allocated anew, as in 4.0.0.
 */
bool GP::Tree::canCopyInPlace() const
{
	return false;
}


/*!
 *  \brief Writes the tree as an expression in C-like syntax.
 *  \return The expression, built by Beagle::GP::Primitive::deparse() of each node
 *    from the expressions of its children. The default writes the primitive's
 *    name and its children's expressions in parentheses, for example
 *    `ADD(X(),MUL(X(),X()))`; primitives may override it.
 */
std::string GP::Tree::deparse() const
{
	Beagle_StackTraceBeginM();
	std::string                   lResult;
	[[maybe_unused]] unsigned int lSizeSubTree = deparseSubTree(lResult, 0);
	Beagle_AssertM(lSizeSubTree == size());
	return lResult;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the subtree rooted at a node as an expression (see deparse()).
 *  \param outResult Receives the expression of the subtree.
 *  \param inN Index of the subtree's root node.
 *  \return Number of nodes of the subtree, checked against the stored size in
 *    Debug builds.
 */
unsigned int GP::Tree::deparseSubTree(std::string& outResult, unsigned int inN) const
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(inN < size());
	unsigned int             lNumberArguments = (*this)[inN].mPrimitive->getNumberArguments();
	std::vector<std::string> lSubTrees;
	lSubTrees.resize(lNumberArguments);
	unsigned int lSubTreeSize = 1;
	for(unsigned int i = 0; i < lNumberArguments; ++i) {
		lSubTreeSize += deparseSubTree(lSubTrees[i], (lSubTreeSize + inN));
	}
	Beagle_AssertM(lSubTreeSize == (*this)[inN].mSubTreeSize);
	outResult = (*this)[inN].mPrimitive->deparse(lSubTrees);
	return lSubTreeSize;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Recomputes the subtree sizes of a subtree from the primitives' arities.
 *  \param inNodeIndex Index of the subtree's root node; by default 0, the whole tree.
 *  \return Number of nodes of the subtree.
 *
 *  Walks the subtree in prefix order and sets the `mSubTreeSize` of every node,
 *  using only Beagle::GP::Primitive::getNumberArguments(). Operators that splice
 *  nodes into the vector call it to repair the sizes; the primitives must be in
 *  place and form a complete subtree from \p inNodeIndex.
 */
unsigned int GP::Tree::fixSubTreeSize(unsigned int inNodeIndex)
{
	Beagle_StackTraceBeginM();
	// Check if this is a terminal
	const unsigned int lNumArgs =
		(*this)[inNodeIndex].mPrimitive->getNumberArguments();
	if(lNumArgs == 0) {
		// This is a terminal
		(*this)[inNodeIndex].mSubTreeSize = 1;
		return 1;
	} else {
		// This is a branch
		// Loop through the args, correcting each of those
		unsigned int lSubTreeSize = 1;
		unsigned int lNodeIndex = inNodeIndex + 1;
		for(unsigned int i = 0; i < lNumArgs; i++) {
			const unsigned int lThisSubTreeSize = fixSubTreeSize(lNodeIndex);
			lSubTreeSize += lThisSubTreeSize;
			lNodeIndex += lThisSubTreeSize;
		}
		(*this)[inNodeIndex].mSubTreeSize = lSubTreeSize;
		return lSubTreeSize;
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the tree's primitive set.
 *  \param ioContext Context giving access to the system.
 *  \return The primitive set at index getPrimitiveSetIndex() of the system's
 *    component `GP-PrimitiveSuperSet`.
 *  \throw Beagle::RunTimeException If the system has no primitive super set.
 *
 *  The index is checked against the super set's size in Debug builds only.
 */
GP::PrimitiveSet& GP::Tree::getPrimitiveSet(GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	GP::PrimitiveSuperSet::Handle lSuperSet =
		castHandleT<GP::PrimitiveSuperSet>(ioContext.getSystem().getComponent("GP-PrimitiveSuperSet"));
	if(lSuperSet == NULL) {
		throw Beagle_RunTimeExceptionM("There should be a GP::PrimitiveSuperSet component in the system!");
	}
	Beagle_AssertM(mPrimitiveSetIndex < lSuperSet->size());
	return *(*lSuperSet)[mPrimitiveSetIndex];
	Beagle_StackTraceEndM();
}


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type the tree's root must return (strongly typed GP).
 *  \param ioContext Context giving access to the system.
 *  \return The type set with setRootType() if any; otherwise the root type of the
 *    tree's primitive set, which is NULL when the set does not constrain it.
 *  \throw Beagle::RunTimeException If no type was set and the system has no
 *    primitive super set.
 *
 *  The lookup in the super set runs inside an OpenMP critical section, so it can
 *  be called from several threads; the result is not cached.
 */
const std::type_info* GP::Tree::getRootType(GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	const std::type_info* lType = mRootType;
	std::exception_ptr    lException;
	// An exception must not leave an OpenMP critical section (a structured block): it
	// is caught and rethrown after the block, as in GP::PrimitiveSet::select.
#pragma omp critical(Beagle_Tree_RootType)
	{
		try {
			if(mRootType == NULL) {
				GP::PrimitiveSuperSet::Handle lSuperSet =
					castHandleT<GP::PrimitiveSuperSet>(ioContext.getSystem().getComponent("GP-PrimitiveSuperSet"));
				if(lSuperSet == NULL) {
					throw Beagle_RunTimeExceptionM("There should be a GP::PrimitiveSuperSet component in the system");
				}
				lType = (*lSuperSet)[mPrimitiveSetIndex]->getRootType();
			}
		} catch(...) {
			lException = std::current_exception();
		}
	}
	if(lException) std::rethrow_exception(lException);
	return lType;
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Returns the number of nodes of the tree.
 *  \return The number of nodes, the size used by the size statistics and limits.
 */
unsigned int GP::Tree::getSize() const
{
	Beagle_StackTraceBeginM();
	return size();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the depth of a subtree.
 *  \param inNodeIndex Index of the subtree's root node; by default 0, the whole tree.
 *  \return Number of levels of the subtree: 1 for a single node, 0 for an empty
 *    tree. This is the depth bounded by `gp.tree.maxdepth`.
 *  \throw Beagle::AssertException If \p inNodeIndex is out of range (Debug builds).
 *
 *  \par Algorithm
 *  One pass over the nodes of the subtree in prefix order, without recursion
 *  (since 4.1.0; 4.0.0 recursed once per level). A stack holds the end index
 *  (index + `mSubTreeSize`) of each subtree that contains the current node. At
 *  node \e i, the subtrees that end at or before \e i are popped; the node's
 *  subtree is then pushed, and the stack height is the node's depth in the
 *  subtree. The result is the largest height reached. Only the subtree sizes
 *  are read, not the arities of the primitives: they must be consistent (see
 *  the class description). The stack lives on the C++ stack up to 64 levels and
 *  in a std::vector beyond.
 */
unsigned int GP::Tree::getTreeDepth(unsigned int inNodeIndex) const
{
	Beagle_StackTraceBeginM();
	// Check if there aren't any nodes in the tree
	if(size() == 0) return 0;

	Beagle_UpperBoundCheckAssertM(static_cast<long>(inNodeIndex), static_cast<long>(size()) - 1);
	const unsigned int        lEnd = inNodeIndex + (*this)[inNodeIndex].mSubTreeSize;
	unsigned int              lBuffer[64];
	std::vector<unsigned int> lLarge; // Used once the subtree is deeper than 64 levels.
	unsigned int*             lStack = lBuffer;
	unsigned int              lCapacity = 64;
	unsigned int              lTop = 0;
	unsigned int              lDepth = 0;
	for(unsigned int i = inNodeIndex; i < lEnd; ++i) {
		while((lTop > 0) && (lStack[lTop - 1] <= i)) --lTop;
		if(lTop == lCapacity) {
			lCapacity *= 2;
			if(lStack == lBuffer) {
				lLarge.assign(lBuffer, lBuffer + lTop);
			}
			lLarge.resize(lCapacity);
			lStack = lLarge.data();
		}
		lStack[lTop++] = i + (*this)[i].mSubTreeSize;
		if(lTop > lDepth) lDepth = lTop;
	}
	return lDepth;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type name of the genotype.
 *  \return `GP-Tree`, the value of the `type` attribute in XML and the tree's
 *    name in the factory.
 */
const std::string& GP::Tree::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("GP-Tree");
	return lType;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Exchanges two nodes of the vector.
 *  \param inI Index of the first node.
 *  \param inJ Index of the second node.
 *  \throw Beagle::AssertException If an index is out of range (Debug builds).
 *
 *  This is the gene swap of Beagle::Genotype: it moves whole nodes, with their
 *  stored subtree sizes, and does not keep the tree structure valid unless both
 *  nodes root subtrees of the same shape. GP operators do not use it.
 */
void GP::Tree::swap(unsigned int inI, unsigned int inJ)
{
	Beagle_StackTraceBeginM();
	Beagle_UpperBoundCheckAssertM(static_cast<long>(inI), static_cast<long>(size()) - 1);
	Beagle_UpperBoundCheckAssertM(static_cast<long>(inJ), static_cast<long>(size()) - 1);
	std::swap((*this)[inI], (*this)[inJ]);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Executes the tree and stores its result.
 *  \param outResult Datum that receives the value of the root primitive; its type
 *    must be the one the root primitive writes.
 *  \param ioContext GP context; its individual must be the one that holds this tree.
 *  \throw Beagle::ObjectException If the tree is empty, or is not one of the trees
 *    of the context's individual.
 *  \throw Beagle::RunTimeException If the context's individual handle is NULL.
 *  \throw Beagle::GP::MaxNodesExecutionException If more nodes are executed than the
 *    context allows.
 *  \throw Beagle::GP::MaxTimeExecutionException If the execution takes longer than
 *    the context allows.
 *
 *  Points the context at this tree (genotype index and handle), resets the
 *  context's node counter, resets its execution timer when a time limit is set
 *  (since 4.1.0, not otherwise; see Beagle::GP::Individual::run()), pushes the
 *  root on the call stack and executes the root primitive, which executes its
 *  children as it needs them.
 *  The genotype index and handle of the context are restored when the method
 *  returns; when the execution throws, they still point at this tree.
 *  Beagle::GP::Individual::run(), which evaluation operators usually call,
 *  performs the same steps on the individual's first tree.
 */
void GP::Tree::interpret(GP::Datum& outResult, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(empty()) throw Beagle_ObjectExceptionM("Could not interpret, tree is empty!");
	GP::Individual::Handle lIndiv = ioContext.getIndividualHandle();
	if(lIndiv == NULL)
		throw Beagle_RunTimeExceptionM(std::string("GP::Tree::interpret(): The handle to the current ") +
		                               std::string("individual is NULL. This handle is obtained from the Context. The most likely ") +
		                               std::string("cause of this error is that the Context has not been set correctly. Consider ") +
		                               std::string("Context::setIndividualHandle()."));

	// Check that this tree is part of the individual specified in the Context
	unsigned int lTreeIndex = 0;
	for(; lTreeIndex < lIndiv->size(); lTreeIndex++) {
		if(this == (*lIndiv)[lTreeIndex].getPointer()) break;
	}
	if(lTreeIndex == lIndiv->size())
		throw Beagle_ObjectExceptionM("Interpreted tree is not in the actual individual of the context!");

	Tree::Handle lOldTreeHandle = ioContext.getGenotypeHandle();
	unsigned int lOldTreeIndex = ioContext.getGenotypeIndex();
	ioContext.setGenotypeIndex(lTreeIndex);
	ioContext.setGenotypeHandle(Handle(this));
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Interpreting the ") + uint2ordinal(lTreeIndex + 1) +
			std::string(" tree of the ") + uint2ordinal(ioContext.getIndividualIndex() + 1) +
			std::string(" individual"));
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioContext.getGenotype());
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Executing the tree root node '") + (*this)[0].mPrimitive->getName() + "'");
	ioContext.setNodesExecutionCount(0);
	ioContext.incrementNodesExecuted();
	// The timer is read only when a time limit is set (GP::Context::checkExecutionTime()).
	if(ioContext.getAllowedExecutionTime() > 0.0) ioContext.getExecutionTimer().reset();
	ioContext.pushCallStack(0);
	(*this)[0].mPrimitive->execute(outResult, ioContext);
	ioContext.popCallStack();
	ioContext.checkExecutionTime();
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Result of executing the ") + uint2ordinal(ioContext.getGenotypeIndex() + 1) +
			std::string(" tree: ") + outResult.serialize());
	ioContext.setGenotypeIndex(lOldTreeIndex);
	ioContext.setGenotypeHandle(lOldTreeHandle);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Compares two trees node by node.
 *  \param inRightObj Tree to compare with; must be a Beagle::GP::Tree.
 *  \return True if both trees have the same number of nodes and their nodes are
 *    equal (see Beagle::GP::Node::operator==): the same primitive objects and the
 *    same subtree sizes. Two trees with equal ephemeral values held in different
 *    primitive objects compare unequal. The primitive set index and the number of
 *    arguments are not compared.
 */
bool GP::Tree::isEqual(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const GP::Tree& lRightTree = castObjectT<const GP::Tree&>(inRightObj);
	if(size() != lRightTree.size()) return false;
	return std::equal(begin(), end(), lRightTree.begin());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the tree from a `Genotype` element.
 *  \param inIter Iterator on the `Genotype` element (see the class description
 *    for the format).
 *  \param ioContext Context of the read; must be a Beagle::GP::Context. Its
 *    genotype index gives the primitive set when `primitSetId` is absent.
 *  \throw Beagle::IOException If the element is not a `Genotype`, its `type` is
 *    not `GP-Tree`, it has no child element, a node names no primitive of the
 *    tree's primitive set, or a node's child count differs from its primitive's
 *    arity.
 *  \throw Beagle::RunTimeException If the system has no primitive super set, or
 *    the primitive set index is out of range.
 *
 *  Replaces the content of the tree. Each node is created with
 *  Beagle::GP::Primitive::giveReference() and then reads its own attributes
 *  (for example an ephemeral constant's value); the system's randomizer is left
 *  as it was. Nodes written under a legacy name declared with
 *  Beagle::GP::PrimitiveSet::addAlias() are read with the current primitive.
 */
void GP::Tree::readWithContext(Beagle::XML::ConstIterator inIter, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();

	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Genotype")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Genotype> expected!");
	}
	std::string lGenotypeType = inIter->getAttribute("type");
	if((lGenotypeType.empty() == false) && (lGenotypeType != getType())) {
		std::ostringstream lOSS;
		lOSS << "type given '" << lGenotypeType << "' mismatch type of the genotype '";
		lOSS << getType() << "'!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}

	// Get reference to primitive super set
	GP::Context&                  lGPContext = castObjectT<GP::Context&>(ioContext);
	GP::PrimitiveSuperSet::Handle lSuperSet =
		castHandleT<GP::PrimitiveSuperSet>(ioContext.getSystem().getComponent("GP-PrimitiveSuperSet"));
	if(lSuperSet == NULL) {
		throw Beagle_RunTimeExceptionM("There should be a GP::PrimitiveSuperSet component in the system");
	}

	// Get primitive set index
	std::string lPrimitiveSetIndexText = inIter->getAttribute("primitSetId");
	if(lPrimitiveSetIndexText.empty()) {
		// No primitive set index was specified.  This must be an old
		// tree.  Assume index is equal to tree's index
		unsigned int lGenotypeIndex = ioContext.getGenotypeIndex();
		if(lGenotypeIndex >= lSuperSet->size()) {
			std::ostringstream lOSS;
			lOSS << "In GP::Tree::readWithContext(): The ";
			lOSS << "'primitSetId' attribute was missing from an individual's genotype. ";
			lOSS << "It would normally be assumed that such a tree was to be mapped to the ";
			lOSS << "primitive set of the same index as the genotype. In this case that would ";
			lOSS << "result in an incorrect mapping because there are not enough primitive sets ";
			lOSS << "in the System. Perhaps this individual was not intended to be read with the ";
			lOSS << "current set of primitive sets?";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		setPrimitiveSetIndex(lGenotypeIndex);
	} else {
		// primitiveSetIndex is a valid attribute.
		unsigned int lPrimitiveSetIndex = str2uint(lPrimitiveSetIndexText);
		if(lPrimitiveSetIndex >= lSuperSet->size()) {
			std::ostringstream lOSS;
			lOSS << "In GP::Tree::readWithContext(): The 'primitSetId' ";
			lOSS << "attribute contained the value '" << lPrimitiveSetIndexText;
			lOSS << "' which was read as the number '" << lPrimitiveSetIndex;
			lOSS << "'. This value is incorrect as there are not enough primitive sets in the ";
			lOSS << "System. Perhaps this individual was not intended to be read with the current ";
			lOSS << "set of primitive sets?";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		setPrimitiveSetIndex(lPrimitiveSetIndex);
	}

	// Get numberArguments attribute
	std::string lNumberArgumentsText = inIter->getAttribute("nbArgs");
	if(lNumberArgumentsText.empty()) {
		// numberArguments attribute wasn't defined.  This must be an old
		// tree.  Assume the number of arguments is zero.
		setNumberArguments(0);
	} else {
		// numberArguments is a valid attribute.
		setNumberArguments(str2uint(lNumberArgumentsText));
	}

	// Get size attribute and reserve size accordingly
	std::string lSizeText = inIter->getAttribute("size");
	if(lSizeText.empty() == false) reserve(str2uint(lSizeText));

	Beagle::XML::ConstIterator lChild = inIter->getFirstChild();
	if(!lChild) throw Beagle_IOExceptionNodeM(*inIter, "expected a XML tag for the GP tree!");
	if(lChild->getType() != Beagle::XML::eData)
		throw Beagle_IOExceptionNodeM(*lChild, "expected a XML tag for the GP tree!");

	clear();
	readSubTree(lChild, lGPContext);

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Result of reading tree:"));

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		*this);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads one node element and its descendants, appending them to the tree.
 *  \param inIter Iterator on the node's element.
 *  \param ioContext GP context of the read.
 *  \return Number of nodes read (the subtree size).
 *  \throw Beagle::IOException If the element names no primitive of the tree's
 *    primitive set, or its number of child elements differs from the primitive's
 *    arity.
 *  \throw Beagle::RunTimeException If the system has no primitive super set or an
 *    empty one, the tree's primitive set index is out of range, or a primitive
 *    returns a NULL reference.
 */
unsigned int GP::Tree::readSubTree(Beagle::XML::ConstIterator inIter, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();

	if(inIter->getType() != Beagle::XML::eData)
		throw Beagle_IOExceptionNodeM(*inIter, "tag expected!");

	GP::PrimitiveSuperSet::Handle lSuperSet =
		castHandleT<GP::PrimitiveSuperSet>(ioContext.getSystem().getComponent("GP-PrimitiveSuperSet"));
	if(lSuperSet == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("There are no primitive super sets in the ") +
		                               std::string("System. GP evolution is probably badly configured. ") +
		                               std::string("For more help, see the examples provided with Beagle."));
	}
	if(lSuperSet->empty()) {
		throw Beagle_RunTimeExceptionM(std::string("There are no primitive sets in the primitive ") +
		                               std::string("super set. Consider Beagle::GP::PrimitiveSuperSet::insert() and Beagle::") +
		                               std::string("GP::PrimitiveSet. For more help, see the examples provided with Beagle."));
	}

	unsigned int lPrimitiveSetIndex = getPrimitiveSetIndex();
	if(lPrimitiveSetIndex >= lSuperSet->size()) {
		throw Beagle_RunTimeExceptionM(std::string("While attempting to read a tree, the ") +
		                               std::string("primitiveSetIndex of the tree was discovered to be larger than the number of ") +
		                               std::string("PrimitiveSets in the PrimitiveSuperSet. This tree can only be read when there ") +
		                               std::string("are sufficient PrimitiveSets in the super set."));
	}
	GP::PrimitiveSet::Handle lPrimitiveSet = (*lSuperSet)[lPrimitiveSetIndex];

	GP::Primitive::Handle lPrimitive = lPrimitiveSet->getPrimitiveByName(inIter->getValue());
	if(lPrimitive == NULL) {
		std::ostringstream lOSS;
		lOSS << "no primitive named '" << inIter->getValue();
		lOSS << "' found in the primitive set";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	unsigned int lNodeIdx = size();

	unsigned int lNbArgs = 0;
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if(lChild->getType() == Beagle::XML::eData) ++lNbArgs;
	}
	// A generator primitive (an ephemeral without value, a generic argument or
	// invoker) draws a value, an index or a callee in giveReference(); the read
	// below replaces it. The randomizer is put back as it was, so that reading a
	// tree (a restart from a milestone, a migration) does not move the stream.
	Beagle::Randomizer&   lRandomizer = ioContext.getSystem().getRandomizer();
	const Randomizer      lRandomizerBefore = lRandomizer;
	GP::Primitive::Handle lNewReference = lPrimitive->giveReference(lNbArgs, ioContext);
	lRandomizer = lRandomizerBefore;
	if(lNewReference == NULL) {
		std::ostringstream lOSS;
		lOSS << "While reading a subtree, a primitive (named '";
		lOSS << inIter->getValue() << "') gave an unexpected NULL reference.";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	push_back(Node(lNewReference, 0));
	if(lPrimitive->getName() == inIter->getValue()) {
		(*this)[lNodeIdx].mPrimitive->readWithContext(inIter, ioContext);
	} else {
		// The tag is a legacy name (GP::PrimitiveSet::addAlias()): the primitive reads a
		// copy of the element (its attributes, without children) under its current name.
		Beagle::XML::Node                 lRenamed(lPrimitive->getName(), Beagle::XML::eData);
		const Beagle::XML::AttributeList& lAttributes = inIter->getAttributes();
		for(Beagle::XML::AttributeList::const_iterator lAttr = lAttributes.begin(); lAttr != lAttributes.end(); ++lAttr)
			lRenamed.setAttribute(lAttr->first, lAttr->second);
		(*this)[lNodeIdx].mPrimitive->readWithContext(Beagle::XML::ConstIterator(&lRenamed), ioContext);
	}

	unsigned int lSubTreeSize = 1;
	unsigned int lNbrGPChild = 0;
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if(lChild->getType() == Beagle::XML::eData) {
			lSubTreeSize += readSubTree(lChild, ioContext);
			++lNbrGPChild;
		}
	}
	if(lNbrGPChild != (*this)[lNodeIdx].mPrimitive->getNumberArguments()) {
		std::ostringstream lOSS;
		lOSS << "number of arguments stated by the GP primitives (";
		lOSS << (*this)[lNodeIdx].mPrimitive->getNumberArguments();
		lOSS << ") mismatch the number of arguments read for the GP node (";
		lOSS << lNbrGPChild << ")!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	(*this)[lNodeIdx].mSubTreeSize = lSubTreeSize;
	return lSubTreeSize;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the context's call stack to the path from the root to a node.
 *  \param inNodeIndex Index of the node.
 *  \param ioContext GP context whose call stack is replaced.
 *  \throw Beagle::RunTimeException If \p inNodeIndex is not a node of the tree.
 *
 *  After the call, the call stack holds the indices of the root, then of each
 *  ancestor down to the node, which is on top; its size is the node's depth.
 *  Operators use it before validating or replacing a subtree.
 */
void GP::Tree::setContextToNode(unsigned int inNodeIndex, GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	if(inNodeIndex >= size()) {
		throw Beagle_RunTimeExceptionM(std::string("In GP::Tree::setContextToNode(): Failed to set ") +
		                               std::string("the context to the ") + uint2ordinal(inNodeIndex + 1) +
		                               std::string(" node because there are only ") + uint2str(size()) +
		                               std::string(" nodes in this tree."));
	}
	ioContext.emptyCallStack();
	unsigned int lIndex = 0;
	ioContext.pushCallStack(lIndex);
	while(lIndex < inNodeIndex) {
		unsigned int lChildIndex = lIndex + 1;
		unsigned int lArgument = 0;
		for(; lArgument < (*this)[lIndex].mPrimitive->getNumberArguments(); lArgument++) {
			if((lChildIndex + (*this)[lChildIndex].mSubTreeSize) > inNodeIndex) break;
			lChildIndex += (*this)[lChildIndex].mSubTreeSize;
		}
		Beagle_AssertM(lArgument < (*this)[lIndex].mPrimitive->getNumberArguments());
		Beagle_AssertM(lChildIndex < size());
		lIndex = lChildIndex;
		ioContext.pushCallStack(lIndex);
	}
	Beagle_AssertM(lIndex == inNodeIndex);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks that every node of a subtree accepts its position.
 *  \param inNodeIndex Index of the subtree's root node; it must be on top of the
 *    context's call stack (see setContextToNode()).
 *  \param ioContext GP context; its call stack is used and left as it was.
 *  \return True if Beagle::GP::Primitive::validate() accepts every node of the
 *    subtree, false at the first node that refuses (logged at the verbose level).
 *  \throw Beagle::AssertException If the index is out of range or is not the top
 *    of the call stack (Debug builds).
 *
 *  Primitives validate their position from the call stack: strongly typed
 *  primitives check the types expected by their parent, modules check that they
 *  are not nested in themselves.
 */
bool GP::Tree::validateSubTree(unsigned int inNodeIndex, GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(inNodeIndex < size());
	Beagle_AssertM(inNodeIndex == ioContext.getCallStackTop());
	if((*this)[inNodeIndex].mPrimitive->validate(ioContext) == false) {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			std::string("Subtree validation failed because the primitive ('") +
				(*this)[inNodeIndex].mPrimitive->getName() + std::string("', ") +
				uint2ordinal(inNodeIndex + 1) + std::string(" node) failed validation."));
		return false;
	}
	unsigned int lChildNodeIndex = inNodeIndex + 1;
	for(unsigned int i = 0; i < (*this)[inNodeIndex].mPrimitive->getNumberArguments(); i++) {
		ioContext.pushCallStack(lChildNodeIndex);
		bool lChildValidation = validateSubTree(lChildNodeIndex, ioContext);
		ioContext.popCallStack();
		if(lChildValidation == false) return false;
		lChildNodeIndex += (*this)[lChildNodeIndex].mSubTreeSize;
	}
	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the attributes and nodes of the `Genotype` element.
 *  \param ioStreamer Streamer positioned inside the open `Genotype` element.
 *  \param inIndent Whether the node elements are indented.
 *
 *  Writes `size`, `depth`, `primitSetId` and `nbArgs`, then the nodes in prefix
 *  order, each as an element named after its primitive (see the class
 *  description). An empty tree has no node element.
 */
void GP::Tree::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.insertAttribute("size", uint2str(size()));
	ioStreamer.insertAttribute("depth", uint2str(getTreeDepth()));
	ioStreamer.insertAttribute("primitSetId", uint2str(getPrimitiveSetIndex()));
	ioStreamer.insertAttribute("nbArgs", uint2str(getNumberArguments()));
	if(size() > 0) {
		[[maybe_unused]] unsigned int lSizeSubTree = writeSubTree(ioStreamer, 0, inIndent);
		Beagle_AssertM(lSizeSubTree == size());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the element of one node and of its descendants.
 *  \param ioStreamer Streamer to write to.
 *  \param inN Index of the subtree's root node.
 *  \param inIndent Whether the elements are indented.
 *  \return Number of nodes written (the subtree size).
 *  \throw Beagle::AssertException If the count differs from the stored subtree size
 *    (Debug builds).
 */
unsigned int GP::Tree::writeSubTree(Beagle::XML::Streamer& ioStreamer,
                                    unsigned int           inN,
                                    bool                   inIndent) const
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(inN < size());
	unsigned int lNumberArguments = (*this)[inN].mPrimitive->getNumberArguments();
	ioStreamer.openTag((*this)[inN].mPrimitive->getName(), inIndent);
	(*this)[inN].mPrimitive->writeContent(ioStreamer, inIndent);
	unsigned int lSubTreeSize = 1;
	for(unsigned int i = 0; i < lNumberArguments; ++i) {
		lSubTreeSize += writeSubTree(ioStreamer, (lSubTreeSize + inN), inIndent);
	}
	Beagle_AssertM(lSubTreeSize == (*this)[inN].mSubTreeSize);
	ioStreamer.closeTag();
	return lSubTreeSize;
	Beagle_StackTraceEndM();
}
