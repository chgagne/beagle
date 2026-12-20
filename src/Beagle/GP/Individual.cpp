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
 *  \file   Beagle/GP/Individual.cpp
 *  \brief  Source code of class GP::Individual.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"
#include "Beagle/Core/RouletteT.hpp"

using namespace Beagle;


namespace
{

/*
 *  Puts a tree and its index in a GP context for the length of a scope, and
 *  restores the previous ones when the scope ends, also when an exception goes
 *  through. The trees are exchanged with GP::Context::swapGenotypeHandle(), so
 *  no reference count changes.
 */
class GenotypeScope
{
public:
	GenotypeScope(Beagle::GP::Context& ioContext, Beagle::GP::Tree::Handle& ioTree, unsigned int inIndex) :
		mContext(ioContext),
		mTree(ioTree),
		mOldIndex(ioContext.getGenotypeIndex())
	{
		mContext.swapGenotypeHandle(mTree);
		mContext.setGenotypeIndex(inIndex);
	}

	~GenotypeScope()
	{
		mContext.swapGenotypeHandle(mTree);
		mContext.setGenotypeIndex(mOldIndex);
	}

	GenotypeScope(const GenotypeScope&) = delete;
	GenotypeScope& operator=(const GenotypeScope&) = delete;

private:
	Beagle::GP::Context&      mContext;   // Context changed.
	Beagle::GP::Tree::Handle& mTree;      // The tree put in, then the context's previous tree.
	unsigned int              mOldIndex;  // Context's previous genotype index.
};

}


/*!
 *  \brief Constructs a GP individual with a given number of tree handles.
 *  \param inN Number of trees.
 *  \param inModel Handle copied into each of the \p inN slots (so the slots share
 *    one tree, or are NULL by default).
 */
GP::Individual::Individual(unsigned int inN, GP::Tree::Handle inModel) :
	Beagle::Individual(inN, inModel)
{ }


/*!
 *  \brief Draws a tree of the individual, with a probability proportional to its size.
 *  \param ioContext Evolutionary context; its randomizer is used.
 *  \return Index of the drawn tree.
 *
 *  Draws one node uniformly among all the nodes of the individual and returns
 *  the tree that holds it, so tree \e i is chosen with probability
 *  \f$|T_i| / \sum_j |T_j|\f$, where \f$|T_i|\f$ is its number of nodes. The
 *  individual must have at least one node.
 */
