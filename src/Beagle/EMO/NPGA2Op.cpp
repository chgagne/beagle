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
 *  \file   Beagle/EMO/NPGA2Op.cpp
 *  \brief  Source code of class NPGA2Op.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EMO.hpp"

#include <cmath>
#include <cfloat>
#include <algorithm>
#include <typeinfo>

using namespace Beagle;


/*!
 *  \brief Constructs an NPGA2 selection operator.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
EMO::NPGA2Op::NPGA2Op(std::string inName) :
	Operator(inName)
{ }


/*!
 *  \brief Computes the niche count of an individual over a pool of individuals.
 *  \param inEvalIndividual Individual whose niche count is computed.
 *  \param inIndividualPool Individuals that count as neighbours; in operate(),
 *    those already selected.
 *  \return \f$\sum (1 - d/\sigma)\f$ over the individuals of the pool at a
 *    distance \f$d < \sigma\f$ (`ec.npga2.nicheradius`); 0 for an empty pool.
 *
 *  The distance is Beagle::Fitness::getDistance() between the fitnesses. The sum
 *  is accumulated in double precision, but each distance and the result are
 *  converted to float.
 *
 *  Since 4.1.0, operate() no longer calls this method: it keeps the niche count
 *  of each deme index and adds only the terms of the individuals selected since
 *  its last use, in the same order and with the same conversions, which gives
 *  the same values bit for bit. This method is kept for subclasses.
 */
