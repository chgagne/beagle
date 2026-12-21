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
 *  \file   Beagle/GP/PrimitiveSuperSet.cpp
 *  \brief  Implementation of the type GP::PrimitiveSuperSet.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs a super set with no primitive set and the predefined primitives
 *    in its map (see the class description).
 */
GP::PrimitiveSuperSet::PrimitiveSuperSet() :
	Component("GP-PrimitiveSuperSet")
{
	Beagle_StackTraceBeginM();
	addBasicPrimitives();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds the predefined primitives of the library to the map, under their
 *    default names.
 *
 *  Called by the constructor. The table of names is in the class description.
 */
void GP::PrimitiveSuperSet::addBasicPrimitives()
{
	Beagle_StackTraceBeginM();
	addPrimitive(new GP::ADF);
	addPrimitive(new GP::ADF(GP::Invoker::eGenerator, GP::Primitive::eAny, "ADFI", "ARGI"));
	addPrimitive(new GP::ADF(GP::Invoker::eGenerator, GP::Primitive::eAny, "ADFB", "ARGB"));
	addPrimitive(new GP::Module);
	addPrimitive(new GP::Module(GP::Invoker::eGenerator, GP::Primitive::eAny, "MODULEI", "ARGI"));
	addPrimitive(new GP::Module(GP::Invoker::eGenerator, GP::Primitive::eAny, "MODULEB", "ARGB"));
	addPrimitive(new GP::ArgumentT<Double>);
	addPrimitive(new GP::ArgumentT<Int>(GP::Argument::eCaching, GP::Argument::eGenerator, "ARGI"));
	addPrimitive(new GP::ArgumentT<Bool>(GP::Argument::eCaching, GP::Argument::eGenerator, "ARGB"));
	addPrimitive(new GP::IfThenElseT<Double>("IFTE"));
	addPrimitive(new GP::IfThenElseT<Int>("IFTEI"));
	addPrimitive(new GP::IfThenElseT<Bool>("IFTEB"));
	addPrimitive(new GP::AbsT<Double>("ABS"));
	addPrimitive(new GP::AbsT<Int>("ABSI"));
	addPrimitive(new GP::Add);
	addPrimitive(new GP::AddT<Int>("ADDI"));
	addPrimitive(new GP::Subtract);
	addPrimitive(new GP::SubtractT<Int>("SUBI"));
	addPrimitive(new GP::Multiply);
	addPrimitive(new GP::MultiplyT<Int>("MULI"));
	addPrimitive(new GP::Divide);
	addPrimitive(new GP::Sin);
	addPrimitive(new GP::Cos);
	addPrimitive(new GP::Exp);
	addPrimitive(new GP::Log);
	addPrimitive(new GP::EphemeralDouble);
	addPrimitive(new GP::And);
	addPrimitive(new GP::Or);
	addPrimitive(new GP::Not);
	addPrimitive(new GP::Nand);
	addPrimitive(new GP::Nor);
	addPrimitive(new GP::Xor);
	addPrimitive(new GP::BitwiseAnd);
	addPrimitive(new GP::BitwiseOr);
	addPrimitive(new GP::BitwiseNand);
	addPrimitive(new GP::BitwiseNor);
	addPrimitive(new GP::BitwiseNot);
	addPrimitive(new GP::BitwiseXor);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Initializes the super set: marks the primitives of its sets (ownSetPrimitives()).
 *  \param ioSystem System that holds the super set.
 *
 *  Called by Beagle::System::initComponents(), after the configuration and any
 *  milestone have been read and before the first tree is built.
 */
void GP::PrimitiveSuperSet::init(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Component::init(ioSystem);
	ownSetPrimitives(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Records the primitives of every set in the System's owner of uncounted objects.
 *  \param ioSystem System that holds the super set; its
 *    Beagle::System::getUncountedOwner() receives the primitives.
 *
 *  Each primitive not yet owned for \p ioSystem is marked with
 *  Beagle::Object::addUncountedOwner() and recorded; from then on, the nodes of
 *  the trees do not count their references to it, and the System releases it
 *  when it is destroyed (see the class description, Ownership of the
 *  primitives). A primitive owned already for another System (shared
 *  primitives) gets this System as a second owner. A primitive that cannot be
 *  marked (it has 2^24 counted references or more) stays counted. Calling the
 *  method again records only the primitives inserted since.
 *
 *  Called by init() and readWithSystem(); call it outside parallel regions.
 */
void GP::PrimitiveSuperSet::ownSetPrimitives(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle::UncountedOwner& lOwner = ioSystem.getUncountedOwner();
	for(unsigned int i = 0; i < mPrimitSets.size(); ++i) {
		if(mPrimitSets[i] == NULL) continue;
		GP::PrimitiveSet& lSet = *mPrimitSets[i];
		for(unsigned int j = 0; j < lSet.size(); ++j) lOwner.own(lSet[j].getPointer());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the parameters of the primitives of every set.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::Component::registerParams(), then
 *  Beagle::GP::PrimitiveSet::registerParams() on each set. The primitives of the map
 *  that no set holds are not registered.
 */
void GP::PrimitiveSuperSet::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Component::registerParams(ioSystem);
	Beagle_AddToLogBufferM(
		ioSystem.getLogger(),
		Beagle::Logger::eDetailed,
		"Registering the parameters of the primitive superset");
	for(unsigned int i = 0; i < mPrimitSets.size(); i++) {
		Beagle_AddToLogBufferM(
			ioSystem.getLogger(),
			Beagle::Logger::eVerbose,
			std::string("Initializing ") + uint2ordinal(i + 1) + std::string(" primitive set"));
		mPrimitSets[i]->registerParams(ioSystem);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the number of threads that will execute the primitives.
 *  \param inCount Number of threads of the coming parallel evaluations.
 *
 *  Forwards to every primitive set and to every primitive of the super set's map
 *  (setting the same count twice is harmless). Call only outside parallel regions.
 */
void GP::PrimitiveSuperSet::setNumberOfThreads(unsigned int inCount)
{
	Beagle_StackTraceBeginM();
	for(unsigned int i = 0; i < mPrimitSets.size(); ++i) {
		mPrimitSets[i]->setNumberOfThreads(inCount);
	}
	for(GP::PrimitiveMap::iterator lIter = mPrimitMap.begin(); lIter != mPrimitMap.end(); ++lIter) {
		castHandleT<GP::Primitive>(lIter->second)->setNumberOfThreads(inCount);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Appends a primitive set and adds its primitives to the map.
 *  \param inPrimitiveSet Set to append; its index is the number of sets before the call.
 *  \param inReplace Passed to addPrimitive() for each primitive of the set: if true,
 *    the set's primitives replace those of the same name in the map; if false (the
 *    default), names already in the map keep their primitive.
 */
void GP::PrimitiveSuperSet::insert(GP::PrimitiveSet::Handle inPrimitiveSet, bool inReplace)
{
	Beagle_StackTraceBeginM();
	mPrimitSets.push_back(inPrimitiveSet);
	for(unsigned int i = 0; i < inPrimitiveSet->size(); ++i) addPrimitive((*inPrimitiveSet)[i], inReplace);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the primitive sets by those of a `GP-PrimitiveSuperSet` element.
 *  \param inIter The `GP-PrimitiveSuperSet` element.
 *  \param ioSystem System; its factory provides the context (concept `Context`) and the
 *    sets (concept `GP-PrimitiveSet`).
 *  \throw Beagle::IOException If the element is not `GP-PrimitiveSuperSet`, or if a set
 *    names an unknown primitive (see Beagle::GP::PrimitiveSet::readWithContext()).
 *
 *  Allocates a GP context for the System, then one new set for each
 *  `GP-PrimitiveSet` child, in order. The set read at position \e k takes the root
 *  type and the aliases of the set that was at position \e k before the call, if
 *  any, since the file holds neither. The new sets replace the old ones; the map of
 *  primitives is kept (the new sets' primitives come from it). Other children are
 *  ignored. An element with no `GP-PrimitiveSet` child leaves the super set without
 *  sets. The primitives of the new sets are then marked (ownSetPrimitives()); those
 *  of the replaced sets stay owned.
 */
void GP::PrimitiveSuperSet::readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "GP-PrimitiveSuperSet"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <GP-PrimitiveSuperSet> expected!");
	const Factory&         lFactory = ioSystem.getFactory();
	Context::Alloc::Handle lContextAlloc =
		castHandleT<Context::Alloc>(lFactory.getConceptAllocator("Context"));
	GP::Context::Handle lGPContext =
		castHandleT<GP::Context>(lContextAlloc->allocate());
	lGPContext->setSystemHandle(System::Handle(&ioSystem));
	GP::PrimitiveSet::Alloc::Handle lPrimitSetsAlloc =
		castHandleT<GP::PrimitiveSet::Alloc>(lFactory.getConceptAllocator("GP-PrimitiveSet"));
	// The sets read replace the current ones; the k-th one keeps the root type
	// (set in code; the file does not hold it) and the aliases
	// (GP::PrimitiveSet::addAlias()) of the current k-th set, so that legacy
	// primitive names in the file still resolve.
	GP::PrimitiveSet::Bag lPreviousSets = mPrimitSets;
	mPrimitSets.clear();
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "GP-PrimitiveSet")) {
			GP::PrimitiveSet::Handle lPrimitSet =
				castHandleT<GP::PrimitiveSet>(lPrimitSetsAlloc->allocate());
			if(mPrimitSets.size() < lPreviousSets.size()) {
#ifdef BEAGLE_HAVE_RTTI
				lPrimitSet->setRootType(lPreviousSets[mPrimitSets.size()]->getRootType());
#endif // BEAGLE_HAVE_RTTI
				const std::map<std::string, std::string>& lAliases = lPreviousSets[mPrimitSets.size()]->getAliases();
				for(std::map<std::string, std::string>::const_iterator lIt = lAliases.begin(); lIt != lAliases.end(); ++lIt)
					lPrimitSet->addAlias(lIt->first, lIt->second);
			}
			lPrimitSet->readWithContext(lChild, *lGPContext);
			mPrimitSets.push_back(lPrimitSet);
		}
	}
	ownSetPrimitives(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the super set as a `GP-PrimitiveSuperSet` element holding its sets.
 *  \param ioStreamer XML streamer to write the super set into.
 *  \param inIndent Whether XML output should be indented.
 *
 *  The map of primitives is not written (see the class description).
 */
void GP::PrimitiveSuperSet::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("GP-PrimitiveSuperSet", inIndent);
	for(unsigned int i = 0; i < mPrimitSets.size(); i++) mPrimitSets[i]->write(ioStreamer, inIndent);
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
