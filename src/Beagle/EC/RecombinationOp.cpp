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
 *  \file   Beagle/EC/RecombinationOp.cpp
 *  \brief  Source code of class RecombinationOp.
 *  \author Christian Gagne
 */

#include "Beagle/EC.hpp"

#include <vector>
#include <algorithm>

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs a recombination operator.
 *  \param inRecombProbaName Register key of the recombination probability; it can
 *    also be set by the XML attribute `recombpb`.
 *  \param inNumberRecombName Register key of the number of parents; it can also be
 *    set by the XML attribute `nbrindrecomb`.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
RecombinationOp::RecombinationOp(std::string inRecombProbaName, std::string inNumberRecombName, std::string inName) :
	Beagle::BreederOp(inName),
	mRecombProbaName(inRecombProbaName),
	mNumberRecombName(inNumberRecombName)
{ }


/*!
 *  \brief Gathers parents and returns the child recombined from them.
 *  \param inBreedingPool Breeding pool the parents come from.
 *  \param inChild Child node in the breeder tree, or NULL; when not NULL it must
 *    hold a breeder operator, called once per parent.
 *  \param ioContext Evolutionary context.
 *  \return The child built by recombine(), with an invalid fitness.
 *
 *  See the class description for how the parents are gathered with and without a
 *  child breeder. The child is traced in the history when there is one.
 */
Individual::Handle RecombinationOp::breed(Individual::Bag&           inBreedingPool,
                                          const BreederNode::Handle& inChild,
                                          Context&                   ioContext)
{
	Beagle_StackTraceBeginM();

	// Generate parents for recombination.
	Individual::Bag::Handle lParents = new Individual::Bag;
	if(inChild == NULL) {
		const unsigned int lNbGenerated =
			(mNumberRecomb->getWrappedValue() == 0) ? inBreedingPool.size() : minOf<unsigned int>(inBreedingPool.size(), mNumberRecomb->getWrappedValue());
		if(lNbGenerated == inBreedingPool.size())
			(*lParents) = inBreedingPool;
		else {
			std::vector<unsigned int> lIndices(inBreedingPool.size());
			for(unsigned int i = 0; i < lIndices.size(); ++i) lIndices[i] = i;
			Beagle::randomShuffle(lIndices.begin(), lIndices.end(),
			                      ioContext.getSystem().getRandomizer());
			for(unsigned int i = 0; i < lNbGenerated; ++i) {
				lParents->push_back(inBreedingPool[lIndices[i]]);
			}
		}
	} else {
		Beagle_NonNullPointerAssertM(inChild->getBreederOp());
		const unsigned int lNbGenerated =
			(mNumberRecomb->getWrappedValue() == 0) ? inBreedingPool.size() : minOf<unsigned int>(inBreedingPool.size(), mNumberRecomb->getWrappedValue());
		for(unsigned int i = 0; i < lNbGenerated; ++i) {
			Individual::Handle lIndiv = inChild->getBreederOp()->breed(inBreedingPool,
			                                                           inChild->getFirstChild(),
			                                                           ioContext);
			lParents->push_back(lIndiv);
		}
	}

	// Log parents selected for recombination.
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Recombining ") + uint2str(lParents->size()) + std::string(" individuals together"));

	// Do recombination operation on parent and get the resulting child.
	Individual::Handle lChildIndiv = recombine(*lParents, ioContext);
	if(lChildIndiv->getFitness() != NULL) {
		lChildIndiv->getFitness()->setInvalid();
	}

	// Log information to history, if it is used.
	History::Handle lHistory = castHandleT<History>(ioContext.getSystem().haveComponent("History"));
	if(lHistory != NULL) {
		std::vector<HistoryID> lParentNames;
		for(unsigned int i = 0; i < lParents->size(); ++i) {
			HistoryID::Handle lHID = castHandleT<HistoryID>(lParents->at(i)->getMember("HistoryID"));
			if(lHID != NULL) lParentNames.push_back(*lHID);
		}
		lHistory->incrementHistoryVar(*lChildIndiv);
		lHistory->trace(ioContext, lParentNames, lChildIndiv, getName(), "recombination");
	}

	return lChildIndiv;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the recombination probability, the weight of this breeder.
 *  \param inChild Child node in the breeder tree; ignored.
 *  \return Current value of the recombination probability.
 */
double RecombinationOp::getBreedingProba(const BreederNode::Handle&)
{
	Beagle_StackTraceBeginM();
	return mRecombProba->getWrappedValue();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the number of parents and the recombination probability.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::BreederOp::registerParams(), then registers the two keys named by
 *  the constructor or the XML attributes (UInt, default 0, and Double, default
 *  0.5), or takes the existing entries if another operator registered them first.
 */
void RecombinationOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	BreederOp::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Number of individuals used for each recombination. If this parameter is set to 0, ";
		lOSS << "the number of individual recombined is equal to the complete population size.";
		Register::Description lDescription(
			"Number of individuals recombined",
			"UInt",
			"0",
			lOSS.str());
		mNumberRecomb = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry(mNumberRecombName, new UInt(0), lDescription));
	}
	{
		Register::Description lDescription(
			"Individual recombination probability",
			"Double",
			"0.5",
			"Single individual recombination probability for a generation.");
		mRecombProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mRecombProbaName, new Double(0.5), lDescription));
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces individuals of the deme by children recombined from the deme.
 *  \param ioDeme Deme to recombine; each slot is replaced, with the recombination
 *    probability, by a new child.
 *  \param ioContext Context of the evolution.
 *  \throw Beagle::ValidationException If the recombination probability is negative.
 *
 *  For each slot, draws a uniform number in [0, 1); if it is not greater than the
 *  probability, draws distinct parents from the deme (all of them when the number
 *  of parents is the deme size) and calls recombine(). The
 *  replacements are made after all the children are built; see the class
 *  description.
 */
void RecombinationOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_ValidateParameterM(mRecombProba->getWrappedValue() >= 0.0, mRecombProbaName, "<0");

	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Recombining individuals of the ") +
			uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Recombining individuals with probability ") +
			dbl2str(mRecombProba->getWrappedValue()));

	History::Handle lHistory = castHandleT<History>(ioContext.getSystem().haveComponent("History"));
	Individual::Bag lRecombinedIndiv(ioDeme.size());
	for(unsigned int i = 0; i < lRecombinedIndiv.size(); ++i) {
		if(ioContext.getSystem().getRandomizer().rollUniform() <= mRecombProba->getWrappedValue()) {
			Individual::Bag::Handle lParents = new Individual::Bag;
			const unsigned int      lNbGenerated =
				(mNumberRecomb->getWrappedValue() == 0) ? ioDeme.size() : minOf<unsigned int>(ioDeme.size(), mNumberRecomb->getWrappedValue());
			if(lNbGenerated == ioDeme.size())
				(*lParents) = ioDeme;
			else {
				std::vector<unsigned int> lIndices(ioDeme.size());
				for(unsigned int j = 0; j < lIndices.size(); ++j) lIndices[j] = j;
				Beagle::randomShuffle(lIndices.begin(), lIndices.end(),
				                      ioContext.getSystem().getRandomizer());
				for(unsigned int j = 0; j < lNbGenerated; ++j) {
					lParents->push_back(ioDeme[lIndices[j]]);
				}
			}
			lRecombinedIndiv[i] = recombine(*lParents, ioContext);
			if(lRecombinedIndiv[i]->getFitness() != NULL) {
				lRecombinedIndiv[i]->getFitness()->setInvalid();
			}
			// Log and update history.
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				std::string("The ") + uint2ordinal(i + 1) +
					std::string(" individual as been replaced by recombination"));
			if(lHistory != NULL) {
				std::vector<HistoryID> lParentNames;
				for(unsigned int j = 0; j < lParents->size(); ++j) {
					HistoryID::Handle lHID = castHandleT<HistoryID>(lParents->at(j)->getMember("HistoryID"));
					if(lHID != NULL) lParentNames.push_back(*lHID);
				}
				lHistory->incrementHistoryVar(*lRecombinedIndiv[i]);
				lHistory->trace(ioContext, lParentNames, lRecombinedIndiv[i], getName(), "recombination");
			}
		}
	}
	for(unsigned int i = 0; i < ioDeme.size(); ++i) {
		if(lRecombinedIndiv[i] != NULL) ioDeme[i] = lRecombinedIndiv[i];
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's element.
 *  \param inIter Iterator on the operator's XML element.
 *  \param ioSystem Evolutionary system; not used.
 *  \throw Beagle::IOException If the element is not a tag named after the operator.
 *
 *  A non-empty attribute `recombpb` or `nbrindrecomb` replaces the register key of
 *  the recombination probability or of the number of parents.
 */
void RecombinationOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string lRecombProbaReadName = inIter->getAttribute("recombpb");
	if(lRecombProbaReadName.empty() == false) mRecombProbaName = lRecombProbaReadName;
	std::string lNumberRecombReadName = inIter->getAttribute("nbrindrecomb");
	if(lNumberRecombReadName.empty() == false) mNumberRecombName = lNumberRecombReadName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the attributes `recombpb` and `nbrindrecomb`, the register keys of
 *    the two parameters.
 *  \param ioStreamer XML streamer, positioned inside the operator's tag.
 *  \param inIndent Whether the output is indented; not used.
 */
void RecombinationOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.insertAttribute("recombpb", mRecombProbaName);
	ioStreamer.insertAttribute("nbrindrecomb", mNumberRecombName);
	Beagle_StackTraceEndM();
}