float EMO::NPGA2Op::evalNicheCount(const Individual&      inEvalIndividual,
                                   const Individual::Bag& inIndividualPool) const
{
	Beagle_StackTraceBeginM();
	double                lNicheCount = 0.;
	const Fitness::Handle lEvalFitness = inEvalIndividual.getFitness();
	for(unsigned int i = 0; i < inIndividualPool.size(); ++i) {
		float lDistance = lEvalFitness->getDistance(*inIndividualPool[i]->getFitness());
		if(lDistance < mNicheRadius->getWrappedValue()) {
			lNicheCount += (1.0 - (lDistance / mNicheRadius->getWrappedValue()));
		}
	}
	return lNicheCount;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers the tournament size and the niche radius.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers `ec.npga2.tournsize` (UInt, default 2) and `ec.npga2.nicheradius`
 *  (Float, default 1.0), or takes the existing entries.
 */
void EMO::NPGA2Op::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	Operator::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"NPGA2 tournaments size",
			"UInt",
			"2",
			"Number of participants to tournaments in NPGA2 selection.");
		mNumberParticipants = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("ec.npga2.tournsize", new UInt(2), lDescription));
	}
	{
		Register::Description lDescription(
			"NPGA2 niche radius",
			"Float",
			"1.0",
			"Nice radius (sigma share) used to evaluate niche count in NPGA2 selection.");
		mNicheRadius = castHandleT<Float>(
			ioSystem.getRegister().insertEntry("ec.npga2.nicheradius", new Float(1.0f), lDescription));
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the deme by the winners of as many NPGA2 tournaments as it
 *    has individuals.
 *  \param ioDeme Deme to process; it keeps its size.
 *  \param ioContext Evolutionary context; the system's randomizer draws the
 *    participants and its factory allocates the copies.
 *
 *  See the class description for the tournament. An individual that wins more
 *  than once is copied for its second and later wins.
 */
void EMO::NPGA2Op::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if(ioDeme.size() == 0) return;

	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Applying NPGA2 multiobjective selection on the ") +
			uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");

	std::vector<bool> lAlreadySelectedIndiv(ioDeme.size(), false);
	Individual::Bag   lSelectedIndividual;
	const Factory&    lFactory = ioContext.getSystem().getFactory();

	// Niche counts kept per deme index and brought up to date only when a tie
	// needs them: lNicheSums[k] holds the sum over the first lNicheTerms[k]
	// selected individuals. Terms are added in selection order with the
	// conversions of evalNicheCount(), so the values are bit for bit the same.
	const float                 lNicheRadius = mNicheRadius->getWrappedValue();
	std::vector<const Fitness*> lSelectedFitnesses;
	std::vector<double>         lNicheSums;
	std::vector<unsigned int>   lNicheTerms;
	// Contiguous path (4.1.0): when every fitness of the deme is a valid
	// FitnessMultiObj or FitnessMultiObjMin (exact types, so getDistance() is
	// the Euclidean distance of FitnessMultiObj) with the same number of
	// objectives, the objectives are copied once into lDemeObjectives and the
	// distance is computed inline, with the operations of getDistance() in the
	// same order. A pair whose squared distance exceeds radius^2 x (1 + 1e-6) is
	// skipped: its distance, rounded to float, is then above the radius (float
	// rounding is 6e-8 relative, the margin 5e-7), so it would add nothing. NaN
	// fails that test and takes the full computation, as before. A selected
	// individual is a deme individual or a copy of one, with the same objectives,
	// so lSelectedIndices (deme indices) stands for lSelectedFitnesses. Any other
	// deme takes the virtual getDistance() path.
	std::vector<double>       lDemeObjectives;
	std::vector<unsigned int> lSelectedIndices;
	unsigned int              lNumObj = 0;
	bool                      lInline = true;
	for(unsigned int i = 0; lInline && (i < ioDeme.size()); ++i) {
		const Fitness* lFitness = ioDeme[i]->getFitnessPointer();
		if((lFitness == NULL) ||
		   ((typeid(*lFitness) != typeid(FitnessMultiObj)) && (typeid(*lFitness) != typeid(FitnessMultiObjMin)))) {
			lInline = false;
			break;
		}
		const FitnessMultiObj& lMO = static_cast<const FitnessMultiObj&>(*lFitness);
		if(i == 0) {
			lNumObj = lMO.size();
			lDemeObjectives.reserve(std::size_t(ioDeme.size()) * lNumObj);
		}
		if(!lMO.isValid() || (lMO.size() != lNumObj)) {
			lInline = false;
			break;
		}
		lDemeObjectives.insert(lDemeObjectives.end(), lMO.begin(), lMO.end());
	}
	const double lRejectSquare = double(lNicheRadius) * double(lNicheRadius) * (1.0 + 1e-6);
	auto         lNicheCount = [&](unsigned int inIndex) -> float {
		if(lNicheSums.empty()) {
			lNicheSums.assign(ioDeme.size(), 0.);
			lNicheTerms.assign(ioDeme.size(), 0);
		}
		double& lSum = lNicheSums[inIndex];
		if(lInline) {
			const double* lA = lDemeObjectives.data() + (std::size_t(inIndex) * lNumObj);
			for(unsigned int s = lNicheTerms[inIndex]; s < lSelectedIndices.size(); ++s) {
				const double* lB = lDemeObjectives.data() + (std::size_t(lSelectedIndices[s]) * lNumObj);
				double        lSumSquare = 0.;
				for(unsigned int i = 0; i < lNumObj; ++i) {
					const double lDiff = lA[i] - lB[i];
					lSumSquare += lDiff * lDiff;
				}
				if(lSumSquare > lRejectSquare) continue;
				float lDistance = std::sqrt(lSumSquare);
				if(lDistance < lNicheRadius) {
					lSum += (1.0 - (lDistance / lNicheRadius));
				}
			}
			lNicheTerms[inIndex] = lSelectedIndices.size();
			return lSum;
		}
		const Fitness* lEvalFitness = ioDeme[inIndex]->getFitnessPointer();
		for(unsigned int s = lNicheTerms[inIndex]; s < lSelectedFitnesses.size(); ++s) {
			float lDistance = lEvalFitness->getDistance(*lSelectedFitnesses[s]);
			if(lDistance < lNicheRadius) {
				lSum += (1.0 - (lDistance / lNicheRadius));
			}
		}
		lNicheTerms[inIndex] = lSelectedFitnesses.size();
		return lSum;
	};

	// Generate new generation by selection
	for(unsigned int i = 0; i < ioDeme.size(); ++i) {

		// First participant
		unsigned int lFirstParticipant =
			ioContext.getSystem().getRandomizer().rollInteger(0, ioDeme.size() - 1);
		std::vector<unsigned int> lNDParticipants(1, lFirstParticipant);

		// Following participants to tournament
		for(unsigned int j = 1; j < mNumberParticipants->getWrappedValue(); ++j) {
			unsigned int lParticipant =
				ioContext.getSystem().getRandomizer().rollInteger(0, ioDeme.size() - 1);
			// Test if participant is dominated or dominate other participants
			bool           lIsDominated = false;
			const Fitness* lPartFitness = ioDeme[lParticipant]->getFitnessPointer();
			// Index k advances only when nothing is erased, so that the element
			// moved into position k after an erase is tested too.
			for(unsigned int k = 0; k < lNDParticipants.size();) {
				const Fitness* lFitnessNDk = ioDeme[lNDParticipants[k]]->getFitnessPointer();
				if(lPartFitness->isDominated(*lFitnessNDk)) {
					lIsDominated = true;
				} else if(lFitnessNDk->isDominated(*lPartFitness)) {
					lNDParticipants.erase(lNDParticipants.begin() + k);
					continue;
				}
				++k;
			}
			if(lIsDominated == false) lNDParticipants.push_back(lParticipant);
		}

		// Test if there is a tie. If so evaluate niche count.
		Beagle_AssertM(lNDParticipants.size() != 0);
		unsigned int lWinner = lNDParticipants[0];
		if(lNDParticipants.size() > 1) {
			float lLowestNicheCount = lNicheCount(lNDParticipants[0]);
			for(unsigned int j = 1; j < lNDParticipants.size(); ++j) {
				float lNicheCountJ = lNicheCount(lNDParticipants[j]);
				if(lNicheCountJ < lLowestNicheCount) {
					lLowestNicheCount = lNicheCountJ;
					lWinner = lNDParticipants[j];
				}
			}
		}

		// Put winner in selected individual bag
		if(lAlreadySelectedIndiv[lWinner]) {
			std::string               lIndividualType = ioDeme[lWinner]->getType();
			Individual::Alloc::Handle lIndividualAlloc =
				castHandleT<Individual::Alloc>(lFactory.getAllocator(lIndividualType));
			Individual::Handle lIndividual = castHandleT<Individual>(lIndividualAlloc->allocate());
			lIndividual->copy(*ioDeme[lWinner], ioContext.getSystem());
			lSelectedIndividual.push_back(lIndividual);
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				uint2ordinal(lWinner + 1) + " individual selected again in NPGA2 selection process");
		} else {
			lSelectedIndividual.push_back(ioDeme[lWinner]);
			lAlreadySelectedIndiv[lWinner] = true;
			Beagle_LogVerboseM(
				ioContext.getSystem().getLogger(),
				uint2ordinal(lWinner + 1) + " individual selected in NPGA2 selection process");
		}
		lSelectedFitnesses.push_back(lSelectedIndividual.back()->getFitnessPointer());
		lSelectedIndices.push_back(lWinner);
	}

	// Copy selected individuals into deme
	for(unsigned int j = 0; j < ioDeme.size(); ++j) ioDeme[j] = lSelectedIndividual[j];
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Warns about a hall-of-fame.
 *  \param ioSystem Evolutionary system.
 *
 *  Unless the `HallOfFame` concept of the factory is a
 *  Beagle::EMO::ParetoFrontHOF (the EMO package's default, which holds the
 *  Pareto front), logs a warning (at the info level) for each of
 *  `ec.hof.vivasize` and `ec.hof.demesize` that is registered and greater
 *  than 0.
 */
