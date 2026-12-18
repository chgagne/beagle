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
 *  \file   Beagle/GP/Argument.cpp
 *  \brief  Implementation of the class GP::Argument.
 *  \author Christian Gagne
 *  \author Matthew Walker
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI

using namespace Beagle;


/*!
 *  \brief Constructs an argument primitive with new shared data.
 *  \param inValueAlloc Allocator of the argument values (for example
 *    `Double::Alloc`).
 *  \param inEvalMode Evaluation mode (Beagle::GP::Argument::ArgumentsEvaluationMode),
 *    eCaching by default.
 *  \param inIndex Index of the argument; eGenerator (the default) for a generator.
 *  \param inName Name of the primitive; invokers find it in the called tree's
 *    primitive set by this name.
 */
GP::Argument::Argument(Object::Alloc::Handle inValueAlloc,
                       unsigned int          inEvalMode,
                       unsigned int          inIndex,
                       std::string           inName) :
	GP::Primitive(0, inName),
	mSharedData(new SharedData(inValueAlloc, inEvalMode)),
	mIndex(inIndex)
{ }


/*!
 *  \brief Constructs a generator named `ARG` of Beagle::Double values in eCaching
 *    mode; used by the allocator (factory name `GP-Argument`) only.
 */
GP::Argument::Argument() :
	GP::Primitive(0, "ARG"),
	mSharedData(new SharedData(new Double::Alloc, eCaching)),
	mIndex(eGenerator)
{ }


/*!
 *  \brief Constructs an instance that shares the data of its generator.
 *  \param inSharedData Shared data of the generator.
 *  \param inIndex Index of the argument.
 *  \param inName Name of the primitive (the generator's).
 */
GP::Argument::Argument(GP::Argument::SharedData::Handle inSharedData,
                       unsigned int                     inIndex,
                       std::string                      inName) :
	GP::Primitive(0, inName),
	mSharedData(inSharedData),
	mIndex(inIndex)
{ }


/*!
 *  \brief Creates an instance of this argument with the given index.
 *  \param inIndex Index of the argument the instance stands for.
 *  \return A new Beagle::GP::Argument with the same name and shared data.
 *    Beagle::GP::ArgumentT overrides it to create an instance of its own type.
 */
GP::Argument::Handle GP::Argument::generateArgument(unsigned int inIndex) const
{
	Beagle_StackTraceBeginM();
	return new GP::Argument(mSharedData, inIndex, getName());
	Beagle_StackTraceEndM();
}


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type of the argument values (strongly typed GP).
 *  \return The type_info of an object allocated by the value allocator. An object
 *    is allocated at each call.
 */
