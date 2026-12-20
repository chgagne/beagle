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
 *  \file   Beagle/EC/EvaluationMultipleOp.cpp
 *  \brief  Source code of class EvaluationMultipleOp.
 *  \author Matthew Walker
 */

#include "Beagle/EC.hpp"

#include <algorithm>
#include <string>
#include <deque>

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs an operator whose cases are whole groups.
 *  \param inIndisPerCaseAndGroup Number of individuals per group and per case, so
 *    that each group is evaluated as a single case. It must be at least 1 before
 *    operate() runs.
 *  \param inName Name of the operator, used as its XML tag.
 */
EvaluationMultipleOp::EvaluationMultipleOp(unsigned int inIndisPerCaseAndGroup,
                                           std::string  inName) :
	EvaluationOp(inName),
	mIndisPerCase(inIndisPerCaseAndGroup),
	mIndisPerGroup(inIndisPerCaseAndGroup)
{ }


/*!
 *  \brief Constructs an operator with given case and group sizes.
 *  \param inIndisPerCase Number of individuals per case.
 *  \param inIndisPerGroup Number of individuals per group; at least \p inIndisPerCase.
 *  \param inName Name of the operator, used as its XML tag.
 */
EvaluationMultipleOp::EvaluationMultipleOp(unsigned int inIndisPerCase,
                                           unsigned int inIndisPerGroup,
                                           std::string  inName) :
	EvaluationOp(inName),
	mIndisPerCase(inIndisPerCase),
	mIndisPerGroup(inIndisPerGroup)
{ }


/*!
 *  \brief Throws: the operator cannot be used as a breeder.
 *  \param inBreedingPool Unused.
 *  \param inChild Unused.
 *  \param ioContext Unused.
 *  \return Never returns.
 *  \throw Beagle::InternalException Always (undefined method).
 */
Individual::Handle EvaluationMultipleOp::breed(Individual::Bag&,
                                               const BreederNode::Handle&,
                                               Context&)
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("breed", "EvaluationMultipleOp", getName());
	return Individual::Handle(NULL);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks the case and group sizes given to the constructor or the setters.
 *  \throw Beagle::RunTimeException If the group size is 0, or if the case size
 *    is 0 or larger than the group size.
 *
 *  Without this check, a group size of 0 (the default of the first constructor)
 *  made operate() and evaluate() index an empty group.
 */
