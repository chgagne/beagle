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
 *  \file   Beagle/GP/Invoker.cpp
 *  \brief  Implementation of GP::Invoker.
 *  \author Christian Gagne
 *  \author Matthew Walker
 */

#include "Beagle/GP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs an invoker primitive.
 *  \param inIndex Index of the called tree, or eGenerator for a generator.
 *  \param inNumberArgs Arity of the primitive (Beagle::GP::Primitive::eAny for a
 *    generator).
 *  \param inName Name of the primitive.
 *  \param inArgsName Name of the argument primitives of the called trees.
 */
GP::Invoker::Invoker(unsigned int inIndex,
                     unsigned int inNumberArgs,
                     std::string  inName,
                     std::string  inArgsName) :
	GP::Primitive(inNumberArgs, inName),
	mArgsName(inArgsName),
	mIndex(inIndex)
{ }


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type of an argument (strongly typed GP): the type of the
 *    called tree's argument primitive.
 *  \param inN Index of the argument, less than the arity (checked in Debug builds
 *    only). All arguments have the same type.
 *  \param ioContext GP context; its genotype handle is set to the called tree
 *    during the call and restored.
 *  \return The return type of the argument primitive named getArgsName() in the
 *    called tree's primitive set.
 *  \throw Beagle::RunTimeException If the invoker is a generator, or the called
 *    tree's primitive set has no argument primitive of that name.
 */
