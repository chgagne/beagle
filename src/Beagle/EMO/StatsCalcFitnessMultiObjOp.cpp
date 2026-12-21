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
 *  \file   Beagle/EMO/StatsCalcFitnessMultiObjOp.cpp
 *  \brief  Source code of class StatsCalcFitnessMultiObjOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EMO.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <sstream>
#include <vector>

#ifdef BEAGLE_HAVE_OPENMP
#include <omp.h>
#endif

using namespace Beagle;


/*!
 *  \brief Constructs the statistics operator.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
EMO::StatsCalcFitnessMultiObjOp::StatsCalcFitnessMultiObjOp(std::string inName) :
	EC::StatsCalculateOp(inName)
{ }


/*!
 *  \brief Computes the statistics of each objective over a deme.
 *  \param outStats Statistics, cleared and refilled: the deme's identifier
 *    (`deme<index>`), generation and size, the items `processed` and
 *    `total-processed`, and one measure per objective.
 *  \param ioDeme Deme whose fitnesses are read; not modified.
 *  \param ioContext Evolutionary context; gives the deme index, the generation and
 *    the processed counts.
 *
 *  See the class description for the measures and the requirements on the
 *  fitnesses.
 */
void EMO::StatsCalcFitnessMultiObjOp::calculateStatsDeme(Stats&   outStats,
                                                         Deme&    ioDeme,
                                                         Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	outStats.clear();
	outStats.clearItems();
	outStats.addItem("processed", ioContext.getProcessedDeme());
	outStats.addItem("total-processed", ioContext.getTotalProcessedDeme());

	if(ioDeme.size() == 0) {
		outStats.clear();
		outStats.setGenerationValues(std::string("deme") + uint2str(ioContext.getDemeIndex()),
		                             ioContext.getGeneration(), 0, true);
		return;
	}

	outStats.clear();
	outStats.setGenerationValues(std::string("deme") + uint2str(ioContext.getDemeIndex()),
	                             ioContext.getGeneration(), ioDeme.size(), true);

	const unsigned int lNbObjectives = ioDeme[0]->getFitness()->getNumberOfObjectives();
	for(unsigned int j = 0; j < lNbObjectives; ++j) {
		const double lFirstIndObjJ = ioDeme[0]->getFitness()->getObjective(j);
		if(ioDeme.size() == 1) {
			outStats.push_back(Measure(std::string("objective") + uint2str(j),
			                           lFirstIndObjJ, 0.0, lFirstIndObjJ, lFirstIndObjJ));
		} else {
			double lSum = lFirstIndObjJ;
			double lPow2Sum = pow2Of<double>(lFirstIndObjJ);
			double lMax = lFirstIndObjJ;
			double lMin = lFirstIndObjJ;
#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
			// The individuals after the first are summed in the static blocks of a
			// team of omp_get_max_threads() threads, one block after the other in the
			// calling thread, and the partial sums are added in block order: the sums
			// of the parallel region of 4.0.0, bit for bit, without starting the
			// threads (a reduction added them in the order the threads finished,
			// which changed the last digits between runs). An exception (an invalid
			// fitness, or a failed assertion in a Debug build) leaves at the lowest
			// index, the one the parallel region reported.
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
					Beagle_AssertM(lNbObjectives == ioDeme[i]->getFitness()->getNumberOfObjectives());
					const double lIndivObjJ = ioDeme[i]->getFitness()->getObjective(j);
					lSumThread += lIndivObjJ;
					lPow2SumThread += pow2Of<double>(lIndivObjJ);
					lMax = maxOf<double>(lMax, lIndivObjJ);
					lMin = minOf<double>(lMin, lIndivObjJ);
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
				Beagle_AssertM(lNbObjectives == ioDeme[i]->getFitness()->getNumberOfObjectives());
				const double lIndivObjJ = ioDeme[i]->getFitness()->getObjective(j);
				lSum += lIndivObjJ;
				lPow2Sum += pow2Of<double>(lIndivObjJ);
				lMax = maxOf<double>(lMax, lIndivObjJ);
				lMin = minOf<double>(lMin, lIndivObjJ);
			}
#endif
			double lAverage = lSum / ioDeme.size();
			double lStdError = (lPow2Sum - (pow2Of<double>(lSum) / ioDeme.size())) / (ioDeme.size() - 1);
			// Rounding can make the one-pass variance slightly negative.
			lStdError = sqrt(std::max(lStdError, 0.0));
			outStats.push_back(Measure(std::string("objective") + uint2str(j),
			                           lAverage, lStdError, lMax, lMin));
		}
	}
	Beagle_StackTraceEndM();
}