void EvaluationMultipleOp::checkGroupSizes() const
{
	Beagle_StackTraceBeginM();
	if((mIndisPerGroup == 0) || (mIndisPerCase == 0) || (mIndisPerCase > mIndisPerGroup)) {
		std::ostringstream lOSS;
		lOSS << "Evaluation operator '" << getName() << "' has " << mIndisPerCase;
		lOSS << " individuals per case and " << mIndisPerGroup << " individuals per group; ";
		lOSS << "both must be at least 1, and a case cannot be larger than a group.";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Pads a short group with other individuals of the deme, up to getIndisPerGroup().
 *  \param ioIndividuals Group to pad; the padding individuals are appended.
 *  \param ioContexts Contexts of the group, in the same order; the first one gives
 *    the deme and the randomizer, and a clone of it is appended for each padding
 *    individual, with that individual's index and handle.
 *  \return The number of individuals added.
 *  \throw Beagle::RunTimeException If the deme has fewer individuals outside the
 *    group than are needed.
 *
 *  The padding individuals are drawn uniformly, without replacement, among the
 *  individuals of the deme that are not already in the group (compared by handle).
 *  They are the group's last positions, which evaluateIndividuals() ignores when
 *  it assigns fitnesses.
 */
unsigned int EvaluationMultipleOp::enlargeGroup(Individual::Bag& ioIndividuals,
                                                Context::Bag&    ioContexts)
{
	Beagle_StackTraceBeginM();
	Context& lContext = castObjectT<Context&>(*(ioContexts[0]));

	// Calculate the number of individuals to add
	unsigned int lNumToAdd = mIndisPerGroup - ioIndividuals.size();
	Beagle_LogVerboseM(
		lContext.getSystem().getLogger(),
		std::string("Adding ") + uint2str(lNumToAdd) + std::string(" individuals to the group (for padding)"));

	// Resize the bags
	unsigned int lIndisCounter = ioIndividuals.size();
	ioIndividuals.resize(mIndisPerGroup);
	ioContexts.resize(mIndisPerGroup);

	// Loop through all the individuals in the deme
	Deme&                     lDeme = lContext.getDeme();
	std::vector<unsigned int> lSelectableIndis;
	lSelectableIndis.resize(lDeme.size());
	unsigned int lSelectableIndisCounter = 0;
	for(unsigned int i = 0; i < lDeme.size(); i++) {
		// Loop through all the individuals in the bag
		bool lAdd = true;
		for(unsigned int j = 0; j < ioIndividuals.size(); j++) {
			if(lDeme[i] == ioIndividuals[j]) {
				lAdd = false;
				break;
			}
		}
		// If the individual is not already in the bag, add it as an option
		if(lAdd) {
			lSelectableIndis[lSelectableIndisCounter] = i;
			lSelectableIndisCounter++;
		}
	}

	// Check there are sufficient individuals to choose
	if(lSelectableIndisCounter < lNumToAdd) {
		throw Beagle_RunTimeExceptionM("There are insufficient individuals in the deme to perform evaluation");
	}

	// Add individuals
	for(unsigned int i = 0; i < lNumToAdd; i++) {
		unsigned int lIndex =
			lContext.getSystem().getRandomizer().rollInteger(0, lSelectableIndisCounter - 1);
		unsigned int lIndiIndex = lSelectableIndis[lIndex];
		// Draw without replacement: the last candidate takes the drawn one's place.
		lSelectableIndis[lIndex] = lSelectableIndis[--lSelectableIndisCounter];
		Beagle_LogVerboseM(
			lContext.getSystem().getLogger(),
			std::string("Adding ") + uint2ordinal(lIndiIndex + 1) +
				std::string(" individual to the group (for padding)"));
		Beagle_AssertM(lIndiIndex < lDeme.size());
		ioIndividuals[lIndisCounter] = lDeme[lIndiIndex];
		Context::Alloc::Handle lContextAlloc =
			castHandleT<Context::Alloc>(lContext.getSystem().getFactory().getConceptAllocator("Context"));
		ioContexts[lIndisCounter] = castHandleT<Context>(lContextAlloc->clone(*(ioContexts[0])));
		ioContexts[lIndisCounter]->setIndividualHandle(ioIndividuals[lIndisCounter]);
		ioContexts[lIndisCounter]->setIndividualIndex(lIndiIndex);
		lIndisCounter++;
	}
	Beagle_AssertM(lIndisCounter == ioIndividuals.size());

	return lNumToAdd;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Evaluates one individual, in a group padded from its deme.
 *  \param inIndividual Individual to evaluate; it must be the context's individual.
 *  \param ioContext Evolutionary context; its individual handle is used, and its
 *    deme provides the padding.
 *  \return The individual's fitness, combined over the cases it takes part in.
 *
 *  Makes a group of one with the context's individual and passes it to
 *  evaluateIndividuals(), which pads it with getIndisPerGroup() - 1 other
 *  individuals of the deme. Evaluating a whole deme with operate() makes fewer
 *  case evaluations per individual.
 */
Fitness::Handle EvaluationMultipleOp::evaluate([[maybe_unused]] Individual& inIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	// Create a bag for the individual
	Individual::Bag lIndividuals;
	lIndividuals.resize(1);
	Beagle_AssertM(inIndividual == ioContext.getIndividual());
	lIndividuals[0] = ioContext.getIndividualHandle();

	// Create a context for the individual
	Context::Bag lContexts;
	lContexts.resize(1);
	Context::Alloc::Handle lContextAlloc =
		castHandleT<Context::Alloc>(ioContext.getSystem().getFactory().getConceptAllocator("Context"));
	lContexts[0] = castHandleT<Context>(lContextAlloc->clone(ioContext));

	// Call evalutate()
	Fitness::Bag::Handle lFitnessBag = evaluateIndividuals(lIndividuals, lContexts);

	// Return fitness
	Beagle_AssertM(!lFitnessBag->empty());
	return lFitnessBag->at(0);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Evaluates a group of individuals through its cases.
 *  \param ioIndividuals Group to evaluate, of at most getIndisPerGroup()
 *    individuals; a short group is padded (enlargeGroup()), so the bag grows to
 *    the group size.
 *  \param ioContexts Contexts of the group, in the same order; padded likewise.
 *  \return One fitness per position of the padded group: the combined fitness of
 *    each original individual, then NULL for each padding individual.
 *  \throw Beagle::RunTimeException If the case and group sizes are invalid
 *    (checkGroupSizes()).
 *
 *  Builds the cases at the first call (setupCases()), skips the cases made only
 *  of padding (pruneIgnorableCases()), calls evaluateCase() for each remaining
 *  case and combines the fitnesses with combineFitnesses(), as in the class
 *  description. The fitnesses are returned, not assigned to the individuals.
 */
Fitness::Bag::Handle EvaluationMultipleOp::evaluateIndividuals(Individual::Bag& ioIndividuals,
                                                               Context::Bag&    ioContexts)
{
	Beagle_StackTraceBeginM();
	checkGroupSizes();
	Beagle_AssertM(ioIndividuals.size() == ioContexts.size());
	Beagle_AssertM(ioIndividuals.size() != 0);

	Context& lContext = castObjectT<Context&>(*(ioContexts[0]));

	// Check if sufficient individuals are in the bag
	Beagle_AssertM(ioIndividuals.size() <= mIndisPerGroup);
	unsigned int lNumToIgnore = 0;
	if(ioIndividuals.size() != mIndisPerGroup) {
		lNumToIgnore = enlargeGroup(ioIndividuals, ioContexts);
	}

	// Create bag of null-fitnesses
	Fitness::Bag::Handle lFitnessBagAll = new Fitness::Bag;
	lFitnessBagAll->resize(ioIndividuals.size());
	Beagle_NonNullPointerAssertM(lFitnessBagAll);

	// Set up cases
	if(mCases == NULL) setupCases(ioIndividuals.size(), lContext);
	Case::Bag::Handle lCases = pruneIgnorableCases(lNumToIgnore);

	// Call evaluateCase for each case
	for(unsigned int i = 0; i < lCases->size(); i++) {
		Beagle_LogVerboseM(
			lContext.getSystem().getLogger(),
			std::string("Evaluating the ") + uint2ordinal(i + 1) + std::string(" case"));
		Case& lCase = *(lCases->at(i));
		Beagle_AssertM(lCase.mIndices.size() == mIndisPerCase);

		// Setup bags of individuals and contexts
		Individual::Bag lIndividuals;
		Context::Bag    lContexts;
		lIndividuals.resize(mIndisPerCase);
		lContexts.resize(mIndisPerCase);
		for(unsigned int j = 0; j < mIndisPerCase; j++) {
			unsigned int lIndex = lCase.mIndices[j];
			lIndividuals[j] = ioIndividuals[lIndex];
			lContexts[j] = ioContexts[lIndex];
		}

		// Log individual's details
		std::ostringstream lOSS;
		for(unsigned int j = 0; j < lIndividuals.size(); j++) {
			if(j != 0) lOSS << ", ";
			lOSS << uint2ordinal(lContexts[j]->getIndividualIndex() + 1);
		}
		Beagle_LogDebugM(
			lContext.getSystem().getLogger(),
			uint2ordinal(i + 1) << " case: " << lOSS.str());

		// Call evalutateCase()
		Fitness::Bag::Handle lFitnessBagCase =
			evaluateCase(lIndividuals, lContexts);

		// Log resulting fitnesses
		Beagle_NonNullPointerAssertM(lFitnessBagCase);
		Beagle_LogDebugM(
			lContext.getSystem().getLogger(),
			"Evaluation of the case is complete. The fitnesses are as follows:");
		for(unsigned int j = 0; j < mIndisPerCase; j++) {
			Beagle_NonNullPointerAssertM(lFitnessBagCase->at(j));
			Beagle_LogDebugM(
				lContext.getSystem().getLogger(),
				std::string("Fitness of the ") +
					uint2ordinal(ioContexts[lCase.mIndices[j]]->getIndividualIndex() + 1) +
					std::string(" individual"));
			Beagle_LogDebugM(lContext.getSystem().getLogger(), *(*lFitnessBagCase)[j]);

			// Need to assign fitness values from case to lFitnessBagAll
			unsigned int lIndex = lCase.mIndices[j];
			Beagle_LogDebugM(
				lContext.getSystem().getLogger(),
				"Setting fitness for lFitnessBagAll at index " << uint2str(lIndex));
			Beagle_AssertM(lIndex < lFitnessBagAll->size());
			if(lFitnessBagAll->at(lIndex) == NULL) {
				(*lFitnessBagAll)[lIndex] = lFitnessBagCase->at(j);
			} else {
				combineFitnesses(lFitnessBagAll->at(lIndex),
				                 lFitnessBagCase->at(j));
				Beagle_LogDebugM(
					lContext.getSystem().getLogger(),
					"Fitness of the " << uint2ordinal(ioContexts[lIndex]->getIndividualIndex() + 1) << " individual has been combined to");
				Beagle_LogDebugM(lContext.getSystem().getLogger(), *(*lFitnessBagAll)[lIndex]);
			}
		}
	}

	Beagle_LogDebugM(
		lContext.getSystem().getLogger(),
		"Evaluation of all cases is complete. Fitnesses are as follows:");
	for(unsigned int i = 0;
	    i < ioIndividuals.size();
	    i++) {
		if(i >= mIndisPerGroup - lNumToIgnore) {
			// Nullify ignorable individuals' fitness scores
			Beagle_LogDebugM(
				lContext.getSystem().getLogger(),
				"Ignoring fitness of the " << uint2ordinal(ioContexts[i]->getIndividualIndex() + 1) << " individual");
			(*lFitnessBagAll)[i] = NULL;
			continue;
		}
		Beagle_NonNullPointerAssertM(lFitnessBagAll->at(i));
		Beagle_LogDebugM(
			lContext.getSystem().getLogger(),
			"Fitness of the " << uint2ordinal(ioContexts[i]->getIndividualIndex() + 1) << " individual");
		Beagle_LogDebugM(lContext.getSystem().getLogger(), *(*lFitnessBagAll)[i]);
	}

	return lFitnessBagAll;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Evaluates, group by group, the individuals of the deme whose fitness is missing or invalid.
 *  \param ioDeme Deme to evaluate; it must not be empty.
 *  \param ioContext Evolutionary context; its randomizer shuffles the individuals
 *    and draws the padding, and its evaluation counters are increased by the
 *    number of individuals evaluated (the padding is not counted).
 *  \throw Beagle::RunTimeException If the case and group sizes are invalid
 *    (checkGroupSizes()).
 *
 *  Follows the algorithm of the class description: shuffle, groups taken from
 *  the end of the list, evaluation by evaluateIndividuals(), and assignment of
 *  the valid fitnesses. With a History component, each evaluated individual is
 *  traced. The deme's statistics are prepared first and the hall-of-fame is
 *  updated with the whole deme at the end.
 */
void EvaluationMultipleOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		"Evaluating the fitness of the individuals in the " << uint2ordinal(ioContext.getDemeIndex() + 1) << " deme");

	Beagle_AssertM(ioDeme.size() != 0);
	checkGroupSizes();

	// Prepare stats
	prepareStats(ioDeme, ioContext);

	// Generate a vector of indicies into the population
	std::vector<unsigned int> lEvalVector;
	for(unsigned int i = 0; i < ioDeme.size(); i++) {
		if((ioDeme[i]->getFitness() == NULL) ||
		   (ioDeme[i]->getFitness()->isValid() == false)) {
			lEvalVector.push_back(i);
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				"Added " << uint2ordinal(i + 1) << " individual for evaluation.");
		}
	}
	Beagle::randomShuffle(lEvalVector.begin(), lEvalVector.end(),
	                      ioContext.getSystem().getRandomizer());

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"There are " << lEvalVector.size() << " individuals to be evaluated.");

	History::Handle lHistory = castHandleT<History>(ioContext.getSystem().haveComponent("History"));

	while(!lEvalVector.empty()) {
		// Put individuals and context into bags.
		Individual::Bag lIndividuals;
		Context::Bag    lContexts;
		lIndividuals.resize(mIndisPerGroup);
		lContexts.resize(mIndisPerGroup);
		unsigned int lIndiCounter = 0;

		for(unsigned int i = 0; i < mIndisPerGroup; i++) {
			// Set individual
			lIndividuals[i] = ioDeme[lEvalVector.back()];
			lIndiCounter++;
			// Set context
			Context::Alloc::Handle lContextAlloc =
				castHandleT<Context::Alloc>(ioContext.getSystem().getFactory().getConceptAllocator("Context"));
			Context::Handle lContext = castHandleT<Context>(lContextAlloc->clone(ioContext));
			lContext->setIndividualIndex(lEvalVector.back());
			lContext->setIndividualHandle(ioDeme[lEvalVector.back()]);
			lContexts[i] = lContext;
			// Remove this index from the evaluation vector
			lEvalVector.pop_back();
			if(lEvalVector.empty()) {
				lIndividuals.resize(lIndiCounter);
				lContexts.resize(lIndiCounter);
				break;
			}
		}

		// Evaluate individuals
		std::ostringstream lOSS;
		lOSS << "Evaluating the fitness of the ";
		for(unsigned int i = 0; i < lIndiCounter; i++) {
			// Add to message
			if((i != 0) && (i + 1 == lIndiCounter)) lOSS << " and ";
			lOSS << uint2ordinal(lContexts[i]->getIndividualIndex() + 1);
			if(i + 2 < lIndiCounter) lOSS << ", ";
		}
		lOSS << ((lIndiCounter == 1) ? " individual" : " individuals");
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			lOSS.str());
		Fitness::Bag::Handle lFitnessBag = evaluateIndividuals(lIndividuals, lContexts);

		// Assign fitnesses
		for(unsigned int i = 0; i < lIndiCounter; i++) {
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				"Considering fitness of the " << uint2ordinal(lContexts[i]->getIndividualIndex() + 1) << " individual");
			Beagle_AssertM(i < lFitnessBag->size());
			Fitness::Handle lFitness = lFitnessBag->at(i);
			Beagle_NonNullPointerAssertM(lFitness);
			lIndividuals[i]->setFitness(lFitness);
			lIndividuals[i]->getFitness()->setValid();
			if(lHistory != NULL) {
				lHistory->allocateID(*lIndividuals[i]);
				lHistory->trace(ioContext, std::vector<HistoryID>(), lIndividuals[i], getName(), "evaluation");
			}

			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				*lIndividuals[i]->getFitness());
		}

		// Update stats: the padding individuals added by evaluateIndividuals() are not counted.
		updateStats(lIndiCounter, ioContext);
	}

	updateHallOfFameWithDeme(ioDeme, ioContext);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the cases that hold at least one individual that is not padding.
 *  \param inNumToIgnore Number of padding individuals, which hold the last
 *    positions of the group.
 *  \return The cases kept, in their original order: the stored cases themselves
 *    if \p inNumToIgnore is 0, otherwise a new bag sharing them.
 */
