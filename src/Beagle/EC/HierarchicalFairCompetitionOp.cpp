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
 *  \file   Beagle/EC/HierarchicalFairCompetitionOp.cpp
 *  \brief  Source code of class Beagle::EC::HierarchicalFairCompetitionOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

#include <cmath>
#include <algorithm>

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs an HFC operator with an empty breeder tree.
 *  \param inName Name of the operator, used as its XML tag.
 */
HierarchicalFairCompetitionOp::HierarchicalFairCompetitionOp(std::string inName) :
	ReplacementStrategyOp(inName)
{ }


/*!
 *  \brief Registers the HFC parameters and those of the breeder tree.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::ReplacementStrategyOp::registerParams(), then registers
 *  `ec.hfc.percentile`, `ec.hfc.interval`, `ec.hfc.size` (unused) and
 *  `ec.pop.size`, as listed in the class description, or takes the existing
 *  entries.
 */
void HierarchicalFairCompetitionOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	ReplacementStrategyOp::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Percentile of fitness measure to use as HFC migration threshold ";
		lOSS << "of next deme. For example, a threshold of 0.85 means that the fitness ";
		lOSS << "used as threshold to accept migrant into following deme is taken as the ";
		lOSS << "fitness of the individual that is better than 85% of the other individuals ";
		lOSS << "in its deme.";
		Register::Description lDescription(
			"HFC percentile",
			"Float",
			"0.85",
			lOSS.str());
		mHFCPercentile = castHandleT<Float>(
			ioSystem.getRegister().insertEntry("ec.hfc.percentile", new Float(0.85f), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Interval between each hierarchical fair competition ";
		lOSS << "migration, in number of generations. ";
		lOSS << "An interval of 0 disables HFC migrations.";
		Register::Description lDescription(
			"Interval between HFC migrations",
			"UInt",
			"1",
			lOSS.str());
		mMigrationInterval = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("ec.hfc.interval", new UInt(1), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Unused (deprecated): HFC moves every individual whose fitness is at ";
		lOSS << "or above the threshold of the next deme (see 'ec.hfc.percentile'), ";
		lOSS << "whatever this value. Kept so that configuration files that set it ";
		lOSS << "still load.";
		Register::Description lDescription(
			"Size of each HFC migration (unused)",
			"UInt",
			"5",
			lOSS.str());
		mNumberMigrants = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("ec.hfc.size", new UInt(5), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Number of demes and size of each deme of the population. ";
		lOSS << "The format of an UIntArray is S1,S2,...,Sn, where Si is the ith value. ";
		lOSS << "The size of the UIntArray is the number of demes present in the ";
		lOSS << "vivarium, while each value of the vector is the size of the corresponding ";
		lOSS << "deme.";
		Register::Description lDescription(
			"Vivarium and demes sizes",
			"UIntArray",
			"100",
			lOSS.str());
		mPopSize = castHandleT<UIntArray>(
			ioSystem.getRegister().insertEntry("ec.pop.size", new UIntArray(1, 100), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Applies one HFC step to a deme: threshold, immigration, emigration, refill, trim.
 *  \param ioDeme Deme to process; its individuals must have a valid fitness.
 *  \param ioContext Evolutionary context; its deme index places the deme on the
 *    ladder, and the vivarium gives the next deme.
 *
 *  \throw Beagle::ValidationException If `ec.hfc.percentile` is not in [0, 1)
 *    when a threshold is computed (every deme but the first), if `ec.pop.size`
 *    is empty, or, when HFC applies, if it has no entry for the deme.
 *
 *  Follows the algorithm of the class description. The threshold table is
 *  emptied at generation 0 and resized to the number of demes minus one. The
 *  deme's order is not kept: ranking uses heaps, and immigrants and newcomers
 *  are appended.
 */
void HierarchicalFairCompetitionOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	// Verify fitness threshold values.
	Beagle_ValidateParameterM(mPopSize->size() != 0, "ec.pop.size", "it has no deme size");
	if(ioContext.getGeneration() == 0) mFitnessThresholds.clear();
	if(mFitnessThresholds.size() != (mPopSize->size() - 1)) {
		mFitnessThresholds.resize(mPopSize->size() - 1);
	}

	// Situations where HFC migration should not be applied.
	if(ioDeme.size() == 0) return;
	if(mPopSize->size() < 2) return;
	if(mMigrationInterval->getWrappedValue() == 0) return;
	if((ioContext.getGeneration() % mMigrationInterval->getWrappedValue()) != 0) return;
	// The deme index selects the deme's size and threshold.
	Beagle_ValidateParameterM(ioContext.getDemeIndex() < mPopSize->size(),
	                          "ec.pop.size",
	                          std::string("it has no size for the ") + uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");

	// Log some information.
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		"Applying HFC migration to the " << uint2ordinal(ioContext.getDemeIndex() + 1) << " deme");

	// If the deme is changed.
	bool lChanged = false;

	// Update fitness threshold.
	if(ioContext.getDemeIndex() != 0) {
		Beagle_ValidateParameterM((mHFCPercentile->getWrappedValue() >= 0.0) && (mHFCPercentile->getWrappedValue() < 1.0),
		                          "ec.hfc.percentile",
		                          "The HFC percentile must be at least 0.0 and less than 1.0.");
		const unsigned int lThresholdIndex =
			(unsigned int)std::ceil((1.0 - mHFCPercentile->getWrappedValue()) * float(ioDeme.size() - 1));
		std::make_heap(ioDeme.begin(), ioDeme.end(), IsLessPointerPredicate());
		for(unsigned int i = 0; i < lThresholdIndex; ++i) {
			std::pop_heap(ioDeme.begin(), ioDeme.end() - i, IsLessPointerPredicate());
		}
		const Factory&         lFactory = ioContext.getSystem().getFactory();
		std::string            lFitnessType = ioDeme[0]->getFitness()->getType();
		Fitness::Alloc::Handle lFitnessAlloc =
			castHandleT<Fitness::Alloc>(lFactory.getAllocator(lFitnessType));
		mFitnessThresholds[ioContext.getDemeIndex() - 1] =
			castHandleT<Fitness>(lFitnessAlloc->clone(*ioDeme[0]->getFitness()));
	}

	// Insert migrating individuals from previous deme.
	if(ioContext.getDemeIndex() != 0) {

		MigrationBuffer::Handle lMigBuffer =
			castHandleT<MigrationBuffer>(ioDeme.getMember("MigrationBuffer"));
		if(lMigBuffer == NULL) {
			const Factory&                 lFactory = ioContext.getSystem().getFactory();
			MigrationBuffer::Alloc::Handle lMigBufferAlloc =
				castHandleT<MigrationBuffer::Alloc>(lFactory.getConceptAllocator("MigrationBuffer"));
			lMigBuffer = castHandleT<MigrationBuffer>(lMigBufferAlloc->allocate());
			ioDeme.addMember(lMigBuffer);
		}

		const unsigned int lNbImmigrants = lMigBuffer->getNumberOfImmigrants();
		if(lNbImmigrants > 0) {
			std::vector<unsigned int> lReplacedIndiv;
			for(unsigned int i = 0; i < lNbImmigrants; ++i) {
				lReplacedIndiv.push_back(ioDeme.size() + i);
			}
			ioDeme.resize(ioDeme.size() + lNbImmigrants);
			lMigBuffer->insertReplaced(lReplacedIndiv, ioDeme);
			lChanged = true;
		}
	}

	// Migrating individual out of this deme.
	if((ioContext.getDemeIndex() != (mPopSize->size() - 1)) &&
	   (mFitnessThresholds[ioContext.getDemeIndex()] != NULL)) {

		MigrationBuffer::Handle lMigBuffer =
			castHandleT<MigrationBuffer>(ioDeme.getMember("MigrationBuffer"));
		if(lMigBuffer == NULL) {
			const Factory&                 lFactory = ioContext.getSystem().getFactory();
			MigrationBuffer::Alloc::Handle lMigBufferAlloc =
				castHandleT<MigrationBuffer::Alloc>(lFactory.getConceptAllocator("MigrationBuffer"));
			lMigBuffer = castHandleT<MigrationBuffer>(lMigBufferAlloc->allocate());
			ioDeme.addMember(lMigBuffer);
		}

		Fitness::Handle           lThreshold = mFitnessThresholds[ioContext.getDemeIndex()];
		std::vector<unsigned int> lEmigrants;
		for(unsigned int i = 0; i < ioDeme.size(); ++i) {
			if(ioDeme[i]->getFitness()->isLess(*lThreshold) == false) lEmigrants.push_back(i);
		}
		if(lEmigrants.size() > 0) {
			lChanged = true;
			lMigBuffer->insertEmigrants(lEmigrants, ioDeme, ioContext);
			Deme& lDestDeme = *ioContext.getVivarium()[ioContext.getDemeIndex() + 1];
			lMigBuffer->moveMigrants(lEmigrants.size(), lDestDeme, ioContext);
			std::make_heap(ioDeme.begin(), ioDeme.end(), IsLessPointerPredicate());
			while(ioDeme.size() > 0) {
				if(ioDeme[0]->getFitness()->isLess(*lThreshold)) break;
				std::pop_heap(ioDeme.begin(), ioDeme.end(), IsLessPointerPredicate());
				ioDeme.pop_back();
			}
		}
	}

	// Fill the population with randomly generated individuals, if the population is too small.
	if(ioDeme.size() < (*mPopSize)[ioContext.getDemeIndex()]) {
		const unsigned int lNbNewInd = (*mPopSize)[ioContext.getDemeIndex()] - ioDeme.size();
		Individual::Bag    lNewIndividuals = generateIndividuals(lNbNewInd, ioDeme, ioContext);
		ioDeme.insert(ioDeme.end(), lNewIndividuals.begin(), lNewIndividuals.end());
		lChanged = true;
	}

	// Delete worse individuals if the population is too big.
	if(ioDeme.size() > (*mPopSize)[ioContext.getDemeIndex()]) {
		const unsigned int lNbDeletedInd = ioDeme.size() - (*mPopSize)[ioContext.getDemeIndex()];
		std::make_heap(ioDeme.begin(), ioDeme.end(), IsMorePointerPredicate());
		for(unsigned int i = 0; i < lNbDeletedInd; ++i) {
			std::pop_heap(ioDeme.begin(), ioDeme.end(), IsMorePointerPredicate());
			Beagle_LogDebugM(ioContext.getSystem().getLogger(), *ioDeme.back());
			ioDeme.pop_back();
		}
		lChanged = true;
	}

	// If changed, reset statistics.
	if(lChanged) {
		if(ioDeme.getStats() != NULL) ioDeme.getStats()->setInvalid();
		if(ioContext.getVivarium().getStats() != NULL) ioContext.getVivarium().getStats()->setInvalid();
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the breeder tree and the fitness thresholds from the operator's element.
 *  \param inIter XML iterator on the operator's element.
 *  \param ioSystem Evolutionary system; its factory allocates the breeder
 *    operators and the threshold fitnesses.
 *  \throw Beagle::IOException If the element is not named after the operator, if
 *    a breeder element cannot be read, or if a threshold's `Fitness` element has
 *    a missing or unknown `type` or cannot be read.
 *
 *  Every child element but `FitnessThresholds` is a breeder tree, read as by
 *  Beagle::ReplacementStrategyOp::readWithSystem(). The `FitnessThresholds`
 *  element (format in the class description) replaces the thresholds held;
 *  without it the thresholds are emptied, as at the start of a run.
 */
void HierarchicalFairCompetitionOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem)
{
	Beagle_StackTraceBeginM();

	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}

	setRootNode(NULL);
	mFitnessThresholds.clear();
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if(lChild->getType() != Beagle::XML::eData) continue;
		if(lChild->getValue() == "FitnessThresholds") {
			mFitnessThresholds.clear();
			for(Beagle::XML::ConstIterator lFitIter = lChild->getFirstChild(); lFitIter; ++lFitIter) {
				if(lFitIter->getType() != Beagle::XML::eData) continue;
				if(lFitIter->getValue() == "NullHandle") {
					mFitnessThresholds.push_back(NULL);
					continue;
				}
				if(lFitIter->getValue() != "Fitness") {
					throw Beagle_IOExceptionNodeM(*lFitIter, "tag <Fitness> or <NullHandle> expected!");
				}
				const std::string&     lFitnessType = lFitIter->getAttribute("type");
				Fitness::Alloc::Handle lFitnessAlloc =
					castHandleT<Fitness::Alloc>(ioSystem.getFactory().getAllocator(lFitnessType));
				if(lFitnessAlloc == NULL) {
					std::ostringstream lOSS;
					lOSS << "threshold fitness type '" << lFitnessType << "' is not valid!";
					throw Beagle_IOExceptionNodeM(*lFitIter, lOSS.str());
				}
				Fitness::Handle lFitness = castHandleT<Fitness>(lFitnessAlloc->allocate());
				lFitness->read(lFitIter);
				mFitnessThresholds.push_back(lFitness);
			}
			continue;
		}
		// The node allocates and checks its operator as it reads the element.
		BreederNode::Handle lNode = new BreederNode;
		lNode->readWithSystem(lChild, ioSystem);
		if(getRootNode() == NULL) {
			setRootNode(lNode);
		} else {
			BreederNode::Handle lBreederChild;
			for(lBreederChild = getRootNode(); lBreederChild->getNextSibling() != NULL;
			    lBreederChild = lBreederChild->getNextSibling());
			lBreederChild->setNextSibling(lNode);
		}
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the operator's element: the breeder tree, then the fitness thresholds.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 *
 *  Writes the breeder trees as Beagle::ReplacementStrategyOp::write() does, then,
 *  when the threshold table is not empty, the `FitnessThresholds` element read by
 *  readWithSystem() (format in the class description).
 */
void HierarchicalFairCompetitionOp::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();

	ioStreamer.openTag(getName(), inIndent);
	for(BreederNode::Handle lNode = getRootNode(); lNode != NULL; lNode = lNode->getNextSibling()) {
		lNode->write(ioStreamer, inIndent);
	}
	if(mFitnessThresholds.empty() == false) {
		ioStreamer.openTag("FitnessThresholds", inIndent);
		for(unsigned int i = 0; i < mFitnessThresholds.size(); ++i) {
			if(mFitnessThresholds[i] == NULL) {
				ioStreamer.openTag("NullHandle", inIndent);
				ioStreamer.closeTag();
			} else {
				mFitnessThresholds[i]->write(ioStreamer, inIndent);
			}
		}
		ioStreamer.closeTag();
	}
	ioStreamer.closeTag();

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Breeds new individuals with the breeder tree.
 *  \param inN Number of individuals to breed.
 *  \param ioDeme Deme used as the breeding pool; it is not modified.
 *  \param ioContext Evolutionary context; its randomizer chooses the branches.
 *  \return The \p inN new individuals, not yet in the deme.
 *
 *  Each individual comes from a root branch chosen by a roulette on the
 *  branches' breeding probabilities.
 */
Individual::Bag
HierarchicalFairCompetitionOp::generateIndividuals(unsigned int inN,
                                                   Deme& ioDeme, Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	Beagle_NonNullPointerAssertM(getRootNode());
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		"Processing using HFC replacement strategy the " << uint2ordinal(ioContext.getDemeIndex() + 1) << " deme");
	Beagle_LogTraceM(ioContext.getSystem().getLogger(), (*this));

	RouletteT<unsigned int> lRoulette;
	buildRoulette(lRoulette, ioContext);
	Individual::Bag             lNewIndividuals;
	BreederOp::SerialBreedScope lScope(ioContext.getSystem());
	for(unsigned int i = 0; i < inN; ++i) {
		lScope.nextOffspring();
		unsigned int       lIndexBreeder = lRoulette.select(ioContext.getSystem().getRandomizer());
		const BreederNode* lSelectedBreeder = getRootNode().getPointer();
		for(unsigned int j = 0; j < lIndexBreeder; ++j)
			lSelectedBreeder = lSelectedBreeder->getNextSibling().getPointer();
		Beagle_NonNullPointerAssertM(lSelectedBreeder);
		Beagle_NonNullPointerAssertM(lSelectedBreeder->getBreederOp());
		Individual::Handle lBredIndiv =
			lSelectedBreeder->getBreederOp()->breed(ioDeme, lSelectedBreeder->getFirstChild(), ioContext);
		lNewIndividuals.push_back(lBredIndiv);
		Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lBredIndiv);
	}
	return lNewIndividuals;
	Beagle_StackTraceEndM();
}
