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
 *  \file   Beagle/GP/ADF.cpp
 *  \brief  Implementation of the class GP::ADF.
 *  \author Christian Gagne
 *  \author Matthew Walker
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs an ADF primitive.
 *  \param inIndex Index of the called tree in the individual;
 *    Beagle::GP::Invoker::eGenerator (the default) for a generator, the form put in
 *    a primitive set.
 *  \param inNumberArgs Arity of the primitive; Beagle::GP::Primitive::eAny (the
 *    default) for a generator, which takes the arity of the tree it binds to.
 *  \param inName Name of the primitive, used in primitive sets and in the XML.
 *  \param inArgsName Name of the argument primitive of the called trees (see
 *    the class description).
 */
GP::ADF::ADF(unsigned int inIndex,
             unsigned int inNumberArgs,
             std::string  inName,
             std::string  inArgsName) :
	GP::Invoker(inIndex, inNumberArgs, inName, inArgsName)
{ }


/*!
 *  \brief Creates an ADF bound to a tree of the context's individual.
 *  \param inIndex Index of the tree to call, chosen by
 *    Beagle::GP::Invoker::giveReference(); UINT_MAX when there was no candidate.
 *  \param inName Name of the new primitive (the generator's name).
 *  \param inArgsName Argument name of the new primitive (the generator's).
 *  \param ioContext Context whose individual holds the tree to call.
 *  \return A new ADF with index \p inIndex and, as arity, the tree's number of
 *    arguments. With \p inIndex equal to UINT_MAX, the new ADF has index and
 *    arity UINT_MAX, that is, it is another generator.
 */
GP::Invoker::Handle GP::ADF::generateInvoker(unsigned int inIndex,
                                             std::string  inName,
                                             std::string  inArgsName,
                                             GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	if(inIndex == UINT_MAX) {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			"Generated ADF with UINT_MAX");

		return new GP::ADF(UINT_MAX, UINT_MAX, inName, inArgsName);
	} else {
		GP::Tree::Handle lTree = ioContext.getIndividual()[inIndex];

		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Generated ADF with index ") + uint2str(inIndex) + " (" + uint2str(lTree->getNumberArguments()) + " args)");

		return new GP::ADF(inIndex, lTree->getNumberArguments(), inName, inArgsName);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Lists the trees an ADF may call from the context's current tree.
 *  \param outCandidates Cleared, then receives the indices of the candidate
 *    trees, in increasing order.
 *  \param inNumberArguments Arity requested: Beagle::GP::Primitive::eAny accepts
 *    every tree, Beagle::GP::Primitive::eBranch the trees with at least one
 *    argument, any other value the trees with exactly that many arguments.
 *  \param ioContext Context giving the individual and the current tree index.
 *
 *  Only the trees after the current one (index greater than
 *  Beagle::Context::getGenotypeIndex()) are candidates, so that ADFs never call
 *  themselves, directly or not.
 */
void GP::ADF::getCandidatesToInvoke(std::vector<unsigned int>& outCandidates,
                                    unsigned int               inNumberArguments,
                                    GP::Context&               ioContext) const
{
	Beagle_StackTraceBeginM();
	outCandidates.clear();
	for(unsigned int i = (ioContext.getGenotypeIndex() + 1); i < ioContext.getIndividual().size(); ++i) {
		GP::Tree::Handle   lTree = castHandleT<GP::Tree>(ioContext.getIndividual()[i]);
		const unsigned int lNbArgsTree = lTree->getNumberArguments();
		if(inNumberArguments == GP::Primitive::eAny)
			outCandidates.push_back(i);
		else if((inNumberArguments == GP::Primitive::eBranch) && (lNbArgsTree > 0))
			outCandidates.push_back(i);
		else if(inNumberArguments == lNbArgsTree)
			outCandidates.push_back(i);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the tree this ADF calls.
 *  \param ioContext Context giving the individual.
 *  \return The tree at the ADF's index in the context's individual. The index is
 *    checked against the individual's size in Debug builds only.
 */
GP::Tree::Handle GP::ADF::getInvokedTree(GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(mIndex < ioContext.getIndividual().size());
	return ioContext.getIndividual()[mIndex];
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Executes the called tree and returns its value.
 *  \param outResult Receives the value of the tree's root.
 *  \param ioTree Tree to execute (getInvokedTree()).
 *  \param ioContext Context of the interpretation; its genotype, genotype index
 *    and call stack are changed during the call and restored after it.
 *  \throw Beagle::GP::MaxNodesExecutionException If the call goes over the
 *    context's limit on the number of nodes executed.
 *  \throw Beagle::GP::MaxTimeExecutionException If the execution time goes over
 *    the context's limit.
 *
 *  Called by Beagle::GP::Invoker::execute() once the argument frame is in place.
 *  Counts the root as one executed node, pushes node 0 on the call stack,
 *  executes the root's primitive with the called tree as the context's genotype,
 *  then pops the stack and checks the execution time.
 */
void GP::ADF::invoke(GP::Datum& outResult, GP::Tree::Handle ioTree, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	GP::Tree::Handle lOldGenotypeHandle = ioContext.getGenotypeHandle();
	unsigned int     lOldGenotypeIndex = ioContext.getGenotypeIndex();
	ioContext.setGenotypeHandle(ioTree);
	ioContext.setGenotypeIndex(mIndex);
	ioContext.incrementNodesExecuted();
	ioContext.pushCallStack(0);
	(*ioTree)[0].mPrimitive->execute(outResult, ioContext);
	ioContext.popCallStack();
	ioContext.checkExecutionTime();
	ioContext.setGenotypeHandle(lOldGenotypeHandle);
	ioContext.setGenotypeIndex(lOldGenotypeIndex);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks that the ADF may stand at the context's node.
 *  \param ioContext Context set to the node (Beagle::GP::Tree::setContextToNode()).
 *  \return True if the called tree comes after the current tree, exists in the
 *    individual and has as many arguments as the ADF, and if
 *    Beagle::GP::Primitive::validate() accepts the node's types; false otherwise.
 *    Each failure is logged at the debug level.
 *
 *  Used by the constrained operators and the validation operator of the STGP
 *  library. It replaces Beagle::GP::Invoker::validate().
 */
bool GP::ADF::validate(GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	if(mIndex <= ioContext.getGenotypeIndex()) {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Validation failed because the ADF's index (") + uint2str(mIndex) +
				") is less than or equal to the genotype index (" + uint2str(ioContext.getGenotypeIndex()) + ")");
		return false;
	}
	if(mIndex >= ioContext.getIndividual().size()) {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Validation failed because the ADF's index (") + uint2str(mIndex) +
				") is greater than or equal to the individual's size (" +
				uint2str(ioContext.getIndividual().size()) + ")");
		return false;
	}
	if(ioContext.getIndividual()[mIndex]->getNumberArguments() != getNumberArguments()) {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			std::string("Validation failed because the number of arguments for the tree (") +
				uint2str(ioContext.getIndividual()[mIndex]->getNumberArguments()) +
				") differed from the number of arguments for the primitive (" +
				uint2str(getNumberArguments()) + ")");
		return false;
	}
	return GP::Primitive::validate(ioContext);
	Beagle_StackTraceEndM();
}