const std::type_info* GP::Argument::getReturnType(GP::Context&) const
{
	Beagle_StackTraceBeginM();
	Object::Handle lObjPtr = mSharedData->mTypeAllocator->allocate();
	const Object&  lObj = *lObjPtr;
	return &typeid(lObj);
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Returns the weight of the argument when a primitive is drawn for a node.
 *  \param inNumberArguments Arity requested for the node.
 *  \param ioContext Context giving the current tree.
 *  \return 0 in tree 0, or when the request is for a branch (an arity other than
 *    0 and Beagle::GP::Primitive::eAny), or when the current tree has no
 *    argument; otherwise the current tree's number of arguments.
 */
double GP::Argument::getSelectionWeight(unsigned int inNumberArguments,
                                        GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	if(ioContext.getGenotypeIndex() == 0) return 0.0;
	if((inNumberArguments == 0) || (inNumberArguments == GP::Primitive::eAny)) {
		const unsigned int lTreeNbArgs = ioContext.getGenotype().getNumberArguments();
		if(lTreeNbArgs > 0) return double(lTreeNbArgs);
	}
	return 0.0;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the primitive to put in a node: this instance, or a new one
 *    drawn by a generator.
 *  \param inNumberArguments Unused: an argument is always a terminal.
 *  \param ioContext Context giving the current tree and the randomizer.
 *  \return This primitive if it is an instance; for a generator, a new instance
 *    whose index is drawn uniformly among the current tree's arguments.
 *
 *  The current tree must have at least one argument (checked in Debug builds
 *  only); getSelectionWeight() ensures it when the primitive set draws the
 *  generator.
 */
GP::Primitive::Handle GP::Argument::giveReference(unsigned int /*inNumberArguments*/, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(mIndex != eGenerator) return this;
	const unsigned int lTreeNbArgs = ioContext.getGenotype().getNumberArguments();
	Beagle_AssertM(lTreeNbArgs > 0);
	const unsigned int lGenIndex =
		ioContext.getSystem().getRandomizer().rollInteger(0, (lTreeNbArgs - 1));
	return generateArgument(lGenIndex);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the value of the argument for the current call.
 *  \param outResult Receives the value; it must be of the argument's value type.
 *  \param ioContext Context of the interpretation, inside the called tree.
 *  \throw Beagle::InternalException If the shared evaluation mode is not one of
 *    ArgumentsEvaluationMode.
 *
 *  In ePreCompute mode, copies the value from the top value frame. In
 *  eJustInTime mode, evaluates the argument (forceEvaluation()). In eCaching mode,
 *  copies the cached value if the slot is set; otherwise takes the value frame
 *  off the stack, evaluates the argument, puts the frame back and stores a clone
 *  of the value in it. See the class description for the frames.
 */
void GP::Argument::execute(GP::Datum& outResult, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Executing the ") + uint2ordinal(mIndex + 1) + " argument");
	switch(mSharedData->mEvalMode) {
		case ePreCompute:
			// The result of evaluating the argument has already been calculated.
			Beagle_AssertM(mIndex < mSharedData->mCaches.local().back()->size());
			mSharedData->mTypeAllocator->copy(outResult, *(*mSharedData->mCaches.local().back())[mIndex]);
			break;
		case eJustInTime:
			// Evaluate the argument because we're not caching them.
			forceEvaluation(outResult, ioContext);
			break;
		case eCaching:
			// Check first if the argument has been evaluated (i.e. is it in the cache?)
			// If it has been evaluated then get it from the cache; otherwise evaluate it.
			Beagle_AssertM(mIndex < mSharedData->mCaches.local().back()->size());
			if((*mSharedData->mCaches.local().back())[mIndex] != NULL) {
				Beagle_LogDebugM(
					ioContext.getSystem().getLogger(),
					"Getting result from the cache");
				mSharedData->mTypeAllocator->copy(outResult, *(*mSharedData->mCaches.local().back())[mIndex]);
			} else {
				Object::Bag::Handle lCurrentCache = mSharedData->mCaches.local().back();
				mSharedData->mCaches.local().pop_back();
				try {
					forceEvaluation(outResult, ioContext);
				} catch(...) {
					// Put the frame back, so that the invoker's pop stays balanced.
					mSharedData->mCaches.local().push_back(lCurrentCache);
					throw;
				}
				mSharedData->mCaches.local().push_back(lCurrentCache);
				(*lCurrentCache)[mIndex] = mSharedData->mTypeAllocator->clone(outResult);
				Beagle_LogDebugM(
					ioContext.getSystem().getLogger(),
					"Result added to cache");
			}
			break;
		default:
			throw Beagle_InternalExceptionM(std::string("Undefined evaluation mode (") +
			                                uint2str(mSharedData->mEvalMode) + std::string(") for arguments!"));
	}

	Beagle_StackTraceEndM();
}

/*!
 *  \brief Evaluates the argument's expression, the child of the invoker node, in
 *    the caller's saved context.
 *  \param outResult Receives the value.
 *  \param ioContext Context of the interpretation, inside the called tree.
 *
 *  Takes the top context frame off the thread's stack, copies the node counter,
 *  the limits and the timer of \p ioContext into it, executes child mIndex of the
 *  invoker node (Beagle::GP::Primitive::getArgument()), copies the counter, the
 *  limits and the timer back, and puts the frame back on the stack. Used in
 *  eCaching and eJustInTime modes only; it has no frame to use in ePreCompute
 *  mode.
 */
void GP::Argument::forceEvaluation(GP::Datum& outResult, GP::Context& ioContext)
{
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		std::string("Evaluating the ") + uint2ordinal(mIndex + 1) + " argument");

	GP::Context::Handle lActualContext = mSharedData->mEvalContext.local().back();
	mSharedData->mEvalContext.local().pop_back();
	lActualContext->setAllowedNodesExecution(ioContext.getAllowedNodesExecution());
	lActualContext->setAllowedExecutionTime(ioContext.getAllowedExecutionTime());
	lActualContext->setNodesExecutionCount(ioContext.getNodesExecutionCount());
	lActualContext->getExecutionTimer() = ioContext.getExecutionTimer();
	try {
		getArgument(mIndex, outResult, *lActualContext);
	} catch(...) {
		// Put the frame back, so that the invoker's pop stays balanced.
		mSharedData->mEvalContext.local().push_back(lActualContext);
		throw;
	}
	ioContext.getExecutionTimer() = lActualContext->getExecutionTimer();
	ioContext.setNodesExecutionCount(lActualContext->getNodesExecutionCount());
	ioContext.setAllowedExecutionTime(lActualContext->getAllowedExecutionTime());
	ioContext.setAllowedNodesExecution(lActualContext->getAllowedNodesExecution());
	mSharedData->mEvalContext.local().push_back(lActualContext);
}


/*!
 *  \brief Tells whether the selection weight is the same in every context.
 *  \param inNumberArguments Arity requested for the node.
 *  \return False for 0 and Beagle::GP::Primitive::eAny, where the weight depends
 *    on the current tree (getSelectionWeight()); true otherwise, where it is
 *    always 0.
 */
bool GP::Argument::isSelectionWeightStable(unsigned int inNumberArguments) const
{
	Beagle_StackTraceBeginM();
	if((inNumberArguments == 0) || (inNumberArguments == GP::Primitive::eAny)) return false;
	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Pushes the frames of a new call on the calling thread's stacks.
 *  \param inNumberArguments Number of arguments of the called tree.
 *  \param ioContext Context of the caller, set to the invoker node.
 *  \throw Beagle::InternalException If the shared evaluation mode is not one of
 *    ArgumentsEvaluationMode.
 *
 *  Called by Beagle::GP::Invoker::execute() on the generator found in the called
 *  tree's primitive set, before the call. eCaching pushes an empty value bag and
 *  a clone of \p ioContext (made by the allocator of the `Context` concept);
 *  eJustInTime pushes the clone only; ePreCompute evaluates the children of the
 *  invoker node in order, in \p ioContext, and pushes the bag of their values.
 */
void GP::Argument::pushExecutionContext(unsigned int inNumberArguments, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	switch(mSharedData->mEvalMode) {
		case eCaching: {
			Object::Bag::Handle lNewCache = new Object::Bag(inNumberArguments, NULL);
			mSharedData->mCaches.local().push_back(lNewCache);
			Context::Alloc::Handle lContextAlloc =
				castHandleT<Context::Alloc>(ioContext.getSystem().getFactory().getConceptAllocator("Context"));
			GP::Context::Handle lNewEvalContext =
				castHandleT<GP::Context>(lContextAlloc->clone(ioContext));
			mSharedData->mEvalContext.local().push_back(lNewEvalContext);
			break;
		}
		case eJustInTime: {
			Context::Alloc::Handle lContextAlloc =
				castHandleT<Context::Alloc>(ioContext.getSystem().getFactory().getConceptAllocator("Context"));
			GP::Context::Handle lNewEvalContext =
				castHandleT<GP::Context>(lContextAlloc->clone(ioContext));
			mSharedData->mEvalContext.local().push_back(lNewEvalContext);
			break;
		}
		case ePreCompute: {
			Object::Bag::Handle lNewCache = new Object::Bag(inNumberArguments, NULL);
			lNewCache->resize(inNumberArguments);
			for(unsigned int i = 0; i < inNumberArguments; ++i) {
				Object::Handle lArgI = mSharedData->mTypeAllocator->allocate();
				getArgument(i, *lArgI, ioContext);
				(*lNewCache)[i] = lArgI;
			}
			mSharedData->mCaches.local().push_back(lNewCache);
			break;
		}
		default: {
			throw Beagle_InternalExceptionM(std::string("Undefined evaluation mode (") +
			                                uint2str(mSharedData->mEvalMode) + std::string(") for the arguments!"));
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Removes the frames of the call that just ended (see
 *    pushExecutionContext()).
 *  \throw Beagle::InternalException If the shared evaluation mode is not one of
 *    ArgumentsEvaluationMode.
 */
void GP::Argument::popExecutionContext()
{
	Beagle_StackTraceBeginM();
	switch(mSharedData->mEvalMode) {
		case eCaching: {
			mSharedData->mCaches.local().pop_back();
			mSharedData->mEvalContext.local().pop_back();
			break;
		}
		case eJustInTime: {
			mSharedData->mEvalContext.local().pop_back();
			break;
		}
		case ePreCompute: {
			mSharedData->mCaches.local().pop_back();
			break;
		}
		default: {
			throw Beagle_InternalExceptionM(std::string("Undefined evaluation mode (") +
			                                uint2str(mSharedData->mEvalMode) + std::string(") for the arguments!"));
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the number of threads that will execute the arguments.
 *  \param inCount Number of threads of the coming parallel evaluations.
 *
 *  Resizes the per-thread frame stacks of the data shared by the generator and
 *  its instances; existing slots keep their content. Call only outside parallel
 *  regions.
 */
void GP::Argument::setNumberOfThreads(unsigned int inCount)
{
	Beagle_StackTraceBeginM();
	mSharedData->resize(inCount);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads an argument node of a tree.
 *  \param inIter XML element of the node, named after the primitive.
 *  \param ioContext Context whose genotype is the tree being read.
 *  \throw Beagle::IOException If the element is not a tag of the primitive's name.
 *
 *  Sets the index from the attribute `id` when present; the index is checked
 *  against the tree's number of arguments in Debug builds only. Without `id`, the
 *  index drawn when the node was created is kept.
 */
void GP::Argument::readWithContext(Beagle::XML::ConstIterator inIter, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	GP::Primitive::readWithContext(inIter, ioContext);
	std::string lIndexValue = inIter->getAttribute("id");
	if(lIndexValue.empty() == false) {
		mIndex = str2uint(lIndexValue);
		Beagle_AssertM(mIndex < ioContext.getGenotype().getNumberArguments());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks that the argument may stand at the context's node.
 *  \param ioContext Context set to the node (Beagle::GP::Tree::setContextToNode()).
 *  \return False if Beagle::GP::Primitive::validate() rejects the node's types, if
 *    the tree is tree 0, or if the index is not below the tree's number of
 *    arguments; true otherwise.
 */
bool GP::Argument::validate(GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	if(GP::Primitive::validate(ioContext) == false) return false;
	if(ioContext.getGenotypeIndex() == 0) return false;
	if(mIndex >= ioContext.getGenotype().getNumberArguments()) return false;
	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the attribute `id`, the argument's index, unless the primitive is
 *    a generator.
 *  \param ioStreamer XML streamer, inside the node's element.
 *  \param inIndent Unused.
 */
void GP::Argument::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	if(mIndex != eGenerator) ioStreamer.insertAttribute("id", uint2str(mIndex));
	Beagle_StackTraceEndM();
}
