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
 *  \file   Beagle/EC/CrossoverOp.cpp
 *  \brief  Source code of class CrossoverOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

#include <vector>
#include <algorithm>
#include <exception>

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>
#endif

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs a crossover operator.
 *  \param inMatingPbName Register key of the mating probability; the XML
 *    attribute `matingpb` can replace it.
 *  \param inName Name of the operator, used as its XML tag.
 */
CrossoverOp::CrossoverOp(std::string inMatingPbName, std::string inName) :
	BreederOp(inName),
	mMatingProbaName(inMatingPbName)
{ }


/*!
 *  \brief Breeds two parents with the two child breeders, mates them and returns the first.
 *  \param inBreedingPool Breeding pool passed to the two child breeders.
 *  \param inChild First child node; it and its next sibling breed the two parents.
 *  \param ioContext Evolutionary context of the first parent; the second parent is
 *    bred in a clone of it.
 *  \return The first offspring. If mate() changed the pair, its fitness is
 *    invalidated and, with a History component, it is traced with both parents.
 *    The second offspring is dropped; in a breeding loop that recycles, it
 *    becomes a spare individual (Beagle::BreederOp::giveSpare()) when nothing
 *    else holds it.
 *
 *  mate() is called whenever both children return an individual; the mating
 *  probability is not drawn here (see the class description).
 */
Individual::Handle CrossoverOp::breed(Individual::Bag&           inBreedingPool,
                                      const BreederNode::Handle& inChild,
                                      Context&                   ioContext)
{
	Beagle_StackTraceBeginM();

	// In a breeding loop, the thread lends a context instead of a new clone.
	Context::Handle lContext2 = acquireScratchContext(ioContext);
	const bool      lScratch = (lContext2 != NULL);
	if(lScratch == false) {
		Context::Alloc::Handle lContextAlloc =
			castHandleT<Context::Alloc>(ioContext.getSystem().getFactory().getConceptAllocator("Context"));
		lContext2 = castHandleT<Context>(lContextAlloc->clone(ioContext));
	}

	Beagle_NonNullPointerAssertM(inChild);
	Beagle_NonNullPointerAssertM(inChild->getBreederOp());
	Individual::Handle lIndiv1 = inChild->getBreederOp()->breed(inBreedingPool,
	                                                            inChild->getFirstChild(),
	                                                            ioContext);

	Beagle_NonNullPointerAssertM(inChild->getNextSibling());
	Beagle_NonNullPointerAssertM(inChild->getNextSibling()->getBreederOp());
	Individual::Handle lIndiv2 =
		inChild->getNextSibling()->getBreederOp()->breed(inBreedingPool,
		                                                 inChild->getNextSibling()->getFirstChild(),
		                                                 *lContext2);
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Mating the ") + uint2ordinal(ioContext.getIndividualIndex() + 1) +
			std::string(" individual with the ") + uint2ordinal(lContext2->getIndividualIndex() + 1) +
			" individual");

	if((lIndiv1 != NULL) && (lIndiv2 != NULL)) {
		bool lMated = mate(*lIndiv1, ioContext, *lIndiv2, *lContext2);
		if(lMated) {
			if(lIndiv1->getFitness() != NULL) lIndiv1->getFitness()->setInvalid();
			if(lIndiv2->getFitness() != NULL) lIndiv2->getFitness()->setInvalid();
			History* lHistory = getBreedHistory(ioContext.getSystem());
			if(lHistory != NULL) {
				std::vector<HistoryID> lParents;
				HistoryID::Handle      lHID1 = castHandleT<HistoryID>(lIndiv1->getMember("HistoryID"));
				if(lHID1 != NULL) lParents.push_back(*lHID1);
				HistoryID::Handle lHID2 = castHandleT<HistoryID>(lIndiv2->getMember("HistoryID"));
				if(lHID2 != NULL) lParents.push_back(*lHID2);
				lHistory->incrementHistoryVar(*lIndiv1);
				lHistory->trace(ioContext, lParents, lIndiv1, getName(), "crossover");
			}
		}
	}

	// The second offspring is dropped: in a breeding loop that recycles, it
	// becomes a spare. The scratch context, lent again at the next offspring,
	// lets go of it first.
	if(lScratch) {
		lContext2->setIndividualHandle(NULL);
		lContext2->setGenotypeHandle(NULL);
	}
	if(lIndiv2 != lIndiv1) giveSpare(lIndiv2);
	if(lScratch) releaseScratchContext();
	return lIndiv1;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the weight of this operator in its parent's choice of branch.
 *  \param inChild First child node (unused).
 *  \return The mating probability, read from the register.
 */
