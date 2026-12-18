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
 *  \file   Beagle/STGP/CrossoverConstrainedOp.cpp
 *  \brief  Source code of class STGP::CrossoverConstrainedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/STGP.hpp"

#include <algorithm>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs a constrained GP crossover operator.
 *  \param inMatingPbName Register key of the mating probability; the XML
 *    attribute `matingpb` can change it.
 *  \param inDistribPbName Register key of the probability that a crossover point
 *    is a branch; the XML attribute `distrpb` can change it.
 *  \param inName Name of the operator, used as its XML tag.
 */
STGP::CrossoverConstrainedOp::CrossoverConstrainedOp(std::string inMatingPbName,
                                                     std::string inDistribPbName,
                                                     std::string inName) :
	Beagle::GP::CrossoverOp(inMatingPbName, inDistribPbName, inName)
{ }


/*!
 *  \brief Initializes the operator, accepting invokers and arguments in the
 *    primitive sets.
 *  \param ioSystem System of the evolution.
 *
 *  Calls Beagle::EC::CrossoverOp::init() directly, skipping
 *  Beagle::GP::CrossoverOp::init() and its check that no primitive set holds an
 *  ADF, a module or an argument: this operator validates each exchange.
 */
void STGP::CrossoverConstrainedOp::init(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle::EC::CrossoverOp::init(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds to a roulette the nodes of a subtree that meet the kind, size and
 *    depth constraints, without a type constraint.
 *  \param ioRoulette Roulette that receives, with weight 1, the pair (genotype
 *    index of the context, node index) of each node that qualifies.
 *  \param inSelectABranch True if a node must be a branch, false if it must be a
 *    leaf; ignored in a tree of one node.
 *  \param inMaxDepthDown Maximum depth of the subtree rooted at a node.
 *  \param inMaxDepthUp Maximum depth of a node in its tree (root at depth 1).
 *  \param inMaxSubTreeSize Maximum size of the subtree rooted at a node.
 *  \param inActualIndex Index of the subtree's root in \p inTree.
 *  \param inTree Tree searched.
 *  \param ioContext Context whose call stack holds the path from the root to the
 *    parent of \p inActualIndex (empty for the root); each node is pushed while its
 *    children are visited, so the stack size gives its depth. The stack is left
 *    as it was.
 *  \return Depth of the subtree rooted at \p inActualIndex.
 *
 *  Visits the subtree recursively, children before their parent, so that the
 *  depth of each subtree is known when its root is tested. Used by
 *  selectNodeToMate().
 */
unsigned int STGP::CrossoverConstrainedOp::buildRoulette(
	RouletteT<std::pair<unsigned int, unsigned int>>& ioRoulette,
	bool                                              inSelectABranch,
	unsigned int                                      inMaxDepthDown,
	unsigned int                                      inMaxDepthUp,
	unsigned int                                      inMaxSubTreeSize,
	unsigned int                                      inActualIndex,
	GP::Tree&                                         inTree,
	GP::Context&                                      ioContext) const
{
	Beagle_StackTraceBeginM();
	const unsigned int lNbArgs = inTree[inActualIndex].mPrimitive->getNumberArguments();
	const unsigned int lSubTreeSize = inTree[inActualIndex].mSubTreeSize;
	const bool         lGoodArity = ((inTree.size() == 1) || ((lNbArgs == 0) != inSelectABranch));
	ioContext.pushCallStack(inActualIndex);
	unsigned int lChildIndex = inActualIndex + 1;
	unsigned int lMaxDepthDown = 0;
	for(unsigned int i = 0; i < lNbArgs; ++i) {
		unsigned int lChildDepth = buildRoulette(ioRoulette,
		                                         inSelectABranch,
		                                         inMaxDepthDown,
		                                         inMaxDepthUp,
		                                         inMaxSubTreeSize,
		                                         lChildIndex,
		                                         inTree,
		                                         ioContext);
		lChildIndex += inTree[lChildIndex].mSubTreeSize;
		if(lChildDepth > lMaxDepthDown) lMaxDepthDown = lChildDepth;
	}
	++lMaxDepthDown;
	const unsigned int lMaxDepthUp = ioContext.getCallStackSize();
	ioContext.popCallStack();
	if(lGoodArity && (lSubTreeSize <= inMaxSubTreeSize) &&
	   (lMaxDepthDown <= inMaxDepthDown) && (lMaxDepthUp <= inMaxDepthUp)) {
		std::pair<unsigned int, unsigned int> lPair(ioContext.getGenotypeIndex(), inActualIndex);
		ioRoulette.insert(lPair, 1.0);
	}
	return lMaxDepthDown;
	Beagle_StackTraceEndM();
}


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Adds to a roulette the nodes of a subtree that meet the kind, type,
 *    size and depth constraints.
 *  \param ioRoulette Roulette that receives, with weight 1, the pair (genotype
 *    index of the context, node index) of each node that qualifies.
 *  \param inSelectABranch True if a node must be a branch, false if it must be a
 *    leaf; ignored in a tree of one node.
 *  \param inNodeReturnType Return type a node must have; NULL accepts any node.
 *  \param inMaxDepthDown Maximum depth of the subtree rooted at a node.
 *  \param inMaxDepthUp Maximum depth of a node in its tree (root at depth 1).
 *  \param inMaxSubTreeSize Maximum size of the subtree rooted at a node.
 *  \param inActualIndex Index of the subtree's root in \p inTree.
 *  \param inTree Tree searched.
 *  \param ioContext Context whose genotype is \p inTree and whose call stack holds
 *    the path from the root to the parent of \p inActualIndex (empty for the
 *    root); each node is pushed while it is tested and its children are visited.
 *    The stack is left as it was.
 *  \return Depth of the subtree rooted at \p inActualIndex.
 *
 *  As buildRoulette(), with one more test: a node qualifies only if its return
 *  type (Beagle::GP::Primitive::getReturnType(), asked with the node on top of the
 *  call stack) is \p inNodeReturnType, or if either type is NULL. The types are
 *  compared by address, not with `std::type_info::operator==` as
 *  Beagle::GP::Primitive::validate() does.
 */
unsigned int STGP::CrossoverConstrainedOp::buildRouletteWithType(
	RouletteT<std::pair<unsigned int, unsigned int>>& ioRoulette,
	bool                                              inSelectABranch,
	const std::type_info*                             inNodeReturnType,
	unsigned int                                      inMaxDepthDown,
	unsigned int                                      inMaxDepthUp,
	unsigned int                                      inMaxSubTreeSize,
	unsigned int                                      inActualIndex,
	GP::Tree&                                         inTree,
	GP::Context&                                      ioContext) const
{
	Beagle_StackTraceBeginM();
	const unsigned int lNbArgs = inTree[inActualIndex].mPrimitive->getNumberArguments();
	const unsigned int lSubTreeSize = inTree[inActualIndex].mSubTreeSize;
	const bool         lGoodArity = ((inTree.size() == 1) || ((lNbArgs == 0) != inSelectABranch));
	ioContext.pushCallStack(inActualIndex);
	const std::type_info* lNodeType = inTree[inActualIndex].mPrimitive->getReturnType(ioContext);
	const bool            lCompatibleTyping = ((inNodeReturnType == NULL) || (lNodeType == NULL) ||
	                                           (inNodeReturnType == lNodeType));
	unsigned int          lChildIndex = inActualIndex + 1;
	unsigned int          lMaxDepthDown = 0;
	for(unsigned int i = 0; i < lNbArgs; ++i) {
		unsigned int lChildDepth = buildRouletteWithType(ioRoulette,
		                                                 inSelectABranch,
		                                                 inNodeReturnType,
		                                                 inMaxDepthDown,
		                                                 inMaxDepthUp,
		                                                 inMaxSubTreeSize,
		                                                 lChildIndex,
		                                                 inTree,
		                                                 ioContext);
		lChildIndex += inTree[lChildIndex].mSubTreeSize;
		if(lChildDepth > lMaxDepthDown) lMaxDepthDown = lChildDepth;
	}
	++lMaxDepthDown;
	const unsigned int lMaxDepthUp = ioContext.getCallStackSize();
	ioContext.popCallStack();
	if(lGoodArity && lCompatibleTyping && (lSubTreeSize <= inMaxSubTreeSize) &&
	   (lMaxDepthDown <= inMaxDepthDown) && (lMaxDepthUp <= inMaxDepthUp)) {
		std::pair<unsigned int, unsigned int> lPair(ioContext.getGenotypeIndex(), inActualIndex);
		ioRoulette.insert(lPair, 1.0);
	}
	return lMaxDepthDown;
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Exchanges a subtree of one GP individual with a subtree of matching
 *    type of another, keeping both valid.
 *  \param ioIndiv1 First parent, a Beagle::GP::Individual with at least one tree
 *    (checked in Debug builds); modified in place.
 *  \param ioContext1 Context of the first parent, a Beagle::GP::Context whose
 *    individual is \p ioIndiv1; its randomizer draws the first point.
 *  \param ioIndiv2 Second parent, a Beagle::GP::Individual other than \p ioIndiv1
 *    (checked in Debug builds); modified in place.
 *  \param ioContext2 Context of the second parent, whose individual is
 *    \p ioIndiv2; its randomizer draws the second point.
 *  \return True if an attempt produced two valid trees, which are kept; false if
 *    every attempt failed and the individuals are unchanged.
 *  \throw Beagle::ValidationException If `gp.try` is 0.
 *
 *  Follows the algorithm of the class description. The genotype handles and
 *  indices of the contexts are restored; their call stacks are not (they hold
 *  the path to the last points examined, or are empty when the second point
 *  could not be drawn).
 */
bool STGP::CrossoverConstrainedOp::mate(Beagle::Individual& ioIndiv1, Beagle::Context& ioContext1,
                                        Beagle::Individual& ioIndiv2, Beagle::Context& ioContext2)
{
	Beagle_StackTraceBeginM();
	// Initial parameters checks
	Beagle_AssertM(&ioIndiv1 != &ioIndiv2);
	Beagle_AssertM(ioIndiv1.size() > 0);
	//Beagle_AssertM(ioIndiv1.size() == ioIndiv2.size());
	Beagle_ValidateParameterM(mNumberAttempts->getWrappedValue() > 0, "gp.try", ">0");

	// Cast method arguments.
	GP::Individual& lIndiv1 = castObjectT<GP::Individual&>(ioIndiv1);
	GP::Individual& lIndiv2 = castObjectT<GP::Individual&>(ioIndiv2);
	GP::Context&    lContext1 = castObjectT<GP::Context&>(ioContext1);
	GP::Context&    lContext2 = castObjectT<GP::Context&>(ioContext2);

	// Get parameters in local values, with the total number of nodes of an individual.
	bool             lMatingDone = false;
	float            lDistrProba = mDistributionProba->getWrappedValue();
	unsigned int     lMaxTreeDepth = mMaxTreeDepth->getWrappedValue();
	GP::Tree::Handle lOldTreeHandle1 = lContext1.getGenotypeHandle();
	unsigned int     lOldTreeIndex1 = lContext1.getGenotypeIndex();
	GP::Tree::Handle lOldTreeHandle2 = lContext2.getGenotypeHandle();
	unsigned int     lOldTreeIndex2 = lContext2.getGenotypeIndex();
	unsigned int     lSizeIndiv1 = 0;
	for(unsigned int i = 0; i < lIndiv1.size(); i++) lSizeIndiv1 += lIndiv1[i]->size();

	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		"Individuals to mate (before constrained GP crossover)");
	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		lIndiv1);
	Beagle_LogDebugM(
		ioContext1.getSystem().getLogger(),
		lIndiv2);

	// Crossover loop. Try the given number of attempts to mate two individuals.
	for(unsigned int lAttempt = 0; lAttempt < mNumberAttempts->getWrappedValue(); ++lAttempt) {

		// Choose a node in all the individual node.
		unsigned int lChoosenNode1 =
			lContext1.getSystem().getRandomizer().rollInteger(0, lSizeIndiv1 - 1);

		// Get the tree in which the choosen node is. Change the global node index to the tree's index.
		unsigned int lChoosenTree1 = 0;
		for(; lChoosenTree1 < lIndiv1.size(); lChoosenTree1++) {
			if(lChoosenNode1 < lIndiv1[lChoosenTree1]->size()) break;
			Beagle_AssertM(lChoosenNode1 >= lIndiv1[lChoosenTree1]->size());
			lChoosenNode1 -= lIndiv1[lChoosenTree1]->size();
		}
		Beagle_AssertM(lChoosenTree1 < lIndiv1.size());

		// Choose a type of node (branch or leaf) following the distribution probability and change the
		// node for another node of the same tree if the types mismatch.
		GP::Tree&          lTree1 = *lIndiv1[lChoosenTree1];
		const unsigned int lPrimitiveSetIndex1 = lTree1.getPrimitiveSetIndex();
		if(lTree1.size() > 1) {
			bool lTypeNode1 =
				(lContext1.getSystem().getRandomizer().rollUniform(0.0, 1.0) < lDistrProba);
			while((lTree1[lChoosenNode1].mPrimitive->getNumberArguments() != 0) != lTypeNode1) {
				lChoosenNode1 = lContext1.getSystem().getRandomizer().rollInteger(0, lTree1.size() - 1);
			}
		}

		// Choose type of node (branch or leaf) for the second node.
		const bool lTypeNode2 =
			(lContext2.getSystem().getRandomizer().rollUniform(0.0, 1.0) < lDistrProba);

		// Compute the depth limits of the second node, with the two conditions of GP::CrossoverOp:
		// depthUp1 + depthDown2 - 1 <= max and depthUp2 + depthDown1 - 1 <= max, where depthUp is
		// the depth of a node in its tree (the root is at depth 1) and depthDown the depth of the
		// subtree it roots. A limit is 0, so that no node is selected, when the first tree is
		// already deeper than the maximum.
		lTree1.setContextToNode(lChoosenNode1, lContext1);
		const unsigned int lDepthUp1 = lContext1.getCallStackSize();
		const unsigned int lDepthDown1 = lTree1.getTreeDepth(lChoosenNode1);
		const unsigned int lMaxDepthDown2 = (lDepthUp1 <= lMaxTreeDepth) ? (lMaxTreeDepth + 1 - lDepthUp1) : 0;
		const unsigned int lMaxDepthUp2 = (lDepthDown1 <= lMaxTreeDepth) ? (lMaxTreeDepth + 1 - lDepthDown1) : 0;

		// Select a node in second individual for the crossover.
		unsigned int lChoosenTree2 = 0;
		unsigned int lChoosenNode2 = 0;

#ifdef BEAGLE_HAVE_RTTI
		const std::type_info* lDesiredType = lTree1[lChoosenNode1].mPrimitive->getReturnType(lContext1);
		bool                  lGoodSelect = selectNodeToMateWithType(lChoosenTree2,
		                                                             lChoosenNode2,
		                                                             lTypeNode2,
		                                                             lDesiredType,
		                                                             lPrimitiveSetIndex1,
		                                                             lMaxDepthDown2,
		                                                             lMaxDepthUp2,
		                                                             UINT_MAX,
		                                                             lIndiv2,
		                                                             lContext2);
#else // BEAGLE_HAVE_RTTI
		bool lGoodSelect = selectNodeToMate(lChoosenTree2,
		                                    lChoosenNode2,
		                                    lTypeNode2,
		                                    lPrimitiveSetIndex1,
		                                    lMaxDepthDown2,
		                                    lMaxDepthUp2,
		                                    UINT_MAX,
		                                    lIndiv2,
		                                    lContext2);
#endif // BEAGLE_HAVE_RTTI

		// Check to see that there is at least one node that can be selected
		if(lGoodSelect == false) {
			Beagle_LogVerboseM(
				ioContext1.getSystem().getLogger(),
				std::string("Crossover attempt failed: it seems there is no corresponding nodes in second ") +
					std::string("individual that would meet all the constraints"));
			continue;
		}

		// Get reference to the tree the choosen node is in.
		Beagle_AssertM(lChoosenTree2 < lIndiv2.size());
		GP::Tree& lTree2 = *lIndiv2[lChoosenTree2];
		lTree2.setContextToNode(lChoosenNode2, lContext2);

		// Mate the trees.
		Beagle_LogVerboseM(
			ioContext1.getSystem().getLogger(),
			std::string("Trying to exchange the ") + uint2ordinal(lChoosenNode1 + 1) +
				std::string(" node of the ") + uint2ordinal(lChoosenTree1 + 1) +
				std::string(" tree of the first individual with the ") + uint2ordinal(lChoosenNode2 + 1) +
				std::string(" node of the ") + uint2ordinal(lChoosenTree2 + 1) +
				std::string(" tree of the second individual"));

		mateTrees(lTree1, lChoosenNode1, lContext1, lTree2, lChoosenNode2, lContext2);

		// If one tree is not valid, undo the crossover and do a new crossover attempt.
		lContext1.setGenotypeHandle(lIndiv1[lChoosenTree1]);
		lContext1.setGenotypeIndex(lChoosenTree1);
		lContext2.setGenotypeHandle(lIndiv2[lChoosenTree2]);
		lContext2.setGenotypeIndex(lChoosenTree2);
		if(lTree1.validateSubTree(lChoosenNode1, lContext1) &&
		   lTree2.validateSubTree(lChoosenNode2, lContext2)) {
			lMatingDone = true;
			Beagle_LogVerboseM(
				ioContext1.getSystem().getLogger(),
				"Constrained tree GP crossover valid");
			break; // The crossover is valid.
		} else {   // Undo crossover.
			Beagle_LogVerboseM(
				ioContext1.getSystem().getLogger(),
				"Crossover attempt failed because one of the resulting trees was invalid");
			mateTrees(lTree1, lChoosenNode1, lContext1, lTree2, lChoosenNode2, lContext2);
			continue;
		}
	}

	// Replace the contexts.
	lContext1.setGenotypeHandle(lOldTreeHandle1);
	lContext1.setGenotypeIndex(lOldTreeIndex1);
	lContext2.setGenotypeHandle(lOldTreeHandle2);
	lContext2.setGenotypeIndex(lOldTreeIndex2);

	if(lMatingDone) {
		Beagle_LogDebugM(
			ioContext1.getSystem().getLogger(),
			"Individuals mated (after constrained tree GP crossover)");
		Beagle_LogDebugM(
			ioContext1.getSystem().getLogger(),
			lIndiv1);
		Beagle_LogDebugM(
			ioContext1.getSystem().getLogger(),
			lIndiv2);
	} else {
		Beagle_LogVerboseM(
			ioContext1.getSystem().getLogger(),
			"No constrained tree GP crossover done");
	}

	return lMatingDone;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Draws a node uniformly among the nodes of an individual that meet the
 *    kind, size and depth constraints, without a type constraint.
 *  \param outSelectTreeIndex Set to the index of the drawn node's tree, if any.
 *  \param outSelectNodeIndex Set to the drawn node's index in its tree, if any.
 *  \param inSelectABranch True if the node must be a branch, false if it must be
 *    a leaf; ignored in a tree of one node.
 *  \param inPrimitSetIndex Only the trees that use this primitive set are
 *    searched.
 *  \param inMaxDepthDown Maximum depth of the subtree rooted at the node.
 *  \param inMaxDepthUp Maximum depth of the node in its tree (root at depth 1).
 *  \param inMaxSubTreeSize Maximum size of the subtree rooted at the node.
 *  \param inIndividual Individual searched.
 *  \param ioContext Context used for the search and the draw; its genotype
 *    handle and index are restored, its call stack is left empty.
 *  \return True if a node was drawn, false if no node meets the constraints
 *    (the output arguments are then unchanged).
 *
 *  Collects the nodes with buildRoulette() over each eligible tree, then draws
 *  one with the system's randomizer. mate() calls it only when
 *  `BEAGLE_HAVE_RTTI` is not defined, which never happens in a C++17 build
 *  (`Beagle/config.hpp` always defines it).
 */
bool STGP::CrossoverConstrainedOp::selectNodeToMate(unsigned int&   outSelectTreeIndex,
                                                    unsigned int&   outSelectNodeIndex,
                                                    bool            inSelectABranch,
                                                    unsigned int    inPrimitSetIndex,
                                                    unsigned int    inMaxDepthDown,
                                                    unsigned int    inMaxDepthUp,
                                                    unsigned int    inMaxSubTreeSize,
                                                    GP::Individual& inIndividual,
                                                    GP::Context&    ioContext) const
{
	Beagle_StackTraceBeginM();
	RouletteT<std::pair<unsigned int, unsigned int>> lRoulette;
	GP::Tree::Handle                                 lOldTreeHandle = ioContext.getGenotypeHandle();
	const unsigned int                               lOldTreeIndex = ioContext.getGenotypeIndex();
	ioContext.emptyCallStack();
	for(unsigned int i = 0; i < inIndividual.size(); ++i) {
		if(inIndividual[i]->getPrimitiveSetIndex() != inPrimitSetIndex) continue;
		ioContext.setGenotypeHandle(inIndividual[i]);
		ioContext.setGenotypeIndex(i);
		buildRoulette(lRoulette,
		              inSelectABranch,
		              inMaxDepthDown,
		              inMaxDepthUp,
		              inMaxSubTreeSize,
		              0,
		              *inIndividual[i],
		              ioContext);
	}
	ioContext.setGenotypeIndex(lOldTreeIndex);
	ioContext.setGenotypeHandle(lOldTreeHandle);
	if(lRoulette.size() == 0) return false;
	std::pair<unsigned int, unsigned int> lSelectedNode =
		lRoulette.select(ioContext.getSystem().getRandomizer());
	outSelectTreeIndex = lSelectedNode.first;
	outSelectNodeIndex = lSelectedNode.second;
	return true;
	Beagle_StackTraceEndM();
}


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Draws a node uniformly among the nodes of an individual that meet the
 *    kind, type, size and depth constraints.
 *  \param outSelectTreeIndex Set to the index of the drawn node's tree, if any.
 *  \param outSelectNodeIndex Set to the drawn node's index in its tree, if any.
 *  \param inSelectABranch True if the node must be a branch, false if it must be
 *    a leaf; ignored in a tree of one node.
 *  \param inNodeReturnType Return type the node must have; NULL accepts any node.
 *  \param inPrimitSetIndex Only the trees that use this primitive set are
 *    searched.
 *  \param inMaxDepthDown Maximum depth of the subtree rooted at the node.
 *  \param inMaxDepthUp Maximum depth of the node in its tree (root at depth 1).
 *  \param inMaxSubTreeSize Maximum size of the subtree rooted at the node; mate()
 *    passes `UINT_MAX`, no limit.
 *  \param inIndividual Individual searched.
 *  \param ioContext Context used for the search and the draw; its genotype
 *    handle and index are restored, its call stack is left empty.
 *  \return True if a node was drawn, false if no node meets the constraints
 *    (the output arguments are then unchanged).
 *
 *  Collects the candidates of step 4 of the class description with
 *  buildRouletteWithType() over each eligible tree, then draws one uniformly
 *  with the system's randomizer.
 */
bool STGP::CrossoverConstrainedOp::selectNodeToMateWithType(unsigned int&         outSelectTreeIndex,
                                                            unsigned int&         outSelectNodeIndex,
                                                            bool                  inSelectABranch,
                                                            const std::type_info* inNodeReturnType,
                                                            unsigned int          inPrimitSetIndex,
                                                            unsigned int          inMaxDepthDown,
                                                            unsigned int          inMaxDepthUp,
                                                            unsigned int          inMaxSubTreeSize,
                                                            GP::Individual&       inIndividual,
                                                            GP::Context&          ioContext) const
{
	Beagle_StackTraceBeginM();
	RouletteT<std::pair<unsigned int, unsigned int>> lRoulette;
	GP::Tree::Handle                                 lOldTreeHandle = ioContext.getGenotypeHandle();
	const unsigned int                               lOldTreeIndex = ioContext.getGenotypeIndex();
	ioContext.emptyCallStack();
	for(unsigned int i = 0; i < inIndividual.size(); ++i) {
		if(inIndividual[i]->getPrimitiveSetIndex() != inPrimitSetIndex) continue;
		ioContext.setGenotypeHandle(inIndividual[i]);
		ioContext.setGenotypeIndex(i);
		buildRouletteWithType(lRoulette,
		                      inSelectABranch,
		                      inNodeReturnType,
		                      inMaxDepthDown,
		                      inMaxDepthUp,
		                      inMaxSubTreeSize,
		                      0,
		                      *inIndividual[i],
		                      ioContext);
	}
	ioContext.setGenotypeIndex(lOldTreeIndex);
	ioContext.setGenotypeHandle(lOldTreeHandle);
	if(lRoulette.size() == 0) return false;
	std::pair<unsigned int, unsigned int> lSelectedNode =
		lRoulette.select(ioContext.getSystem().getRandomizer());
	outSelectTreeIndex = lSelectedNode.first;
	outSelectNodeIndex = lSelectedNode.second;
	return true;
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI
