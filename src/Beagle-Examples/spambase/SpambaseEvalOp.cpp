/*
 *  SPAM e-mail database (spambase):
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
 *  \file   Beagle-Examples/spambase/SpambaseEvalOp.cpp
 *  \brief  Implementation of the class SpambaseEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"
#include "SpambaseEvalOp.hpp"

#include <cmath>
#include <fstream>
#include <algorithm>

using namespace Beagle;


/*!
 *  \brief Constructs the operator, named `SpambaseEvalOp`, and the names of its
 *    Spambase_Inputs input tokens.
 */
SpambaseEvalOp::SpambaseEvalOp() :
	GP::EvaluationOp("SpambaseEvalOp"),
	mInputNames(Spambase_Inputs)
{
	for(unsigned int j = 0; j < mInputNames.size(); ++j) {
		std::ostringstream lOSS;
		lOSS << "IN" << j;
		mInputNames[j] = lOSS.str();
	}
}


/*!
 *  \brief Runs the individual on a random sample of the e-mails and returns the
 *    fraction classified right.
 *  \param inIndividual GP individual to evaluate; it is not modified.
 *  \param ioContext Evolutionary context of the evaluation: it gives the data set,
 *    the randomizer that draws the sample, and the input tokens' values for this
 *    thread.
 *  \return A new Beagle::EC::FitnessSimple holding the classification rate on the
 *    sample, between 0 and 1.
 *  \throw Beagle::RunTimeException If the system has no component named
 *    `DataSet` (thrown by Beagle::System::getComponent()) or that component is
 *    not a Beagle::DataSetClassification, if the data set is empty, or (from
 *    setValue()) if a sample has more features than there are IN tokens.
 *
 *  The steps are given in the class description.
 */
Fitness::Handle SpambaseEvalOp::evaluate(GP::Individual& inIndividual, GP::Context& ioContext)
{
	// Get reference to data set
	// getComponent() throws if there is none; castHandleT() would not check the
	// type in a Release build.
	DataSetClassification::Handle lDataSet =
		dynamic_cast<DataSetClassification*>(ioContext.getSystem().getComponent("DataSet").getPointer());
	if(lDataSet == NULL) {
		throw Beagle_RunTimeExceptionM("The component named 'DataSet' is not a Beagle::DataSetClassification!");
	}

	if(lDataSet->empty()) {
		throw Beagle_RunTimeExceptionM("The spambase data set is empty: no e-mail to evaluate the individuals on!");
	}

	// Generate indices used as data subset for fitness evaluation
	std::vector<unsigned int> lSubSet(lDataSet->size());
	for(unsigned int i = 0; i < lSubSet.size(); ++i) lSubSet[i] = i;
	Beagle::randomShuffle(lSubSet.begin(), lSubSet.end(),
	                      ioContext.getSystem().getRandomizer());
	if(Spambase_TestSize < lSubSet.size()) {
		lSubSet.resize(Spambase_TestSize);
	}

	// Evaluate sampled test cases (all the data set when it has fewer rows than
	// Spambase_TestSize)
	// Inputs bound at their first use in this evaluation (a name is looked up
	// only if a sample has that feature, as with the by-name setValue()).
	std::vector<GP::InputSlot> lSlots(mInputNames.size());
	unsigned int               lCorrectCount = 0;
	for(unsigned int i = 0; i < lSubSet.size(); ++i) {
		const bool             lPositiveID = ((*lDataSet)[lSubSet[i]].first == 1);
		const Eigen::VectorXd& lData = (*lDataSet)[lSubSet[i]].second.eigen();
		for(unsigned int j = 0; j < lData.size(); ++j) {
			if(j < mInputNames.size()) {
				if(!lSlots[j].isBound()) lSlots[j] = bindInput(mInputNames[j], ioContext);
				setValue(lSlots[j], Double(lData[j]), ioContext);
			} else {
				// More features than tokens: setValue() throws on this name.
				std::ostringstream lOSS;
				lOSS << "IN" << j;
				setValue(lOSS.str(), Double(lData[j]), ioContext);
			}
		}
		Bool lResult;
		inIndividual.run(lResult, ioContext);
		if(lResult.getWrappedValue() == lPositiveID) ++lCorrectCount;
	}
	double lFitness = double(lCorrectCount) / lSubSet.size();
	return new EC::FitnessSimple(lFitness);
}
