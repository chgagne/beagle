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
 *  \file   Beagle/GP/PrimitiveSet.cpp
 *  \brief  Implementation of the type GP::PrimitiveSet.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include <exception>

#include "Beagle/GP.hpp"

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>
#endif // BEAGLE_HAVE_OPENMP

using namespace Beagle;


namespace
{

/*!
 *  \brief Tells whether the caller runs inside an active OpenMP parallel region.
 *  \return omp_in_parallel() in an OpenMP build; false otherwise.
 */
inline bool inParallelRegion()
{
#ifdef BEAGLE_HAVE_OPENMP
	return omp_in_parallel() != 0;
#else  // BEAGLE_HAVE_OPENMP
	return false;
#endif // BEAGLE_HAVE_OPENMP
}

} // namespace


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Constructs an empty primitive set.
 *  \param inRootType Type the root of the trees using the set must return; NULL (the
 *    default) for any type. Used only with strongly typed GP.
 */
GP::PrimitiveSet::PrimitiveSet(const std::type_info* inRootType) :
	mRootType(inRootType)
{ }


/*!
 *  \brief Returns the root type of the trees using the set (strongly typed GP).
 *  \return The type given to the constructor or to setRootType(); NULL for any type.
 */
const std::type_info* GP::PrimitiveSet::getRootType() const
{
	Beagle_StackTraceBeginM();
	return mRootType;
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Registers the parameters of every primitive of the set.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::GP::Primitive::registerParams() on each primitive, in order.
 *  Called by Beagle::GP::PrimitiveSuperSet::registerParams().
 */
void GP::PrimitiveSet::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	Beagle_AddToLogBufferM(
		ioSystem.getLogger(),
		Beagle::Logger::eVerbose,
		"Registering parameters of primitive set");
	for(unsigned int i = 0; i < size(); i++) {
		Beagle_AddToLogBufferM(
			ioSystem.getLogger(),
			Beagle::Logger::eVerbose,
			std::string("Registering parameters of primitive '") + (*this)[i]->getName() + std::string("'"));
		(*this)[i]->registerParams(ioSystem);
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the number of threads that will execute the primitives of the set.
 *  \param inCount Number of threads of the coming parallel evaluations.
 *
 *  Forwards to every primitive of the set, then publishes the stable roulettes built
 *  so far, so that select() reads them without the critical section in the coming
 *  parallel regions (see the class description). Call only outside parallel regions.
 */
void GP::PrimitiveSet::setNumberOfThreads(unsigned int inCount)
{
	Beagle_StackTraceBeginM();
	for(unsigned int i = 0; i < size(); ++i) {
		(*this)[i]->setNumberOfThreads(inCount);
	}
	publishStableRoulettes();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Discards every roulette, built and published, so that the next selections
 *    rebuild them from the current primitives and biases.
 *
 *  insert() and readWithContext() call it. A subclass that changes the primitives
 *  or the biases through the protected members calls it too (clearing mRoulettes
 *  alone is enough outside parallel regions, as in 4.0.0). Call it only outside
 *  parallel regions: select() reads mStableRoulettes without a lock.
 */
void GP::PrimitiveSet::invalidateRoulettes()
{
	Beagle_StackTraceBeginM();
	mRoulettes.clear();
	mStableRoulettes.clear();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Copies every stable roulette of mRoulettes that is not yet published into
 *    mStableRoulettes.
 *
 *  A stable roulette is never rebuilt once built, so its copy draws as it does.
 *  Called only outside parallel regions: mStableRoulettes is read without a lock.
 */
void GP::PrimitiveSet::publishStableRoulettes()
{
	Beagle_StackTraceBeginM();
	for(RouletteMap::const_iterator lIter = mRoulettes.begin(); lIter != mRoulettes.end(); ++lIter) {
		if(lIter->second.first && (mStableRoulettes.find(lIter->first) == mStableRoulettes.end())) {
			mStableRoulettes[lIter->first] = lIter->second.second;
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Adds a primitive at the end of the set.
 *  \param inPrimitive Primitive to add; the set keeps the handle, so trees share this
 *    instance (see Beagle::GP::Primitive::giveReference()).
 *  \param inBias Selection bias of the primitive, a factor of its weight in select()
 *    (default 1); must not be negative (checked at the draw, in Debug builds).
 *  \throw Beagle::AssertException If \p inPrimitive is NULL (Debug builds only).
 *  \throw Beagle::RunTimeException If a primitive of the same name is already in the set.
 *
 *  The roulettes already built, published ones included, are cleared; the next
 *  select() rebuilds them. Do not call it while other threads draw from the set.
 */
void GP::PrimitiveSet::insert(GP::Primitive::Handle inPrimitive, double inBias)
{
	Beagle_StackTraceBeginM();
	// Check if the name is already used
	Beagle_NonNullPointerAssertM(inPrimitive);
	if(mNames.find(inPrimitive->getName()) != mNames.end()) {
		std::string lMessage = "In GP::PrimitiveSet::insert(Primitive): A primitive named '";
		lMessage += inPrimitive->getName();
		lMessage += "' is already in the primitive set.";
		throw Beagle_RunTimeExceptionM(lMessage);
	}

	// Insert primitive
	(*this).push_back(inPrimitive);
	mNames[inPrimitive->getName()] = inPrimitive;
	mSelectionBiases.push_back(inBias);
	// The cached roulettes do not hold the new primitive: rebuild them at the next selection.
	invalidateRoulettes();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Draws a primitive for a number of arguments.
 *  \param inNumberArguments The arity asked for: an exact number,
 *    Beagle::GP::Primitive::eBranch or Beagle::GP::Primitive::eAny.
 *  \param ioContext Evolutionary context; its randomizer is used, and it is passed to
 *    the primitives' getSelectionWeight().
 *  \return The drawn primitive of the set (the shared instance; the caller usually
 *    calls Beagle::GP::Primitive::giveReference() on it), or a NULL handle if no
 *    primitive has a non-zero weight for the request.
 *  \throw Beagle::AssertException If a weight is negative (Debug builds only).
 *
 *  Draws primitive \e i with a probability proportional to its selection weight times
 *  its bias; see the class description for the roulettes, their caching and the
 *  critical section. A published (stable) roulette is read without the critical
 *  section. Otherwise the roulette is found or built inside the critical section,
 *  and, when the call runs outside a parallel region and the roulette is stable, it
 *  is published for the next draws. An exception raised inside the critical
 *  section is caught and rethrown after it.
 */
GP::Primitive::Handle GP::PrimitiveSet::select(unsigned int inNumberArguments,
                                               GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	// Lock-free path: mStableRoulettes is written only outside parallel regions.
	StableRouletteMap::iterator lPublished = mStableRoulettes.find(inNumberArguments);
	if(lPublished != mStableRoulettes.end()) {
		// Outside a parallel region, a copy whose roulette is gone from mRoulettes (a
		// subclass cleared it to force a rebuild, as 4.0.0 allowed) is dropped and the
		// roulette is rebuilt below, as in 4.0.0.
		if(!inParallelRegion() && (mRoulettes.find(inNumberArguments) == mRoulettes.end())) {
			mStableRoulettes.erase(lPublished);
		} else {
			if(lPublished->second.empty()) return Primitive::Handle(NULL);
			return (*this)[lPublished->second.select(ioContext.getSystem().getRandomizer())];
		}
	}

	bool               lEmpty = false;
	unsigned int       lSelected = 0;
	std::exception_ptr lException;
	// The roulettes are shared and rebuilt here when the weights are not stable; the
	// mutation and crossover operators call select from several OpenMP threads. An
	// exception must not leave the critical section (an OpenMP structured block): it is
	// caught and rethrown after the block.
#pragma omp critical(Beagle_GP_PrimitiveSet_select)
	{
		try {
			// Get roulette for inserted primitives.
			RouletteMap::const_iterator lRouletteIter = mRoulettes.find(inNumberArguments);
			if((lRouletteIter == mRoulettes.end()) || (lRouletteIter->second.first == false)) {
				// If the roulette haven't been processed before, evaluate stability flag.
				if(lRouletteIter == mRoulettes.end()) {
					RoulettePair& lNewRoulette = mRoulettes[inNumberArguments];
					lNewRoulette.first = true;
					for(unsigned int i = 0; i < size(); ++i) {
						if((*this)[i]->isSelectionWeightStable(inNumberArguments) == false) {
							lNewRoulette.first = false;
							break;
						}
					}
				}
				// Build roulette.
				RoulettePair& lBuiltRoulette = mRoulettes[inNumberArguments];
				lBuiltRoulette.second.clear();
				for(unsigned int i = 0; i < size(); ++i) {
					const double lSelectionWeight =
						(*this)[i]->getSelectionWeight(inNumberArguments, ioContext) * mSelectionBiases[i];
					Beagle_AssertM(lSelectionWeight >= 0.0);
					if(lSelectionWeight != 0.0) lBuiltRoulette.second.insert(i, lSelectionWeight);
				}
				// Optimize if necessary.
				if(lBuiltRoulette.first) lBuiltRoulette.second.optimize();
			}

			// Get primitive from roulette
			RoulettePair&            lPair = mRoulettes[inNumberArguments];
			RouletteT<unsigned int>& lRoulette = lPair.second;
			lEmpty = lRoulette.empty();
			if(!lEmpty) lSelected = lRoulette.select(ioContext.getSystem().getRandomizer());
			// Publish a stable roulette when no other thread can read mStableRoulettes.
			if(lPair.first && !inParallelRegion()) mStableRoulettes[inNumberArguments] = lRoulette;
		} catch(...) {
			lException = std::current_exception();
		}
	}
	if(lException) std::rethrow_exception(lException);
	if(lEmpty) return Primitive::Handle(NULL);
	return (*this)[lSelected];
	Beagle_StackTraceEndM();
}


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Draws a primitive for a number of arguments and a return type (strongly typed GP).
 *  \param inNumberArguments The arity asked for: an exact number,
 *    Beagle::GP::Primitive::eBranch or Beagle::GP::Primitive::eAny.
 *  \param inDesiredType Type the primitive must return; NULL for any type.
 *  \param ioContext Evolutionary context; its randomizer is used.
 *  \return The drawn primitive of the set, or a NULL handle if none qualifies.
 *  \throw Beagle::AssertException If a weight is negative (Debug builds only).
 *
 *  As select(), restricted to the primitives whose
 *  Beagle::GP::Primitive::getReturnType() is \p inDesiredType or NULL (any primitive
 *  if \p inDesiredType is NULL). The roulette is built at each call and not kept.
 */
GP::Primitive::Handle GP::PrimitiveSet::selectWithType(unsigned int          inNumberArguments,
                                                       const std::type_info* inDesiredType,
                                                       GP::Context&          ioContext)
{
	Beagle_StackTraceBeginM();
	// Create roulette of eligible primitives.
	RouletteT<unsigned int> lRoulette;
	for(unsigned int i = 0; i < size(); ++i) {
		const std::type_info* lReturnType = (*this)[i]->getReturnType(ioContext);
		if((inDesiredType == NULL) || (lReturnType == NULL) || ((*inDesiredType) == (*lReturnType))) {
			const double lSelectionWeight =
				(*this)[i]->getSelectionWeight(inNumberArguments, ioContext) * mSelectionBiases[i];
			Beagle_AssertM(lSelectionWeight >= 0.0);
			if(lSelectionWeight != 0.0) lRoulette.insert(i, lSelectionWeight);
		}
	}

	// Get primitive from roulette
	if(lRoulette.empty()) return Primitive::Handle(NULL);
	return (*this)[lRoulette.select(ioContext.getSystem().getRandomizer())];
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Replaces the primitives of the set by those named in a `GP-PrimitiveSet` element.
 *  \param inIter The `GP-PrimitiveSet` element.
 *  \param ioContext Context giving access to the System.
 *  \throw Beagle::IOException If the element is not `GP-PrimitiveSet`, or if a
 *    `GP-Primitive` names a primitive that is not known.
 *
 *  The names are looked up in the map of the System's primitive super set
 *  (Beagle::GP::PrimitiveSuperSet::getPrimitiveMap()), so that a configuration file can
 *  use any primitive predefined there or inserted in a set in code; the System
 *  must hold that component (Beagle::System::getComponent() throws a
 *  Beagle::RunTimeException otherwise). The current primitives of the set are
 *  first added to that map. The set is then cleared
 *  (primitives, biases, names, roulettes) and each `GP-Primitive` child is inserted
 *  in order, with its `bias` attribute (default 1). A name not found is looked up
 *  again through the aliases of the set (addAlias()). Elements other than
 *  `GP-Primitive` are ignored. The root type and the aliases are kept.
 */
void GP::PrimitiveSet::readWithContext(Beagle::XML::ConstIterator inIter, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "GP-PrimitiveSet"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <GP-PrimitiveSet> expected!");

	// Add existing primitives to the super set's primitive map.
	GP::PrimitiveSuperSet::Handle lSuperSet =
		castHandleT<GP::PrimitiveSuperSet>(ioContext.getSystem().getComponent("GP-PrimitiveSuperSet"));
	for(unsigned int i = 0; i < size(); ++i) lSuperSet->addPrimitive((*this)[i]);
	GP::PrimitiveMap& lPrimitMap = lSuperSet->getPrimitiveMap();

	// Clean-up primitive set before reading.
	clear();
	mSelectionBiases.clear();
	mNames.clear();
	invalidateRoulettes();

	// Read primitives from XML file.
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "GP-Primitive")) {
			std::string                      lPrimitName = lChild->getAttribute("name");
			GP::PrimitiveMap::const_iterator lMapIter = lPrimitMap.find(lPrimitName);
			if(lMapIter == lPrimitMap.end()) {
				// A name from before a rename (addAlias()).
				std::map<std::string, std::string>::const_iterator lAlias = mAliases.find(lPrimitName);
				if(lAlias != mAliases.end()) lMapIter = lPrimitMap.find(lAlias->second);
			}
			if(lMapIter == lPrimitMap.end()) {
				std::ostringstream lOSS;
				lOSS << "primitive '" << lPrimitName;
				lOSS << "' is not a known primitive of the primitive set!";
				throw Beagle_IOExceptionNodeM(*lChild, lOSS.str());
			}
			GP::Primitive::Handle lPrimitive = castHandleT<GP::Primitive>(lMapIter->second);
			std::string           lPrimitBiasStr = lChild->getAttribute("bias");
			const double          lPrimitBias = lPrimitBiasStr.empty() ? 1.0 : str2dbl(lPrimitBiasStr);
			insert(lPrimitive, lPrimitBias);
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the set as a `GP-PrimitiveSet` element (see the class description).
 *  \param ioStreamer XML streamer to write the set into.
 *  \param inIndent Whether XML output should be indented.
 *
 *  Each primitive is a `GP-Primitive` element with its `name` and its `bias`, written
 *  with 17 significant digits so that it reads back exactly.
 */
void GP::PrimitiveSet::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("GP-PrimitiveSet", inIndent);
	for(unsigned int i = 0; i < size(); ++i) {
		ioStreamer.openTag("GP-Primitive", inIndent);
		ioStreamer.insertAttribute("name", (*this)[i]->getName());
		ioStreamer.insertAttribute("bias", dbl2str(mSelectionBiases[i], std::numeric_limits<double>::max_digits10));
		ioStreamer.closeTag();
	}
	ioStreamer.closeTag(); // PrimitiveSet
	Beagle_StackTraceEndM();
}