double CrossoverOp::getBreedingProba(const BreederNode::Handle&)
{
	Beagle_StackTraceBeginM();

	return mMatingProba->getWrappedValue();

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the mating probability.
 *  \param ioSystem System whose register receives the parameter.
 *
 *  Calls Beagle::BreederOp::registerParams(), then registers the key given to
 *  the constructor (Double, default 0.5), or takes the existing entry if a
 *  subclass or another operator registered it first.
 */
void CrossoverOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	BreederOp::registerParams(ioSystem);
	Register::Description lDescription(
		"Individual crossover probability",
		"Double",
		"0.5",
		"Single individual crossover probability for a generation.");
	mMatingProba = castHandleT<Double>(
		ioSystem.getRegister().insertEntry(mMatingProbaName, new Double(0.5), lDescription));

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Mates random pairs of the deme's individuals in place.
 *  \param ioDeme Deme whose individuals are mated.
 *  \param ioContext Evolutionary context; its individual index and handle are
 *    restored on return.
 *  \throw Beagle::ValidationException If the mating probability is negative.
 *
 *  -# Each individual is chosen with the mating probability \e p: it is chosen if
 *     a uniform draw in [0, 1) is at most \e p. On average \e p times the deme
 *     size individuals are chosen.
 *  -# The chosen indices are shuffled; if their number is odd, the last one after
 *     the shuffle is dropped.
 *  -# The indices are taken two by two, and each pair is mated in place by
 *     mate(). When mate() returns true, both fitnesses are invalidated and, with a
 *     History component, both individuals are traced with the pair as parents.
 *
 *  An individual is mated at most once per call. The pairs are mated in parallel
 *  under OpenMP (see the class description).
 */
void CrossoverOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	Beagle_ValidateParameterM(mMatingProba->getWrappedValue() >= 0.0, mMatingProbaName, "<0");

	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Mating individuals of the ") +
			uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Mating individuals with probability ") +
			dbl2str(mMatingProba->getWrappedValue()));

	History::Handle lHistory = castHandleT<History>(ioContext.getSystem().haveComponent("History"));

	Individual::Handle lOldIndividualHandle = ioContext.getIndividualHandle();
	unsigned int       lOldIndividualIndex = ioContext.getIndividualIndex();

	std::vector<unsigned int> lMateVector;
	for(unsigned int i = 0; i < ioDeme.size(); i++) {
		if(ioContext.getSystem().getRandomizer().rollUniform() <= mMatingProba->getWrappedValue()) {
			lMateVector.push_back(i);
		}
	}

	Beagle::randomShuffle(lMateVector.begin(), lMateVector.end(),
	                      ioContext.getSystem().getRandomizer());
	if((lMateVector.size() % 2) != 0) lMateVector.pop_back();

	const int lSize = lMateVector.size();
	const int lNbrPairs = lSize / 2;

