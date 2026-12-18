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
 *  \file   Beagle/Core/RandomizerMulti.cpp
 *  \brief  Source code of class RandomizerMulti.
 *	\author Felix-Antoine Fortin
 *	\author Francois-Michel De Rainville
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <string>
#include <typeinfo>
#include <vector>

namespace
{

// The error raised when a milestone's randomizers do not match the thread count.
std::string threadCountMismatch(unsigned int inRestored, unsigned int inThreads)
{
	using Beagle::uint2str;
	return std::string("The milestone has ") + uint2str(inRestored) +
		std::string(" randomizers, and this run has ") + uint2str(inThreads) +
		std::string(" threads; set OMP_NUM_THREADS=") + uint2str(inRestored) +
#if defined(BEAGLE_USE_OMP_R)
		std::string(" or ec.omp.threads=") + uint2str(inRestored) +
#endif // BEAGLE_USE_OMP_R
		std::string(" to restart from it.");
}

}

/*!
 *  \brief Constructs the component, named "RandomizerMulti".
 *  \param inRandomizers Randomizers to use, for example instances of a Randomizer
 *    subclass; NULL (the default) gives a bag with one plain Randomizer.
 *
 *  init() keeps the bag only if it has one randomizer per thread; otherwise it
 *  replaces it with plain Randomizer objects, or stops with an error if the bag
 *  holds a Randomizer subclass.
 */
Beagle::RandomizerMulti::RandomizerMulti(Randomizer::Bag::Handle inRandomizers) :
	Beagle::Component("RandomizerMulti"),
	mRandomizers(inRandomizers),
	mRestoredCount(0)
{
	if(mRandomizers == 0) {
		mRandomizers = new Randomizer::Bag(1);
		(*mRandomizers)[0] = new Randomizer;
	}
}

/*!
 *  \brief Registers `ec.rand.seed` as a ULongArray (default: one value, 0).
 *  \param ioSystem System whose register receives the parameter.
 *
 *  Also marks the randomizers of the bag as registered: they have no
 *  parameter of their own, since init() seeds them.
 */
void Beagle::RandomizerMulti::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	std::ostringstream lStream;
	lStream << "Randomizer seed. One value seeds thread 0, and the seeds of the other threads are "
	        << "derived from it; a list gives one seed per thread. Thread 0 uses only the low 32 bits "
	        << "of its seed, while the derivation mixes all 64 bits. A zero value means that ";
#ifdef BEAGLE_HAVE_DEV_URANDOM
	lStream << "the seed will be initialized using the /dev/urandom device.";
#else // BEAGLE_HAVE_DEV_URANDOM
	lStream << "the seed will be initialized using the current system time.";
#endif // BEAGLE_HAVE_DEV_URANDOM
	lStream << " The drawn seed replaces the zero in the register.";
	Register::Description lDescription(
		"Randomizer seed",
		"ULongArray",
		"0",
		lStream.str());

	mRegisteredSeed = castHandleT<ULongArray>(
		ioSystem.getRegister().insertEntry("ec.rand.seed", new ULongArray(1, 0), lDescription));
	// The randomizers of the threads do not register ec.rand.seed: init() seeds them.
	for(unsigned int i = 0; i < mRandomizers->size(); ++i) (*mRandomizers)[i]->setRegisteredFlag(true);
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Seeds the randomizer of each thread from `ec.rand.seed`.
 *  \param ioSystem Evolutionary system; its OpenMP component gives the thread
 *    count and its logger receives the seeds used.
 *  \throw Beagle::RunTimeException If `ec.rand.seed` has neither one value nor one
 *    value per thread, if the randomizers were read from a milestone written
 *    with another thread count, or if the bag given to the constructor holds a
 *    Randomizer subclass and does not have one randomizer per thread.
 *
 *  With one value, thread i gets deriveThreadSeed(value, i), so that one seed fixes every
 *  thread's stream and a one-thread run uses the value as given; a value of 0 is first
 *  replaced by one drawn seed, written back to the register so that it reruns the run.
 *  With one value per thread, thread i gets value i, and a value of 0 is replaced by a
 *  drawn seed (written back to the register). The seeds are resolved in thread order,
 *  outside any parallel region, and logged once. The register keeps the values as
 *  given (with drawn values in place of zeros).
 */
