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
 *  \file   Beagle/EC/SelectRouletteOp.cpp
 *  \brief  Source code of class SelectRouletteOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

using namespace Beagle;
using namespace Beagle::EC;


namespace
{

/*!
 *  \brief Returns the roulette weight of an individual: its simple fitness value.
 *  \param inIndividual Individual of the pool.
 *  \param inIndex Index of the individual in the pool, for the message.
 *  \return The value of the individual's Beagle::EC::FitnessSimple.
 *  \throw Beagle::RunTimeException If the individual has no fitness, if its
 *    fitness is not a Beagle::EC::FitnessSimple or a subclass, or if the value is
 *    negative.
 */
double rouletteWeight(const Individual& inIndividual, unsigned int inIndex)
{
	const Fitness::Handle& lFitness = inIndividual.getFitness();
	const FitnessSimple*   lSimple = dynamic_cast<const FitnessSimple*>(lFitness.getPointer());
	if(lSimple == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("SelectRouletteOp needs fitnesses of type FitnessSimple ") +
		                               "or a subclass, but the " + uint2ordinal(inIndex + 1) +
		                               " individual of the pool has " +
		                               ((lFitness == NULL) ? std::string("no fitness") : ("a fitness of type " + lFitness->getType())) +
		                               ".");
	}
	const double lValue = lSimple->getValue();
	if(lValue < 0.0) {
		std::ostringstream lOSS;
		lOSS << "SelectRouletteOp needs non-negative fitness values, but the " << uint2ordinal(inIndex + 1);
		lOSS << " individual of the pool has the fitness " << lValue << ".";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	return lValue;
}

} // namespace


/*!
 *  \brief Constructs a roulette selection operator.
 *  \param inReproProbaName Register key of the reproduction probability, passed to
 *    Beagle::EC::SelectionOp.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
SelectRouletteOp::SelectRouletteOp(std::string inReproProbaName, std::string inName) :
	Beagle::EC::SelectionOp(inReproProbaName, inName)
{ }


/*!
 *  \brief Selects \p inN individuals of a pool with one roulette wheel.
 *  \param inN Number of selections to make.
 *  \param ioPool Pool of individuals; it is not modified.
 *  \param ioContext Evolutionary context; its system's randomizer and logger are
 *    used.
 *  \param outSelections Selection table written: resized to the pool size, entry
 *    \e j is the number of times individual \e j was selected.
 *  \throw Beagle::RunTimeException If \p inN is not 0 and the pool is empty, or
 *    if a fitness is missing, not a Beagle::EC::FitnessSimple, or negative.
 *
 *  Builds and optimizes the wheel once, then draws \p inN times; see the class
 *  description.
 */
void SelectRouletteOp::selectManyIndividuals(unsigned int               inN,
                                             Beagle::Individual::Bag&   ioPool,
                                             Beagle::Context&           ioContext,
                                             std::vector<unsigned int>& outSelections)
{
	Beagle_StackTraceBeginM();
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Selecting ") + uint2str(inN) + " individuals from a pool of " + uint2str(ioPool.size()) +
			" individuals");
	outSelections.clear();
	outSelections.resize(ioPool.size(), 0);
	if(inN == 0) return;
	if(ioPool.size() == 0) {
		throw Beagle_RunTimeExceptionM("Pool for selection is empty!");
	}
	RouletteT<unsigned int> lRoulette;
	for(unsigned int i = 0; i < ioPool.size(); ++i) {
		Beagle_NonNullPointerAssertM(ioPool[i]);
		lRoulette.insert(i, rouletteWeight(*ioPool[i], i));
	}
	lRoulette.optimize();
	for(unsigned int i = 0; i < inN; ++i) {
		outSelections[lRoulette.select(ioContext.getSystem().getRandomizer())]++;
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Selects one individual with a probability proportional to its fitness.
 *  \param ioPool Pool of individuals; it is not modified. Their fitness values
 *    must be non-negative and maximized (see the class description).
 *  \param ioContext Evolutionary context; its system's randomizer is used.
 *  \return Index of the selected individual in \p ioPool.
 *  \throw Beagle::RunTimeException If the pool is empty, or if a fitness is
 *    missing, not a Beagle::EC::FitnessSimple, or negative.
 */
unsigned int SelectRouletteOp::selectOneIndividual(Individual::Bag& ioPool, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(ioPool.size() == 0) {
		throw Beagle_RunTimeExceptionM("Pool for selection is empty!");
	}
	RouletteT<unsigned int> lRoulette;
	for(unsigned int i = 0; i < ioPool.size(); ++i) {
		Beagle_NonNullPointerAssertM(ioPool[i]);
		lRoulette.insert(i, rouletteWeight(*ioPool[i], i));
	}
	return lRoulette.select(ioContext.getSystem().getRandomizer());
	Beagle_StackTraceEndM();
}