#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
	OpenMP::Handle         lOpenMP = castHandleT<OpenMP>(ioContext.getSystem().getComponent("OpenMP"));
	const Factory&         lFactory = ioContext.getSystem().getFactory();
	const std::string&     lContextName = lFactory.getConceptTypeName("Context");
	Context::Alloc::Handle lContextAlloc = castHandleT<Context::Alloc>(lFactory.getAllocator(lContextName));
	Context::Bag           lContexts(lOpenMP->getMaxNumThreads());
	Context::Bag           lContexts2(lOpenMP->getMaxNumThreads());
	for(unsigned int i = 0; i < lOpenMP->getMaxNumThreads(); ++i) {
		lContexts[i] = castHandleT<Context>(lContextAlloc->clone(ioContext));
		lContexts2[i] = castHandleT<Context>(lContextAlloc->clone(ioContext));
		lContexts[i]->setThreadIndex(i);
		lContexts2[i]->setThreadIndex(i);
	}
	// An exception must not leave an OpenMP parallel region: each pair catches it,
	// the loop runs to its end, and the exception of the lowest pair is rethrown
	// after the loop (as in Beagle::EvaluationOp), so that the error reported does
	// not depend on the thread schedule.
	std::exception_ptr lException;
	int                lExceptionIndex = lSize;
	// Mates pair lPair with the contexts and randomizer of thread t.
	const auto lMatePair = [&](int lPair, unsigned int t) {
		const int j = 2 * lPair;
		try {
			unsigned int lFirstMate = lMateVector[j];
			unsigned int lSecondMate = lMateVector[j + 1];
			Context&     lContext = *lContexts[t];
			Context&     lContext2 = *lContexts2[t];
			lContext.setIndividualIndex(lFirstMate);
			lContext.setIndividualHandle(ioDeme[lFirstMate]);
			lContext2.setIndividualIndex(lSecondMate);
			lContext2.setIndividualHandle(ioDeme[lSecondMate]);

			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				std::string("Mating the ") + uint2ordinal(lFirstMate + 1) +
					std::string(" individual with the ") + uint2ordinal(lSecondMate + 1) + " individual");

			std::vector<HistoryID> lParents;
			if(lHistory != NULL) {
#pragma omp critical(Beagle_History)
				{
					HistoryID::Handle lHID1 = castHandleT<HistoryID>(ioDeme[lFirstMate]->getMember("HistoryID"));
					if(lHID1 != NULL) lParents.push_back(*lHID1);
					HistoryID::Handle lHID2 = castHandleT<HistoryID>(ioDeme[lSecondMate]->getMember("HistoryID"));
					if(lHID2 != NULL) lParents.push_back(*lHID2);
				}
			}

			bool lMated = mate(*ioDeme[lFirstMate], lContext, *ioDeme[lSecondMate], lContext2);
			if(lMated) {
				if(ioDeme[lFirstMate]->getFitness() != NULL) {
					ioDeme[lFirstMate]->getFitness()->setInvalid();
				}
				if(ioDeme[lSecondMate]->getFitness() != NULL) {
					ioDeme[lSecondMate]->getFitness()->setInvalid();
				}
				if(lHistory != NULL) {
#pragma omp critical(Beagle_History)
					{
						lHistory->incrementHistoryVar(*ioDeme[lFirstMate]);
						lHistory->trace(lContext, lParents, ioDeme[lFirstMate], getName(), "crossover");
						lHistory->incrementHistoryVar(*ioDeme[lSecondMate]);
						lHistory->trace(lContext, lParents, ioDeme[lSecondMate], getName(), "crossover");
					}
				}
			}
		} catch(...) {
#pragma omp critical(Beagle_CrossoverOp_Exception)
			{
				if(j < lExceptionIndex) {
					lException = std::current_exception();
					lExceptionIndex = j;
				}
			}
		}
	};
#if defined(BEAGLE_USE_OMP_R)
	// The loop runs over the pairs: one contiguous block of pairs per thread, run
	// by a team of threads or block after block in this thread
	// (Beagle::ParallelLoop), with the team of the 4.0.0 `parallel for`
	// (omp_get_max_threads(), which ec.omp.threads sets).
	// At most one thread per prepared pair of contexts (and randomizer), even if the
	// program raised omp_set_num_threads() above ec.omp.threads after init() (4.1.0).
	lOpenMP->runStatic(mMatingLoop, lNbrPairs, std::min(ParallelLoop::getImplicitTeamSize(), lOpenMP->getMaxNumThreads()), lMatePair);
#else
	// At most one thread per prepared pair of contexts (see Beagle::OpenMP::getMaxNumThreads()).
	const int lNumThreads = int(lContexts.size());