void Beagle::RandomizerMulti::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	OpenMP::Handle     lOpenMP = castHandleT<OpenMP>(ioSystem.getComponent("OpenMP"));
	const unsigned int lNumThreads = lOpenMP->getMaxNumThreads();
	// A command-line ec.omp.threads given after -OBrestart changes the thread count
	// once the milestone is read: the restored randomizers no longer fit the run.
	if((mRestoredCount != 0) && (mRestoredCount != lNumThreads))
		throw Beagle_RunTimeExceptionM(threadCountMismatch(mRestoredCount, lNumThreads));
	const unsigned int lNumSeeds = mRegisteredSeed->size();
	if((lNumSeeds != 1) && (lNumSeeds != lNumThreads)) {
		throw Beagle_RunTimeExceptionM(std::string("ec.rand.seed has ") + uint2str(lNumSeeds) +
		                               std::string(" values, and this run has ") + uint2str(lNumThreads) +
		                               std::string(" threads: give one seed (the seed of each thread is derived from it) or one seed per thread"));
	}

	std::vector<unsigned long> lSeeds(lNumThreads);
	if(lNumSeeds == 1) {
		if((*mRegisteredSeed)[0] == 0) (*mRegisteredSeed)[0] = Randomizer::drawSeed();
		for(unsigned int i = 0; i < lNumThreads; ++i) lSeeds[i] = deriveThreadSeed((*mRegisteredSeed)[0], i);
	} else {
		for(unsigned int i = 0; i < lNumThreads; ++i) {
			if((*mRegisteredSeed)[i] == 0) (*mRegisteredSeed)[i] = Randomizer::drawSeed();
			lSeeds[i] = (*mRegisteredSeed)[i];
		}
	}

	if(mRandomizers->size() != lNumThreads) {
		// Plain randomizers replace the bag; randomizers of a user subclass would
		// be lost, so that bag must have one randomizer per thread.
		for(unsigned int i = 0; i < mRandomizers->size(); ++i) {
			if(((*mRandomizers)[i] != NULL) && (typeid(*(*mRandomizers)[i]) != typeid(Randomizer))) {
				throw Beagle_RunTimeExceptionM(std::string("RandomizerMulti was given ") + uint2str(mRandomizers->size()) +
				                               std::string(" randomizers of a Randomizer subclass, and this run has ") +
				                               uint2str(lNumThreads) + std::string(" threads: give one randomizer per thread"));
			}
		}
		mRandomizers = new Randomizer::Bag(lNumThreads);
	}
	std::string lSeedsUsed;
	for(unsigned int i = 0; i < lNumThreads; ++i) {
		if((*mRandomizers)[i] == NULL) {
			(*mRandomizers)[i] = new Randomizer;
			(*mRandomizers)[i]->setRegisteredFlag(true);
		}
		(*mRandomizers)[i]->initWithSeed(lSeeds[i], ioSystem);
		(*mRandomizers)[i]->setInitializedFlag(true);
		if(i != 0) lSeedsUsed += ", ";
		lSeedsUsed += uint2str(lSeeds[i]);
	}
	Beagle_LogBasicM(
		ioSystem.getLogger(),
		std::string("Randomizer seeds used: ") + lSeedsUsed);
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Reads the randomizer of each thread from the component's XML element.
 *  \param inIter XML element `<RandomizerMulti>`.
 *  \param ioSystem Evolutionary system; its OpenMP component gives the thread count.
 *  \throw Beagle::IOException If the element is not `<RandomizerMulti>`, or a
 *    child is not a valid `<Randomizer>` element.
 *  \throw Beagle::RunTimeException If the element holds randomizers, but not one
 *    per thread, or if the bag holds randomizers of a Randomizer subclass, but
 *    not one per randomizer of the element.
 *
 *  Child nodes other than elements (comments) are skipped. An element without
 *  child element (a milestone written before init()) changes nothing.
 *  Otherwise each child is read into the randomizer of its thread: when the bag
 *  already holds one randomizer per child (those given to the constructor or
 *  made by init()), they are kept, so that a Randomizer subclass survives a
 *  restart (since 4.0; it was replaced by a plain Randomizer); otherwise the bag
 *  is replaced by plain randomizers, as init() does. init() later checks the
 *  thread count again; see the class description.
 */
void Beagle::RandomizerMulti::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "RandomizerMulti"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <RandomizerMulti> expected!");

	OpenMP::Handle lOpenMP = castHandleT<OpenMP>(ioSystem.getComponent("OpenMP"));
	// Count the elements only: a milestone may hold comments.
	unsigned int lCount = 0;
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if(lChild->getType() == Beagle::XML::eData) ++lCount;
	}
	if(lCount == 0)
		return;
	else if(lCount != lOpenMP->getMaxNumThreads())
		throw Beagle_RunTimeExceptionM(threadCountMismatch(lCount, lOpenMP->getMaxNumThreads()));

	// The randomizers of the bag, which may be of a user subclass, read the
	// milestone in place when there is one per thread; otherwise plain ones are
	// allocated, as init() does.
	if(mRandomizers->size() != lCount) {
		for(unsigned int i = 0; i < mRandomizers->size(); ++i) {
			if(((*mRandomizers)[i] != NULL) && (typeid(*(*mRandomizers)[i]) != typeid(Randomizer))) {
				throw Beagle_RunTimeExceptionM(std::string("RandomizerMulti was given ") + uint2str(mRandomizers->size()) +
				                               std::string(" randomizers of a Randomizer subclass, and the milestone has ") +
				                               uint2str(lCount) + std::string(": give one randomizer per thread"));
			}
		}
		mRandomizers = new Randomizer::Bag(lCount);
	}
	unsigned int i = 0;
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if(lChild->getType() != Beagle::XML::eData) continue;
		if((*mRandomizers)[i] == NULL) (*mRandomizers)[i] = new Randomizer;
		(*mRandomizers)[i]->readWithSystem(lChild, ioSystem);
		++i;
	}
	mRestoredCount = mRandomizers->size();
	Beagle_StackTraceEndM();
}

/*!
 *  \brief Writes the component's element, with the randomizer of each thread once initialized.
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the output is indented.
 */
void Beagle::RandomizerMulti::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag(getName(), inIndent);
	if(isInitialized()) {
		for(unsigned int i = 0; i < mRandomizers->size(); ++i)
			(*mRandomizers)[i]->write(ioStreamer, inIndent);
	}
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
