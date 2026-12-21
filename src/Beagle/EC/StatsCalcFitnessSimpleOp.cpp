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
 *  \file   Beagle/EC/StatsCalcFitnessSimpleOp.cpp
 *  \brief  Source code of class StatsCalcFitnessSimpleOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <vector>

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>
#endif

using namespace std;
using namespace Beagle;
using namespace Beagle::EC;


namespace
{

/*!
 *  \brief Checks that every individual of a deme has a simple fitness.
 *  \param inDeme Deme whose fitnesses are checked.
 *  \throw Beagle::RunTimeException If a fitness is NULL or not a
 *    Beagle::EC::FitnessSimple.
 */
void checkSimpleFitnesses(const Deme& inDeme)
{
	for(unsigned int i = 0; i < inDeme.size(); ++i) {
		const Fitness::Handle& lFitness = inDeme[i]->getFitness();
		if((lFitness == NULL) || (dynamic_cast<const FitnessSimple*>(lFitness.getPointer()) == NULL)) {
			throw Beagle_RunTimeExceptionM(std::string("StatsCalcFitnessSimpleOp needs fitnesses of type ") +
			                               "FitnessSimple or a subclass, but the " + uint2ordinal(i + 1) +
			                               " individual has " +
			                               ((lFitness == NULL) ? std::string("no fitness") : ("a fitness of type " + lFitness->getType())) +
			                               ".");
		}
	}
}

} // namespace


/*!
 *  \brief Constructs the statistics operator for simple fitnesses.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
StatsCalcFitnessSimpleOp::StatsCalcFitnessSimpleOp(std::string inName) :
	Beagle::EC::StatsCalculateOp(inName)
{ }


/*!
 *  \brief Computes the `fitness` measure and the evaluation counts of a deme.
 *  \param outStats Statistics written: named `deme<i>` after the deme index, with
 *    the generation, the deme size, the items `processed` and `total-processed`,
 *    and the measure `fitness`.
 *  \param ioDeme Deme whose fitness values are measured; every fitness must be a
 *    non-NULL Beagle::EC::FitnessSimple.
 *  \param ioContext Context of the evolution; its deme index, generation and deme
 *    evaluation counts are read.
 *  \throw Beagle::RunTimeException If a fitness is NULL or not a
 *    Beagle::EC::FitnessSimple.
 *
 *  See the class description for the formulas and the edge cases.
 */
void StatsCalcFitnessSimpleOp::calculateStatsDeme(Stats&   outStats,
                                                  Deme&    ioDeme,
                                                  Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	outStats.clear();
	outStats.clearItems();
	outStats.addItem("processed", ioContext.getProcessedDeme());
	outStats.addItem("total-processed", ioContext.getTotalProcessedDeme());

	if(ioDeme.size() == 0) {
		outStats.setGenerationValues(string("deme") + uint2str(ioContext.getDemeIndex()),
		                             ioContext.getGeneration(), 0, true);
		outStats.resize(1);
		outStats.back().mID = "fitness";
		outStats.back().mAvg = 0.0;
		outStats.back().mStd = 0.0;
		outStats.back().mMax = 0.0;
		outStats.back().mMin = 0.0;
		return;
	}

	checkSimpleFitnesses(ioDeme);
	const FitnessSimple::Handle lFirstIndivFitness =
		castHandleT<FitnessSimple>(ioDeme[0]->getFitness());

	if(ioDeme.size() == 1) {
		outStats.setGenerationValues(string("deme") + uint2str(ioContext.getDemeIndex()),
		                             ioContext.getGeneration(), 1, true);
		outStats.resize(1);
		outStats.back().mID = "fitness";
		outStats.back().mAvg = lFirstIndivFitness->getValue();
		outStats.back().mStd = 0.0;
		outStats.back().mMax = lFirstIndivFitness->getValue();
		outStats.back().mMin = lFirstIndivFitness->getValue();
		return;
	}

	double lSum = (double)lFirstIndivFitness->getValue();
	double lPow2Sum = pow2Of<double>((double)lFirstIndivFitness->getValue());
	double lMax = lFirstIndivFitness->getValue();
	double lMin = lFirstIndivFitness->getValue();

#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
	// The individuals after the first are summed in the static blocks of a team of
	// omp_get_max_threads() threads, one block after the other in the calling
	// thread, and the partial sums are added in block order: the sums of the
	// parallel region of 4.0.0, bit for bit, without starting the threads (a
	// reduction added them in the order the threads finished, which changed the
	// last digits between runs). The maximum and minimum do not depend on the order.
	const int           lSize = ioDeme.size();
	const int           lTeam = int(ParallelLoop::getImplicitTeamSize());
	std::vector<double> lThreadSums(lTeam, 0.0);
	std::vector<double> lThreadPow2Sums(lTeam, 0.0);
	for(int t = 0; t < lTeam; ++t) {
		int lBegin = 0;
		int lEnd = 0;
		ParallelLoop::getStaticBlock(lSize - 1, lTeam, t, lBegin, lEnd);
		double lSumThread = 0.0;
		double lPow2SumThread = 0.0;
		for(int i = lBegin + 1; i < lEnd + 1; ++i) {
			const double lIndFitnessValue =
				castHandleT<FitnessSimple>(ioDeme[i]->getFitness())->getValue();
			lSumThread += lIndFitnessValue;
			lPow2SumThread += pow2Of<double>(lIndFitnessValue);
			lMax = maxOf<double>(lMax, lIndFitnessValue);
			lMin = minOf<double>(lMin, lIndFitnessValue);
		}
		lThreadSums[t] = lSumThread;
		lThreadPow2Sums[t] = lPow2SumThread;
	}
	for(unsigned int t = 0; t < lThreadSums.size(); ++t) {
		lSum += lThreadSums[t];
		lPow2Sum += lThreadPow2Sums[t];
	}
#else
	for(unsigned int i = 1; i < ioDeme.size(); i++) {
		const FitnessSimple::Handle lIndivFitness =
			castHandleT<FitnessSimple>(ioDeme[i]->getFitness());
		lSum += (double)lIndivFitness->getValue();
		lPow2Sum += pow2Of<double>((double)lIndivFitness->getValue());
		lMax = maxOf<double>(lMax, (double)lIndivFitness->getValue());
		lMin = minOf<double>(lMin, (double)lIndivFitness->getValue());
	}
#endif
	double lAverage = lSum / ioDeme.size();
	double lStdError = (lPow2Sum - (pow2Of<double>(lSum) / ioDeme.size())) / (ioDeme.size() - 1);
	// Rounding can make the one-pass variance slightly negative.
	lStdError = sqrt(std::max(lStdError, 0.0));

	outStats.setGenerationValues(string("deme") + uint2str(ioContext.getDemeIndex()),
	                             ioContext.getGeneration(),
	                             ioDeme.size(),
	                             true);
	outStats.resize(1);
	outStats.back().mID = "fitness";
	outStats.back().mAvg = lAverage;
	outStats.back().mStd = lStdError;
	outStats.back().mMax = lMax;
	outStats.back().mMin = lMin;
	Beagle_StackTraceEndM();
}
