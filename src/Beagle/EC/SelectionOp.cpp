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
 *  \file   Beagle/EC/SelectionOp.cpp
 *  \brief  Source code of class SelectionOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

#include <exception>
#include <vector>

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>
#endif // BEAGLE_HAVE_OPENMP

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs a selection operator.
 *  \param inReproProbaName Register key of the reproduction probability; it can
 *    also be set by the XML attribute `repropb`.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 *
 *  The reproduction probability handle stays NULL until registerParams() has run.
 */
SelectionOp::SelectionOp(std::string inReproProbaName, std::string inName) :
	Beagle::BreederOp(inName),
	mReproProbaName(inReproProbaName)
{ }


/*!
 *  \brief Selects one individual of the breeding pool and returns a copy of it.
 *  \param inBreedingPool Pool the individual is selected from; it is not modified.
 *  \param inChild Child node in the breeder tree; ignored, a selection operator is
 *    a leaf.
 *  \param ioContext Evolutionary context; its individual index and handle are set
 *    to the selected individual's index in the pool and to the copy.
 *  \return A deep copy of the selected individual (Beagle::Individual::copy()):
 *    a new individual allocated by the factory with the type of the selected
 *    one, or, in a breeding loop that recycles, a spare individual of that type
 *    (see "Recycled individuals" in Beagle::ReplacementStrategyOp).
 *
 *  Calls selectOneIndividual(). With a History component, the copy gets a new
 *  history identifier, whose parent is the selected individual, traced with the
 *  action "selection". The copy keeps the fitness of the original, valid or not.
 */