#pragma omp parallel for schedule(dynamic) num_threads(lNumThreads)
	for(int lPair = 0; lPair < lNbrPairs; ++lPair) lMatePair(lPair, ThreadIndex::current());
#endif
	if(lException) {
		ioContext.setIndividualIndex(lOldIndividualIndex);
		ioContext.setIndividualHandle(lOldIndividualHandle);
		std::rethrow_exception(lException);
	}
#else
	Context::Alloc::Handle lContextAlloc =
		castHandleT<Context::Alloc>(ioContext.getSystem().getFactory().getConceptAllocator("Context"));
	Context::Handle lContext2 = castHandleT<Context>(lContextAlloc->clone(ioContext));
	for(int lPair = 0; lPair < lNbrPairs; ++lPair) {
		const int    j = 2 * lPair;
		unsigned int lFirstMate = lMateVector[j];
		unsigned int lSecondMate = lMateVector[j + 1];
		ioContext.setIndividualIndex(lFirstMate);
		ioContext.setIndividualHandle(ioDeme[lFirstMate]);
		lContext2->setIndividualIndex(lSecondMate);
		lContext2->setIndividualHandle(ioDeme[lSecondMate]);

		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			std::string("Mating the ") + uint2ordinal(lFirstMate + 1) +
				std::string(" individual with the ") + uint2ordinal(lSecondMate + 1) + " individual");

		std::vector<HistoryID> lParents;
		if(lHistory != NULL) {
			HistoryID::Handle lHID1 = castHandleT<HistoryID>(ioDeme[lFirstMate]->getMember("HistoryID"));
			if(lHID1 != NULL) lParents.push_back(*lHID1);
			HistoryID::Handle lHID2 = castHandleT<HistoryID>(ioDeme[lSecondMate]->getMember("HistoryID"));
			if(lHID2 != NULL) lParents.push_back(*lHID2);
		}

		bool lMated = mate(*ioDeme[lFirstMate], ioContext, *ioDeme[lSecondMate], *lContext2);
		if(lMated) {
			if(ioDeme[lFirstMate]->getFitness() != NULL) {
				ioDeme[lFirstMate]->getFitness()->setInvalid();
			}
			if(ioDeme[lSecondMate]->getFitness() != NULL) {
				ioDeme[lSecondMate]->getFitness()->setInvalid();
			}
			if(lHistory != NULL) {
				lHistory->incrementHistoryVar(*ioDeme[lFirstMate]);
				lHistory->trace(ioContext, lParents, ioDeme[lFirstMate], getName(), "crossover");
				lHistory->incrementHistoryVar(*ioDeme[lSecondMate]);
				lHistory->trace(ioContext, lParents, ioDeme[lSecondMate], getName(), "crossover");
			}
		}
	}
#endif

	ioContext.setIndividualIndex(lOldIndividualIndex);
	ioContext.setIndividualHandle(lOldIndividualHandle);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's element and its optional `matingpb` attribute.
 *  \param inIter XML iterator on the operator's element.
 *  \param ioSystem Evolutionary system (unused).
 *  \throw Beagle::IOException If the element is not named after the operator.
 *
 *  A non-empty `matingpb` replaces the register key of the mating probability.
 *  The element's children, if any, are read by Beagle::BreederNode.
 */
void CrossoverOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();

	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string lMatingProbaReadName = inIter->getAttribute("matingpb");
	if(lMatingProbaReadName.empty() == false) mMatingProbaName = lMatingProbaReadName;

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the `matingpb` attribute, the register key of the mating probability.
 *  \param ioStreamer XML streamer, positioned inside the operator's element.
 *  \param inIndent Whether output is indented (unused).
 */
void CrossoverOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();

	ioStreamer.insertAttribute("matingpb", mMatingProbaName);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether breed() can be called from several threads at once.
 *  \return True: breed() writes only its contexts and the individuals it mates,
 *    and mate() is already called concurrently by operate(). See
 *    Beagle::BreederOp::isBreedParallelSafe().
 */
bool CrossoverOp::isBreedParallelSafe() const
{
	return true;
}
