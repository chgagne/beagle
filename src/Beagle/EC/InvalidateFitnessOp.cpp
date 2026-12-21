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
 *  \file   Beagle/EC/InvalidateFitnessOp.cpp
 *  \brief  Source code of class InvalidateFitnessOp.
 *  \author Matthew Walker
 *  \author Christian Gagne
 */

#include "Beagle/EC.hpp"

using namespace Beagle;
using namespace Beagle::EC;


/*!
 *  \brief Constructs a fitness invalidation operator.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
InvalidateFitnessOp::InvalidateFitnessOp(std::string inName) :
	BreederOp(inName)
{ }


/*!
 *  \brief Breeds one individual with the child breeder and invalidates its fitness.
 *  \param inBreedingPool Breeding pool, passed to the child breeder.
 *  \param inChild Node of the child breeder in the breeder tree; must not be NULL.
 *  \param ioContext Evolutionary context, passed to the child breeder.
 *  \return Individual returned by the child breeder, with an invalid fitness (or
 *    no fitness, if it had none).
 *
 *  Calls breed() of the child node's operator with the child's own first child,
 *  then calls Beagle::Fitness::setInvalid() if the individual has a valid
 *  fitness.
 */
Individual::Handle InvalidateFitnessOp::breed(Individual::Bag&           inBreedingPool,
                                              const BreederNode::Handle& inChild,
                                              Context&                   ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_NonNullPointerAssertM(inChild);
	Beagle_NonNullPointerAssertM(inChild->getBreederOp());
	Individual::Handle lBredIndividual =
		inChild->getBreederOp()->breed(inBreedingPool, inChild->getFirstChild(), ioContext);
	if((lBredIndividual->getFitness() != NULL) && (lBredIndividual->getFitness()->isValid())) {
		Beagle_LogDebugM(
			ioContext.getSystem().getLogger(),
			"Invalidating the fitness of the following bred individual");
		Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lBredIndividual);
		lBredIndividual->getFitness()->setInvalid();
	}
	return lBredIndividual;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the breeding probability of the child breeder.
 *  \param inChild Node of the child breeder in the breeder tree; must not be NULL.
 *  \return Value returned by getBreedingProba() of the child's operator.
 */
double InvalidateFitnessOp::getBreedingProba(const BreederNode::Handle& inChild)
{
	Beagle_StackTraceBeginM();
	Beagle_NonNullPointerAssertM(inChild);
	Beagle_NonNullPointerAssertM(inChild->getBreederOp());
	return inChild->getBreederOp()->getBreedingProba(inChild->getFirstChild());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Invalidates the fitness of every individual of the deme.
 *  \param ioDeme Deme whose individuals' fitnesses are invalidated; individuals
 *    without a fitness are skipped.
 *  \param ioContext Evolutionary context; its deme index and logger are used.
 */
void InvalidateFitnessOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		"Invalidating the fitness of every individual in the " << uint2ordinal(ioContext.getDemeIndex() + 1) << " deme");
	for(unsigned int i = 0; i < ioDeme.size(); i++) {
		if(ioDeme[i]->getFitness() != NULL) {
			Beagle_LogDebugM(
				ioContext.getSystem().getLogger(),
				"Invalidating the fitness of the " << uint2ordinal(i + 1) << " individual of the " << uint2ordinal(ioContext.getDemeIndex() + 1) << " deme");
			ioDeme[i]->getFitness()->setInvalid();
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether breed() can be called from several threads at once.
 *  \return True: breed() only invalidates the fitness of the individual its child
 *    returns. See Beagle::BreederOp::isBreedParallelSafe().
 */
bool InvalidateFitnessOp::isBreedParallelSafe() const
{
	return true;
}