Individual::Handle SelectionOp::breed(Individual::Bag& inBreedingPool,
                                      const BreederNode::Handle& /*inChild*/,
                                      Context& ioContext)
{
	Beagle_StackTraceBeginM();
	unsigned int lSelectedIndiv = selectOneIndividual(inBreedingPool, ioContext);
	Beagle_AssertM(lSelectedIndiv < inBreedingPool.size());
	// The pool individual and its allocator are shared by all breeding threads:
	// they are read through a reference and a plain pointer, so that their
	// reference counts are not written.
	// In a breeding loop that recycles, the copy goes into a spare individual.
	const Individual&  lOriginalIndiv = *inBreedingPool[lSelectedIndiv];
	Individual::Handle lClonedIndiv = takeSpare(lOriginalIndiv);
	if(lClonedIndiv == NULL) {
		const Allocator* lIndividualAlloc = ioContext.getSystem().getFactory().findAllocator(lOriginalIndiv.getType());
		if(lIndividualAlloc == NULL) {
			throw Beagle_RunTimeExceptionM(std::string("Type '") + lOriginalIndiv.getType() +
			                               "' of the selected individual is not in the factory.");
		}
		lClonedIndiv = castObjectT<Individual*>(lIndividualAlloc->allocate());
	}
	Beagle_NonNullPointerAssertM(lClonedIndiv);
	lClonedIndiv->copy(lOriginalIndiv, ioContext.getSystem());
	ioContext.setIndividualIndex(lSelectedIndiv);
	ioContext.setIndividualHandle(lClonedIndiv);

	History* lHistory = getBreedHistory(ioContext.getSystem());
	if(lHistory != NULL) {
		HistoryID::Handle      lHID = castHandleT<HistoryID>(inBreedingPool[lSelectedIndiv]->getMember("HistoryID"));
		std::vector<HistoryID> lParent;
		if(lHID != NULL) lParent.push_back(*lHID);
		lHistory->allocateNewID(*lClonedIndiv);
		lHistory->trace(ioContext, lParent, lClonedIndiv, getName(), "selection");
	}

	return lClonedIndiv;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Converts a selection table into a list of selected indices.
 *  \param inN Number of selections the table holds (the sum of its counts).
 *  \param ioSelections On input, a selection table as written by
 *    selectManyIndividuals(): entry \e j is the number of times individual \e j
 *    was selected. On output, the list of the selected indices, in increasing
 *    order, each index repeated as many times as it was selected.
 *  \throw Beagle::RunTimeException If the counts do not sum to \p inN.
 *
 *  For example, the table [0, 3, 1] with \p inN = 4 becomes the list [1, 1, 1, 2].
 */
void SelectionOp::convertToList(unsigned int inN, std::vector<unsigned int>& ioSelections)
{
	Beagle_StackTraceBeginM();
	unsigned int lLength = ioSelections.size();
	ioSelections.reserve(lLength + inN);
	for(unsigned int i = 0; i < lLength; i++) {
		if(ioSelections[i] > 0) {
			ioSelections.insert(ioSelections.end(), ioSelections[i], i);
		}
	}
	ioSelections.erase(ioSelections.begin(), ioSelections.begin() + lLength);
	if(ioSelections.size() != inN) {
		throw Beagle_RunTimeExceptionM(std::string("After converting from a selection table to a selection list, the final") +
		                               " number of individuals in the list (" + uint2str(ioSelections.size()) + ") did not" +
		                               " match the expected number (" + uint2str(inN) + ").");
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the reproduction probability, the weight of this breeder.
 *  \param inChild Child node in the breeder tree; ignored.
 *  \return Current value of the reproduction probability (`ec.repro.prob` by
 *    default).
 *
 *  Called by the replacement strategy that holds this operator as a breeder; see
 *  the class description.
 */
double SelectionOp::getBreedingProba(const BreederNode::Handle&)
{
	Beagle_StackTraceBeginM();
	return mReproductionProba->getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the reproduction probability.
 *  \param ioSystem System whose register receives the parameter.
 *
 *  Calls Beagle::BreederOp::registerParams(), then registers the key named by the
 *  constructor or by `repropb` (Double, default 0.1), or takes the existing entry
 *  if another operator registered it first: all the selection operators of a
 *  System that use the same key share its value.
 */
void SelectionOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	Beagle::BreederOp::registerParams(ioSystem);
	std::ostringstream lOSS;
	lOSS << "Probability than an individual is reproducted as is, without modification. ";
	lOSS << "This parameter is useful only in selection and initialization operators that ";
	lOSS << "are composing a breeder tree.";
	Register::Description lDescription(
		"Reproduction probability",
		"Double",
		"0.1",
		lOSS.str());
	mReproductionProba = castHandleT<Double>(
		ioSystem.getRegister().insertEntry(mReproProbaName, new Double(0.1), lDescription));

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the deme by as many individuals selected from it.
 *  \param ioDeme Deme to select from and rebuild in place.
 *  \param ioContext Evolutionary context.
 *
 *  Makes \e N selections, \e N being the deme size, with selectManyIndividuals(),
 *  split between threads under OpenMP unless isDeterministic(), then rebuilds the deme by active and passive
 *  copies; see the class description for the algorithm and an example. The
 *  selection counts are logged at the verbose level, the copies at the debug
 *  level.
 */
void SelectionOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Applying selection on the ") +
			uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");

	if(ioContext.getGeneration() == 0) {
		Beagle_LogTraceM(
			ioContext.getSystem().getLogger(),
			std::string("Note that the reproduction probability parameter named '") + mReproProbaName +
				std::string("' is not used by this operator, which is applied to the whole deme; ") +
				"it is used only when the operator is in a breeder tree.");
	}

	// Select individuals
	std::vector<unsigned int> lIndices(ioDeme.size(), 0);
#if defined(BEAGLE_USE_OMP_NR) || defined(BEAGLE_USE_OMP_R)
	// A deterministic operator would make the same selections in every thread.
	if(isDeterministic()) {
		selectManyIndividuals(ioDeme.size(), ioDeme, ioContext, lIndices);
	} else {
		OpenMP::Handle         lOpenMP = castHandleT<OpenMP>(ioContext.getSystem().getComponent("OpenMP"));
		int                    lNumThreads = lOpenMP->getMaxNumThreads();
		int                    lSize = ioDeme.size();
		const Factory&         lFactory = ioContext.getSystem().getFactory();
		const std::string&     lContextName = lFactory.getConceptTypeName("Context");
		Context::Alloc::Handle lContextAlloc = castHandleT<Context::Alloc>(lFactory.getAllocator(lContextName));
		Context::Bag           lContexts(lNumThreads);
		for(int i = 0; i < lNumThreads; ++i) {
			lContexts[i] = castHandleT<Context>(lContextAlloc->clone(ioContext));
			lContexts[i]->setThreadIndex((unsigned int)i);
		}

		unsigned int lNbIndividualInt = ioDeme.size() / lNumThreads;
		unsigned int lNbIndividualFrac = ioDeme.size() % lNumThreads;
		//	lIndices.resize(ioDeme.size(), 0);

		// An exception must not leave an OpenMP parallel region: each thread catches
		// it, and the exception of the lowest thread number is rethrown after the
		// region (as in Beagle::EvaluationOp), so that the error reported does not
		// depend on the thread schedule.
		std::exception_ptr lException;
		int                lExceptionThread = lNumThreads;
		// Thread t makes its share of the selections with its context and randomizer.
		const auto lSelectShare = [&](unsigned int t) {
			try {
				std::vector<unsigned int> lIndicesVector(lSize, 0);
				unsigned int              lNbIndividual = lNbIndividualInt;
				if(t < lNbIndividualFrac)
					++lNbIndividual;
				selectManyIndividuals(lNbIndividual, ioDeme, *lContexts[t], lIndicesVector);

#pragma omp critical(Beagle_SelectionOp_Reduce_Indices)
				{
					for(int i = 0; i < lSize; ++i)
						lIndices[i] += lIndicesVector[i];
				}
			} catch(...) {
#pragma omp critical(Beagle_SelectionOp_Exception)
				{
					if((int)t < lExceptionThread) {
						lException = std::current_exception();
						lExceptionThread = (int)t;
					}
				}
			}
		};
#if defined(BEAGLE_USE_OMP_R)
		// One share per thread (a loop of lNumThreads iterations over lNumThreads
		// threads), run by a team of threads or one after the other in this thread
		// (Beagle::ParallelLoop).
		lOpenMP->runStatic(mSelectionLoop, lNumThreads, (unsigned int)lNumThreads,
		                   [&](int, unsigned int t) { lSelectShare(t); });
#else
		// One thread per prepared context at most; a team that the runtime made
		// smaller still makes every share.
#pragma omp parallel shared(lIndices, lContexts, lNumThreads) num_threads(lNumThreads)
		for(int t = int(ThreadIndex::current()); t < lNumThreads; t += omp_get_num_threads()) lSelectShare((unsigned int)t);
#endif
		if(lException) std::rethrow_exception(lException);
	}

#else
	selectManyIndividuals(ioDeme.size(), ioDeme, ioContext, lIndices);
#endif

	// Output selection counts to log
	for(unsigned int j = 0; j < ioDeme.size(); ++j) {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			uint2ordinal(j + 1) + " individual selected " +
				uint2str(lIndices[j]) + " times");
	}

	History::Handle lHistory = castHandleT<History>(ioContext.getSystem().haveComponent("History"));

	// Copy the indices array before it is modified in the active-copy section below
	// because it used also for passive copy.  Passive copy is done after active copy
	// because history tracking changes the id of individuals during passive copy.
	std::vector<unsigned int> lIndicesCopy(lIndices);

	unsigned int lNextEmpty = 0;
	unsigned int lNextFilled = 0;
	while((lNextFilled < ioDeme.size()) && (lIndices[lNextFilled] <= 1)) lNextFilled++;
	while(lNextFilled < ioDeme.size()) {
		while(lIndices[lNextFilled] > 1) {
			while(lIndices[lNextEmpty] != 0) lNextEmpty++;
			// This is an 'active copy' : selected individuals replace unselected individuals
			ioDeme[lNextEmpty]->copy(*ioDeme[lNextFilled], ioContext.getSystem());
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				uint2ordinal(lNextFilled + 1) + " individual has replaced the " +
					uint2ordinal(lNextEmpty + 1) + " individual");

			if(lHistory != NULL) {
				HistoryID::Handle      lHID = castHandleT<HistoryID>(ioDeme[lNextEmpty]->getMember("HistoryID"));
				std::vector<HistoryID> lParent;
				if(lHID != NULL) lParent.push_back(*lHID);
				lHistory->allocateNewID(*ioDeme[lNextEmpty]);
				lHistory->trace(ioContext, lParent, ioDeme[lNextEmpty], getName(), "selection");
			}
			lIndices[lNextFilled]--;
			lIndices[lNextEmpty]++;
		}
		while((lNextFilled < ioDeme.size()) && (lIndices[lNextFilled] <= 1)) lNextFilled++;
	}

	// Log the individuals that will be passively copied
	for(unsigned int j = 0; j < ioDeme.size(); ++j) {
		if(lIndicesCopy[j] != 0) {
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				uint2ordinal(j + 1) + " individual will be passively copied into the new generation");
			if(lHistory != NULL) {
				HistoryID::Handle      lHID = castHandleT<HistoryID>(ioDeme[j]->getMember("HistoryID"));
				std::vector<HistoryID> lParent;
				if(lHID != NULL) lParent.push_back(*lHID);
				lHistory->allocateNewID(*ioDeme[j]);
				lHistory->trace(ioContext, lParent, ioDeme[j], getName(), "selection");
			}
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's element.
 *  \param inIter Iterator on the operator's XML element.
 *  \param ioSystem Evolutionary system; not used.
 *  \throw Beagle::IOException If the element is not a tag named after the operator.
 *
 *  If the element has a non-empty attribute `repropb`, its value becomes the
 *  register key of the reproduction probability. Read before registerParams(),
 *  so that this key is the one registered.
 */
void SelectionOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string mReproProbaReadName = inIter->getAttribute("repropb");
	if(mReproProbaReadName.empty() == false) mReproProbaName = mReproProbaReadName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Selects several individuals of a pool and counts the selections.
 *  \param inN Number of selections to make.
 *  \param ioPool Pool the individuals are selected from; it is not modified.
 *  \param ioContext Evolutionary context, passed to selectOneIndividual().
 *  \param outSelections Selection table written: resized to the pool size, entry
 *    \e j is the number of times individual \e j was selected; the entries sum
 *    to \p inN.
 *
 *  Calls selectOneIndividual() \p inN times, independently, so an individual can
 *  be selected several times. A subclass may override it to select the
 *  individuals together. Use convertToList() to turn the table into a list of
 *  indices.
 */
void SelectionOp::selectManyIndividuals(unsigned int               inN,
                                        Individual::Bag&           ioPool,
                                        Context&                   ioContext,
                                        std::vector<unsigned int>& outSelections)
{
	Beagle_StackTraceBeginM();
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Selecting ") + uint2str(inN) + " individuals from a pool of " + uint2str(ioPool.size()) +
			" individuals");

	// Initialize the vector
	outSelections.resize(ioPool.size());
	for(unsigned int i = 0; i < outSelections.size(); i++) {
		outSelections[i] = 0;
	}

	// Fill the vector with the number of times an indi was selected
	for(unsigned int i = 0; i < inN; i++) {
		outSelections[selectOneIndividual(ioPool, ioContext)]++;
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the attribute `repropb`, the register key of the reproduction
 *    probability.
 *  \param ioStreamer XML streamer, positioned inside the operator's tag.
 *  \param inIndent Whether the output is indented; not used.
 */
void SelectionOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.insertAttribute("repropb", mReproProbaName);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether breed() can be called from several threads at once.
 *  \return True: breed() writes only its context and the copy it returns, and
 *    selectOneIndividual() is already called concurrently by operate(). See
 *    Beagle::BreederOp::isBreedParallelSafe().
 */
bool SelectionOp::isBreedParallelSafe() const
{
	return true;
}