void EMO::NPGA2Op::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	// A Pareto-front hall-of-fame is meaningful in a multiobjective EA.
	Allocator::Handle lHOFAlloc = ioSystem.getFactory().getConceptAllocator("HallOfFame");
	if(lHOFAlloc != NULL) {
		Object::Handle lHOF = lHOFAlloc->allocate();
		if(dynamic_cast<ParetoFrontHOF*>(lHOF.getPointer()) != NULL) return;
	}

	if(ioSystem.getRegister().isRegistered("ec.hof.vivasize")) {
		UInt::Handle lVivaHOFSize =
			castHandleT<UInt>(ioSystem.getRegister().getEntry("ec.hof.vivasize"));
		if(lVivaHOFSize->getWrappedValue() > 0) {
			Beagle_LogInfoM(
				ioSystem.getLogger(),
				std::string("WARNING: the vivarium hall-of-fame size (parameter 'ec.hof.vivasize') ") +
					std::string("is non-zero; the hall-of-fame is not meaningful in a multiobjective ") +
					std::string("EA context"));
		}
	}
	if(ioSystem.getRegister().isRegistered("ec.hof.demesize")) {
		UInt::Handle lVivaHOFSize =
			castHandleT<UInt>(ioSystem.getRegister().getEntry("ec.hof.demesize"));
		if(lVivaHOFSize->getWrappedValue() > 0) {
			Beagle_LogInfoM(
				ioSystem.getLogger(),
				std::string("WARNING: the demes hall-of-fame size (parameter 'ec.hof.demesize') ") +
					std::string("is non-zero; the hall-of-fame is not meaningful in a multiobjective ") +
					std::string("EA context"));
		}
	}

	Beagle_StackTraceEndM();
}