EvaluationMultipleOp::Case::Bag::Handle
EvaluationMultipleOp::pruneIgnorableCases(unsigned int inNumToIgnore)
{
	Beagle_StackTraceBeginM();
	if(inNumToIgnore == 0) return mCases;

	Case::Bag::Handle lCases = new Case::Bag;
	lCases->resize(mCases->size());
	unsigned int lCaseCounter = 0;

	// Check every case
	for(unsigned int i = 0; i < mCases->size(); i++) {
		// Check if any of the indices are not able to be ignored
		Case& lCase = *(mCases->at(i));
		bool  lAdd = false;
		for(unsigned int j = 0; j < lCase.mIndices.size(); j++) {
			if(lCase.mIndices[j] < mIndisPerGroup - inNumToIgnore) {
				lAdd = true;
				break;
			}
		}
		// If it cannot be ignored, add it to the bag of "un-ignorables"
		if(lAdd) {
			(*lCases)[lCaseCounter] = (*mCases)[i];
			lCaseCounter++;
		}
	}

	lCases->resize(lCaseCounter);
	return lCases;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Builds every case of a group: all combinations of getIndisPerCase() positions.
 *  \param inSize Number of positions in a group; must equal getIndisPerGroup()
 *    and be at least getIndisPerCase().
 *  \param ioContext Evolutionary context, for logging.
 *
 *  A case is a list of positions in a group, in increasing order. The cases are
 *  built in lexicographic order by setupCaseRecursive() and stored in mCases; the
 *  example for 4 positions and cases of 2 is in the class description, where
 *  (x,y) is a case in which the individuals at positions x and y are evaluated
 *  together.
 */
void EvaluationMultipleOp::setupCases(unsigned int inSize, [[maybe_unused]] Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_LogDebugM(ioContext.getSystem().getLogger(), "Creating evaluation cases");
	Beagle_AssertM(inSize >= mIndisPerCase);
	Beagle_AssertM(inSize == mIndisPerGroup);

	// Create cases with each case containing one individual
	mCases = new Case::Bag;
	Beagle_NonNullPointerAssertM(mCases);
	for(unsigned int i = 0; i < inSize; i++) {
		Case::Handle lCase = new Case;
		lCase->mIndices.push_back(i);
		setupCaseRecursive(inSize, i, lCase);
	}

	// Log cases
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		mCases->size() << " evaluation cases were created");
	for(unsigned int i = 0; i < mCases->size(); i++) {
		std::ostringstream lOSS;
		for(unsigned int j = 0; j < mCases->at(i)->mIndices.size(); j++) {
			if(j != 0) lOSS << ", ";
			lOSS << mCases->at(i)->mIndices[j];
		}
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			uint2ordinal(i + 1) << " case: " << lOSS.str());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Completes a partial case in every possible way and stores the complete cases.
 *  \param inSize Number of positions in a group.
 *  \param inLastIndex Last position added to \p inCase; only larger positions are
 *    added next, so that each combination is built once.
 *  \param inCase Partial case; stored as is in mCases if it is complete.
 *
 *  For each position \e p from \p inLastIndex + 1 to \p inSize - 1, clones
 *  \p inCase, appends \e p and recurses on the clone.
 */
void EvaluationMultipleOp::setupCaseRecursive(unsigned int inSize,
                                              unsigned int inLastIndex,
                                              Case::Handle inCase)
{
	Beagle_StackTraceBeginM();
	unsigned int lCaseSize = inCase->mIndices.size();

	// Check if the case is finished.
	if(lCaseSize == mIndisPerCase) {
		unsigned int lSize = mCases->size();
		mCases->resize(lSize + 1);
		(*mCases)[lSize] = inCase;
		return;
	}

	// Case isn't finished, add another individual to it.
	Beagle_AssertM(lCaseSize < mIndisPerCase);
	for(unsigned int i = inLastIndex + 1;
	    i < inSize;
	    i++) {
		Case::Handle lNewCase = new Case(*(inCase));
		lNewCase->mIndices.push_back(i);
		setupCaseRecursive(inSize, i, lNewCase);
	}
	Beagle_StackTraceEndM();
}
