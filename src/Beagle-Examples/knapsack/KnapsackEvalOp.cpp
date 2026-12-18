/*
 *  Multiobjective 0/1 Knapsack (knapsack):
 *  Copyright (C) 2003-2026 by Christian Gagne and Marc Parizeau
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
 *  \file   knapsack/KnapsackEvalOp.cpp
 *  \brief  Implementation of the class KnapsackEvalOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"
#include "Beagle/BitStr.hpp"
#include "Beagle/EMO.hpp"
#include "KnapsackEvalOp.hpp"
#include <cmath>
#include <sstream>

//! Number of objects drawn by KnapsackEvalOp::init() when no instance is given.
#define BEAGLE_KNAPSACK_NBOBJECTS 24


using namespace Beagle;

/*!
 *  \brief Constructs the operator, named "KnapsackEvalOp".
 *
 *  The objects are known only after registerParams() and init().
 */
KnapsackEvalOp::KnapsackEvalOp() :
	EvaluationOp("KnapsackEvalOp"),
	mSumWeight(0.0)
{ }


/*!
 *  \brief Computes the two objectives of an individual.
 *  \param inIndividual Individual to evaluate; it must hold exactly one
 *    Beagle::BitStr::BitString, no longer than the object vectors.
 *  \param ioContext Evolutionary context; not used.
 *  \return New Beagle::EMO::FitnessMultiObj: the total value of the objects
 *    whose bit is set, then the total weight minus the weight of those objects.
 *  \throw Beagle::RunTimeException If the individual does not hold exactly one
 *    genotype, or if its bit string is longer than the object vectors (since
 *    4.0; read out of bounds before).
 */
Fitness::Handle KnapsackEvalOp::evaluate(Individual& inIndividual, Context& /*ioContext*/)
{
	if(inIndividual.size() != 1)
		throw Beagle_RunTimeExceptionM("A knapsack individual must hold exactly one bit string!");
	BitStr::BitString::Handle lBitString = castHandleT<BitStr::BitString>(inIndividual[0]);
	if(lBitString->size() > (unsigned int)mObjectValues->eigen().size()) {
		std::ostringstream lOSS;
		lOSS << "A knapsack bit string of " << lBitString->size() << " bits is longer than the number of objects (";
		lOSS << mObjectValues->eigen().size() << ")!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	float lValue = 0.0;
	float lWeight = 0.0;
	for(unsigned int i = 0; i < lBitString->size(); ++i) {
		if((*lBitString)[i]) {
			lValue += mObjectValues->eigen()[i];
			lWeight += mObjectWeights->eigen()[i];
		}
	}
	EMO::FitnessMultiObj::Handle lFitness = new EMO::FitnessMultiObj(2);
	(*lFitness)[0] = lValue;
	(*lFitness)[1] = (mSumWeight - lWeight);
	return lFitness;
}


/*!
 *  \brief Registers the object vectors and takes the bit string length entry.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::EvaluationOp::registerParams(), then registers
 *  `ks.object.values` and `ks.object.weights` (Vector, empty by default) and
 *  `bitstr.init.numberbits` (UInt; default 0, replaced by the length given to
 *  Beagle::BitStr::Package when that package is added), taking the existing
 *  entries where they are already registered.
 */
void KnapsackEvalOp::registerParams(System& ioSystem)
{
	Beagle::EvaluationOp::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Values of the available objects that can be put into the knapsack. ";
		lOSS << "If the object values is not specified, it will be randomly generated ";
		lOSS << "at the initialization time.";
		Register::Description lDescription(
			"Knapsack object values",
			"Vector",
			"",
			lOSS.str());
		mObjectValues = castHandleT<Vector>(
			ioSystem.getRegister().insertEntry("ks.object.values", new Vector(0), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Weights of the available objects that can be put into the knapsack. ";
		lOSS << "If the object weights is not specified, it will be randomly generated ";
		lOSS << "at the initialization time.";
		Register::Description lDescription(
			"Knapsack object weights",
			"Vector",
			"",
			lOSS.str());
		mObjectWeights = castHandleT<Vector>(
			ioSystem.getRegister().insertEntry("ks.object.weights", new Vector(0), lDescription));
	}
	{
		Register::Description lDescription(
			"Initial number of bits in strings",
			"UInt",
			"0",
			"Number of bits of initialized bit strings, set to the number of objects.");
		mIntVectorSize = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("bitstr.init.numberbits", new UInt(0), lDescription));
	}
}


/*!
 *  \brief Completes the problem instance and sets the bit string length.
 *  \param ioSystem System; its randomizer draws the objects and its logger
 *    receives them.
 *  \throw Beagle::RunTimeException If the two vectors have different sizes.
 *
 *  If both `ks.object.values` and `ks.object.weights` are empty, fills them
 *  with 24 values and 24 weights drawn alternately (value, then weight, for
 *  each object) with Beagle::Randomizer::rollUniform(1, 10). Otherwise uses
 *  them as given. Then computes the total weight, sets
 *  `bitstr.init.numberbits` to the number of objects, and logs the totals and
 *  both vectors at the info level.
 */
void KnapsackEvalOp::init(System& ioSystem)
{
	Beagle::EvaluationOp::init(ioSystem);

	float lSumValue = 0.0;
	if((mObjectValues->eigen().size() == 0) && (mObjectWeights->eigen().size() == 0)) {
		mObjectValues->eigen().resize(BEAGLE_KNAPSACK_NBOBJECTS);
		mObjectWeights->eigen().resize(BEAGLE_KNAPSACK_NBOBJECTS);
		mSumWeight = 0.0;
		for(unsigned int i = 0; i < BEAGLE_KNAPSACK_NBOBJECTS; ++i) {
			lSumValue += mObjectValues->eigen()[i] = ioSystem.getRandomizer().rollUniform(1.0, 10.0);
			mSumWeight += mObjectWeights->eigen()[i] = ioSystem.getRandomizer().rollUniform(1.0, 10.0);
		}
	} else if(mObjectValues->eigen().size() != mObjectWeights->eigen().size()) {
		std::ostringstream lOSS;
		lOSS << "Objects value and weight of evaluation operator (registered as ";
		lOSS << "'ks.object.values' and 'ks.object.weights' parameters) must be of the same size!";
		throw Beagle_RunTimeExceptionM(lOSS.str().c_str());
	} else {
		mSumWeight = 0.0;
		for(unsigned int i = 0; i < mObjectValues->eigen().size(); ++i) {
			lSumValue += mObjectValues->eigen()[i];
			mSumWeight += mObjectWeights->eigen()[i];
		}
	}

	mIntVectorSize->getWrappedValue() = mObjectValues->eigen().size();

	Beagle_LogInfoM(
		ioSystem.getLogger(),
		std::string("Sum of possible knapsack value is ") + dbl2str(lSumValue) +
			std::string(", while sum of possible knapsack weight is ") + dbl2str(mSumWeight));
	Beagle_LogInfoM(
		ioSystem.getLogger(),
		"Objects value and weights that can be put knapsack");
	Beagle_LogM(
		ioSystem.getLogger(),
		Logger::eInfo,
		*mObjectValues);
	Beagle_LogM(
		ioSystem.getLogger(),
		Logger::eInfo,
		*mObjectWeights);
}