const std::type_info* GP::Invoker::getArgType([[maybe_unused]] unsigned int inN, GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(inN < getNumberArguments());
	if(mIndex == eGenerator) {
		std::ostringstream lOSS;
		lOSS << "Could not get the arguments typing of the '" << getName() << "' invoker primitive. ";
		lOSS << "The primitive is actually in a generator state, so the index of the tree ";
		lOSS << "refered by the primitive is not specified. It is likely that there is a problem ";
		lOSS << "in the setting of your system, as the argument typing is called only when the ";
		lOSS << "primitive is completely instantiated, that is used as the part of a GP tree, ";
		lOSS << "with an index value refering to another GP tree to invoke.";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	GP::Tree::Handle lTree = getInvokedTree(ioContext);
	GP::Tree::Handle lOldTreeHandle = ioContext.getGenotypeHandle();
	ioContext.setGenotypeHandle(lTree);
	GP::Argument::Handle lArg =
		castHandleT<GP::Argument>(lTree->getPrimitiveSet(ioContext).getPrimitiveByName(mArgsName));
	if(lArg == NULL) {
		ioContext.setGenotypeHandle(lOldTreeHandle);
		std::string lMessage = "The argument named '";
		lMessage += mArgsName;
		lMessage += "' associated to the invoker named '";
		lMessage += getName();
		lMessage += "' does not refer to a valid primitive in the set";
		lMessage += " of the tree associated to the invoker.";
		throw Beagle_RunTimeExceptionM(lMessage);
	}
	const std::type_info* lArgType = lArg->getReturnType(ioContext);
	ioContext.setGenotypeHandle(lOldTreeHandle);
	return lArgType;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type of the value (strongly typed GP): the root type of the
 *    called tree.
 *  \param ioContext GP context; its genotype handle and index are set to the
 *    called tree during the call and restored.
 *  \return Beagle::GP::Tree::getRootType() of the called tree, or NULL for a
 *    generator (any type).
 */
const std::type_info* GP::Invoker::getReturnType(GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	if(mIndex == eGenerator) return NULL;
	GP::Tree::Handle   lTree = getInvokedTree(ioContext);
	GP::Tree::Handle   lOldTreeHandle = ioContext.getGenotypeHandle();
	const unsigned int lOldTreeIndex = ioContext.getGenotypeIndex();
	ioContext.setGenotypeHandle(lTree);
	ioContext.setGenotypeIndex(mIndex);
	const std::type_info* lReturnType = lTree->getRootType(ioContext);
	ioContext.setGenotypeIndex(lOldTreeIndex);
	ioContext.setGenotypeHandle(lOldTreeHandle);
	return lReturnType;
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Returns the weight of the primitive when a primitive set draws one.
 *  \param inNumberArguments Arity asked by the draw (a number, eAny or eBranch).
 *  \param ioContext GP context of the draw.
 *  \return For a generator, the number of trees that can be called with that
 *    arity in this context (getCandidatesToInvoke()); for a bound invoker,
 *    Beagle::GP::Primitive::getSelectionWeight().
 *
 *  The primitive set multiplies it by the primitive's bias.
 */
double GP::Invoker::getSelectionWeight(unsigned int inNumberArguments,
                                       GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	// If not a generator, return the default primitive weight value.
	if(mIndex != eGenerator)
		return Beagle::GP::Primitive::getSelectionWeight(inNumberArguments, ioContext);

	// Get the number of possibles trees that can be invoked in the actual context.
	std::vector<unsigned int> lCandidates;
	getCandidatesToInvoke(lCandidates, inNumberArguments, ioContext);
	return double(lCandidates.size());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the instance to put in a tree node: a new bound invoker for a
 *    generator.
 *  \param inNumberArguments Arity asked (a number, eAny or eBranch); when reading a
 *    tree, the number of child elements.
 *  \param ioContext GP context, positioned where the node goes; its randomizer
 *    is used.
 *  \return For a bound invoker, the instance itself. For a generator, the result
 *    of generateInvoker() for a candidate tree drawn uniformly among
 *    getCandidatesToInvoke(), or for eGenerator when there is no candidate.
 */
GP::Primitive::Handle GP::Invoker::giveReference(unsigned int inNumberArguments,
                                                 GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	// If not an invoker, return this directly.
	if(mIndex != eGenerator) return this;

	// Generate new invoker.
	std::vector<unsigned int> lCandidates;
	getCandidatesToInvoke(lCandidates, inNumberArguments, ioContext);

	unsigned int lIndex = UINT_MAX;
	if(lCandidates.size() > 0) {
		lIndex = lCandidates[ioContext.getSystem().getRandomizer().rollInteger(0, lCandidates.size() - 1)];
	}
	Handle lGeneratedInvoker = generateInvoker(lIndex, getName(), mArgsName, ioContext);

	// Return newly generated invoker.
	return lGeneratedInvoker;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Calls the bound tree, with this node's children as arguments.
 *  \param outResult Receives the value of the called tree.
 *  \param ioContext Context of the interpretation, set to this node.
 *  \throw Beagle::RunTimeException If the call has arguments and the called
 *    tree's primitive set has no argument primitive named getArgsName().
 *
 *  The arity must equal the called tree's number of arguments (checked in Debug
 *  builds only). See the class description for the steps.
 */
void GP::Invoker::execute(GP::Datum& outResult, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	GP::Tree::Handle lTree = getInvokedTree(ioContext);
	Beagle_AssertM(lTree->getNumberArguments() == getNumberArguments());
	if(getNumberArguments() == 0) {
		invoke(outResult, lTree, ioContext);
	} else {
		GP::Argument::Handle lArg =
			castHandleT<GP::Argument>(lTree->getPrimitiveSet(ioContext).getPrimitiveByName(mArgsName));
		if(lArg == NULL) {
			std::string lMessage = "The argument named '";
			lMessage += mArgsName;
			lMessage += " associated to the invoker named '";
			lMessage += getName();
			lMessage += "' does not refer to a valid primitive in the set";
			lMessage += " of the tree associated to the invoker.";
			throw Beagle_RunTimeExceptionM(lMessage);
		}
		lArg->pushExecutionContext(getNumberArguments(), ioContext);
		try {
			invoke(outResult, lTree, ioContext);
		} catch(...) {
			// Pop the frames of this call, so that a caller that catches the
			// exception (a node or time limit, for example) can run again.
			lArg->popExecutionContext();
			throw;
		}
		lArg->popExecutionContext();
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether the primitive set may cache this primitive's weight for an
 *    arity.
 *  \param inNumberArguments Arity asked by the draw.
 *  \return False when \p inNumberArguments or the primitive's own arity is eAny
 *    (so always false for a usual generator, whose weight depends on the
 *    context); for eBranch, true only if the primitive has no argument; otherwise
 *    true if the primitive's arity equals \p inNumberArguments.
 */
bool GP::Invoker::isSelectionWeightStable(unsigned int inNumberArguments) const
{
	Beagle_StackTraceBeginM();
	const unsigned int lNbArgsPrimit = getNumberArguments();
	if((inNumberArguments == GP::Primitive::eAny) ||
	   (lNbArgsPrimit == GP::Primitive::eAny))
		return false;
	else if(inNumberArguments == GP::Primitive::eBranch) {
		return (lNbArgsPrimit == 0);
	}
	return (lNbArgsPrimit == inNumberArguments);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the called tree's index and the arity from the node's element.
 *  \param inIter Element of the node, named after the primitive.
 *  \param ioContext Evolutionary context.
 *  \throw Beagle::IOException If \p inIter is not an element or its name is not
 *    the primitive's (from Beagle::GP::Primitive::readWithContext()).
 *
 *  The attribute `id`, if present, sets the index; the arity is the number of
 *  child elements. Beagle::GP::Tree calls it on the instance returned by
 *  giveReference().
 */
void GP::Invoker::readWithContext(Beagle::XML::ConstIterator inIter, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	GP::Primitive::readWithContext(inIter, ioContext);
	std::string lIndexValue = inIter->getAttribute("id");
	if(lIndexValue.empty() == false) mIndex = str2uint(lIndexValue);
	unsigned int lArgsCount = 0;
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if(lChild->getType() == Beagle::XML::eData) ++lArgsCount;
	}
	setNumberArguments(lArgsCount);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks that the bound tree may be called from the node's position.
 *  \param ioContext GP context, with the call stack set to this node.
 *  \return True if the index is among getCandidatesToInvoke() for the
 *    invoker's arity and Beagle::GP::Primitive::validate() accepts the node;
 *    false otherwise.
 */
bool GP::Invoker::validate(GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	std::vector<unsigned int> lCandidates;
	getCandidatesToInvoke(lCandidates, getNumberArguments(), ioContext);
	for(unsigned int i = 0; i < lCandidates.size(); ++i) {
		if(mIndex == lCandidates[i]) return GP::Primitive::validate(ioContext);
	}
	return false;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the index of the called tree as the attribute `id`.
 *  \param ioStreamer Streamer whose open element (the node) receives the attribute.
 *  \param inIndent Whether the output is indented; not used.
 *
 *  Writes nothing for a generator.
 */
void GP::Invoker::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	if(mIndex != eGenerator) ioStreamer.insertAttribute("id", uint2str(mIndex));
	Beagle_StackTraceEndM();
}