unsigned int GP::Individual::chooseRandomTree(GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	unsigned int lChosenNode = ioContext.getSystem().getRandomizer().rollInteger(0, getTotalNodes() - 1);
	unsigned int lChosenTree = 0;
	for(; (lChosenTree + 1) < size(); lChosenTree++) {
		if(lChosenNode < (*this)[lChosenTree]->size())
			break;
		else
			lChosenNode -= (*this)[lChosenTree]->size();
	}
	return lChosenTree;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Draws a node of a tree uniformly.
 *  \param inTree Index of the tree; it must not be empty (checked in Debug builds only).
 *  \param ioContext Evolutionary context; its randomizer is used.
 *  \return Index of the drawn node in the tree.
 */
unsigned int GP::Individual::chooseRandomNode(unsigned int inTree, GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(operator[](inTree)->size() != 0);
	return ioContext.getSystem().getRandomizer().rollInteger(0, operator[](inTree)->size() - 1);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Draws uniformly a node that has children (a branch) in a tree.
 *  \param inTree Index of the tree.
 *  \param ioContext Evolutionary context; its randomizer is used.
 *  \return Index of the drawn node in the tree.
 *  \throw Beagle::RunTimeException If the tree has fewer than two nodes, and so no
 *    branch.
 *
 *  The candidates are the nodes whose subtree has more than one node.
 */
unsigned int GP::Individual::chooseRandomNodeWithArgs(unsigned int inTree,
                                                      GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	const GP::Tree& lTree = *(operator[](inTree));
	unsigned int    lSize = lTree.size();
	if(lSize < 2) {
		std::ostringstream lOSS;
		lOSS << "In GP::Individual::chooseRandomNodeWithArgs(): ";
		lOSS << "Could not choose a node with arguments because the specified tree has fewer ";
		lOSS << "than two (" << lSize << ") nodes, hence there are no such nodes";
		lOSS << " in the tree. This occurred while calling chooseRandomNodeWithArgs() with an ";
		lOSS << "inTree value of " << inTree;
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}

	// Loop through the tree adding appropriate nodes into the roulette
	RouletteT<unsigned int> lRoulette;
	for(unsigned int i = 0; i < lSize; i++) {
		if(lTree[i].mSubTreeSize > 1) lRoulette.insert(i);
	}

	// Select node with roulette
	Beagle_AssertM(!lRoulette.empty());
	return lRoulette.select(ioContext.getSystem().getRandomizer());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Draws uniformly a node without children (a leaf) in a tree.
 *  \param inTree Index of the tree; it must not be empty (checked in Debug builds
 *    only).
 *  \param ioContext Evolutionary context; its randomizer is used.
 *  \return Index of the drawn node in the tree.
 *
 *  The candidates are the nodes whose subtree has one node.
 */
unsigned int GP::Individual::chooseRandomNodeWithoutArgs(unsigned int inTree,
                                                         GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	// Loop through the tree adding appropriate nodes into the roulette
	unsigned int            lSize = operator[](inTree)->size();
	RouletteT<unsigned int> lRoulette;
	for(unsigned int i = 0; i < lSize; i++) {
		if(operator[](inTree)->operator[](i).mSubTreeSize == 1) {
			lRoulette.insert(i);
		}
	}
	// Select node with roulette
	Beagle_AssertM(!lRoulette.empty());
	return lRoulette.select(ioContext.getSystem().getRandomizer());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the individual as C-like functions, one per tree.
 *  \param ioContext Evolutionary context; not used.
 *  \param inFunctionNamePrefix Prefix of the function names.
 *  \return The text of the functions: `<prefix>_adf_<i>(void)` for each tree
 *    \e i > 0, from the last to the first, then `<prefix>_main(void)` for tree 0,
 *    each returning the expression given by Beagle::GP::Tree::deparse().
 *
 *  For `ADD(X, X)` in a one-tree individual, the result is:
 *  \verbatim
    individual_main(void) {
      return (X+X);
    }
    \endverbatim
 *  The functions have no return type and no parameters, so the text is a
 *  readable form of the program rather than compilable code. The individual
 *  must have at least one tree (checked in Debug builds only). A primitive whose
 *  deparse() is not implemented makes this method throw.
 */
std::string GP::Individual::deparse(GP::Context& /*ioContext*/,
                                    const std::string& inFunctionNamePrefix) const
{
	Beagle_StackTraceBeginM();
	// Create strings for each tree
	unsigned int lNumTrees = size();
	Beagle_AssertM(lNumTrees > 0);
	std::vector<std::string> lTrees;
	lTrees.resize(lNumTrees);

	// Get text for each tree
	for(unsigned int i = 0; i < lNumTrees; i++) {
		lTrees[i] = (*this)[i]->deparse();
	}

	// Store complete text in one string
	std::ostringstream lResult;

	// Create functions from non-main trees
	for(unsigned int i = lNumTrees - 1; i > 0; i--) {
		// Write main
		lResult << inFunctionNamePrefix << "_adf_" << i << "(void) {\n"
		        << "  return " << lTrees[i] << ";\n"
		        << "}\n\n";
	}

	// Write main
	lResult << inFunctionNamePrefix << "_main(void) {\n"
	        << "  return " << lTrees[0] << ";\n"
	        << "}\n\n";

	return lResult.str();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type name of the individual, written in its XML `type` attribute.
 *  \return "GP-Individual".
 */
const std::string& GP::Individual::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("GP-Individual");
	return lType;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Executes the individual: runs its main tree (tree 0) and returns its value.
 *  \param outResult Receives the value of the program; its type must be the one
 *    the root primitive of tree 0 writes (for example Beagle::Double).
 *  \param ioContext GP context; its individual must be this individual.
 *  \throw Beagle::RunTimeException If the context's individual is not this one.
 *  \throw Beagle::ObjectException If the individual has no tree or tree 0 is empty.
 *  \throw Beagle::GP::MaxNodesExecutionException If more nodes are executed than
 *    the context allows.
 *  \throw Beagle::GP::MaxTimeExecutionException If the execution takes longer than
 *    the context allows.
 *
 *  Sets the context's genotype to tree 0, resets the executed-node count and
 *  counts the root, resets the execution timer when a time limit is set
 *  (Beagle::GP::Context::getAllowedExecutionTime() greater than 0; since 4.1.0
 *  the timer is not touched otherwise, which spares a clock read per run),
 *  pushes the root (node 0) on the call stack, executes the root primitive
 *  (which executes its children through Beagle::GP::Primitive::getArgument()),
 *  pops the root, checks the elapsed time, and restores the context's previous genotype and genotype index. The other
 *  trees are executed only when tree 0 calls them. If an exception is thrown, the
 *  previous genotype and genotype index are restored too (since 4.1.0; 4.0.0 left
 *  them as they were at that point), and the call stack is left as it was at that
 *  point.
 */
void GP::Individual::run(GP::Datum& outResult, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(&ioContext.getIndividual() != this) {
		std::ostringstream lOSS;
		lOSS << "In GP::Individual::run():  For the given context, ";
		lOSS << "getIndividual() did not return the same individual as was passed to this (run) ";
		lOSS << "method. Consider setting the context's individual to be the same by using the ";
		lOSS << "method Context::setIndividualHandle().";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	if(empty()) throw Beagle_ObjectExceptionM("Could not interpret, individual has no trees!");
	if((*this)[0]->empty()) throw Beagle_ObjectExceptionM("Could not interpret, 1st tree is empty!");
	Tree::Handle  lTree = (*this)[0];
	GenotypeScope lGenotypeScope(ioContext, lTree, 0);
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Running the ") + uint2ordinal(ioContext.getIndividualIndex() + 1) +
			std::string(" individual"));
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("The individual is: "));
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		(*this));
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Executing the first tree root node '") +
			(*(*this)[0])[0].mPrimitive->getName() + "'");
	ioContext.setNodesExecutionCount(0);
	ioContext.incrementNodesExecuted();
	// The timer is read only when a time limit is set (GP::Context::checkExecutionTime()).
	if(ioContext.getAllowedExecutionTime() > 0.0) ioContext.getExecutionTimer().reset();
	ioContext.pushCallStack(0);
	(*(*this)[0])[0].mPrimitive->execute(outResult, ioContext);
	ioContext.popCallStack();
	ioContext.checkExecutionTime();
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Result of executing the ") + uint2ordinal(ioContext.getIndividualIndex() + 1) +
			std::string(" individual: ") + outResult.serialize());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks that each node of each tree satisfies its primitive's constraints.
 *  \param ioContext Evolutionary context; its genotype and call stack are used and
 *    the genotype is restored afterwards.
 *  \return True if every tree is valid, false at the first invalid tree.
 *
 *  For each tree (NULL trees are skipped), sets the context's genotype to it and
 *  its call stack to the root, then calls Beagle::GP::Tree::validateSubTree() on
 *  the root, which calls Beagle::GP::Primitive::validate() on each node with the
 *  call stack set to that node. The checks are those of the primitives: argument
 *  and return types in strongly typed GP, the trees an ADF or a module may call.
 *  Used by Beagle::STGP::ValidateOp.
 */
bool GP::Individual::validate(GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	bool lResult = true;

	Beagle_LogDetailedM(
		ioContext.getSystem().getLogger(),
		std::string("Validating ") + uint2ordinal(ioContext.getIndividualIndex() + 1) +
			std::string(" individual"));

	// Store original values.
	GP::Tree::Handle lOldTreeHandle = ioContext.getGenotypeHandle();
	unsigned int     lOldTreeIndex = ioContext.getGenotypeIndex();

	// Loop through each of the trees in the individual
	for(unsigned int i = 0; i < size(); i++) {
		GP::Tree::Handle lTree = (*this)[i];
		if(lTree == NULL) {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				std::string("Skipping ") + uint2ordinal(i + 1) + std::string(" tree because it's NULL-valued"));
			continue;
		}

		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			std::string("Validating ") + uint2ordinal(i + 1) + std::string(" tree"));

		// Store the new values
		ioContext.setGenotypeHandle(lTree);
		ioContext.setGenotypeIndex(i);

		lTree->setContextToNode(0, ioContext);
		if(!lTree->validateSubTree(0, ioContext)) {
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				std::string("Validation of ") + uint2ordinal(i + 1) + std::string(" tree failed."));
			lResult = false;
			break;
		}
	}

	if(lResult) {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			std::string("Individual passed validation testing."));
	}

	// Restore the original values.
	ioContext.setGenotypeHandle(lOldTreeHandle);
	ioContext.setGenotypeIndex(lOldTreeIndex);

	return lResult;
	Beagle_StackTraceEndM();
}
