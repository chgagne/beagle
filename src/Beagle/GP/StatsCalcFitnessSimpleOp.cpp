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
 *  \file   Beagle/GP/StatsCalcFitnessSimpleOp.cpp
 *  \brief  Source code of class GP::StatsCalcFitnessSimpleOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

using namespace Beagle;


/*!
 *  \brief Constructs the GP statistics operator.
 *  \param inName Name of the operator.
 */
GP::StatsCalcFitnessSimpleOp::StatsCalcFitnessSimpleOp(std::string inName) :
	Beagle::EC::StatsCalcFitnessSimpleOp(inName)
{ }


/*!
 *  \brief Computes the `fitness`, `treedepth` and `treesize` measures of a GP deme.
 *  \param outStats Statistics to fill; their measures and items are cleared first.
 *  \param ioDeme Deme of Beagle::GP::Individual; it is not modified.
 *  \param ioContext Context of the evolution; gives the deme index, the generation and
 *    the evaluation counts.
 *
 *  See the class description for the measures and the formulas. The statistics
 *  are named `deme` followed by the deme index, with the deme's size as population.
 */
void GP::StatsCalcFitnessSimpleOp::calculateStatsDeme(Beagle::Stats&   outStats,
                                                      Beagle::Deme&    ioDeme,
                                                      Beagle::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	outStats.clear();
	outStats.clearItems();
	outStats.addItem("processed", ioContext.getProcessedDeme());
	outStats.addItem("total-processed", ioContext.getTotalProcessedDeme());

	if(ioDeme.size() == 0) {
		outStats.setGenerationValues(std::string("deme") + uint2str(ioContext.getDemeIndex()),
		                             ioContext.getGeneration(), 0, true);
		outStats.resize(3);
		outStats[0].mID = "fitness";
		outStats[0].mAvg = 0.0;
		outStats[0].mStd = 0.0;
		outStats[0].mMax = 0.0;
		outStats[0].mMin = 0.0;

		outStats[1].mID = "treedepth";
		outStats[1].mAvg = 0.0;
		outStats[1].mStd = 0.0;
		outStats[1].mMax = 0.0;
		outStats[1].mMin = 0.0;

		outStats[2].mID = "treesize";
		outStats[2].mAvg = 0.0;
		outStats[2].mStd = 0.0;
		outStats[2].mMax = 0.0;
		outStats[2].mMin = 0.0;
		return;
	}

	const GP::Individual::Handle lFirstIndiv =
		castHandleT<GP::Individual>(ioDeme[0]);
	const EC::FitnessSimple::Handle lFirstIndivFitness =
		castHandleT<EC::FitnessSimple>(lFirstIndiv->getFitness());

	if(ioDeme.size() == 1) {
		outStats.setGenerationValues(std::string("deme") + uint2str(ioContext.getDemeIndex()),
		                             ioContext.getGeneration(), 1, true);
		outStats.resize(3);
		outStats[0].mID = "fitness";
		outStats[0].mAvg = lFirstIndivFitness->getValue();
		outStats[0].mStd = 0.0;
		outStats[0].mMax = lFirstIndivFitness->getValue();
		outStats[0].mMin = lFirstIndivFitness->getValue();

		outStats[1].mID = "treedepth";
		outStats[1].mAvg = lFirstIndiv->getMaxTreeDepth();
		outStats[1].mStd = 0.0;
		outStats[1].mMax = outStats[1].mAvg;
		outStats[1].mMin = outStats[1].mAvg;

		outStats[2].mID = "treesize";
		outStats[2].mAvg = lFirstIndiv->getTotalNodes();
		outStats[2].mStd = 0.0;
		outStats[2].mMax = outStats[2].mAvg;
		outStats[2].mMin = outStats[2].mAvg;
		return;
	}

	double lSum = (double)lFirstIndivFitness->getValue();
	double lPow2Sum = pow2Of<double>((double)lFirstIndivFitness->getValue());
	double lMax = lFirstIndivFitness->getValue();
	double lMin = lFirstIndivFitness->getValue();

	unsigned int lMaxDepth = lFirstIndiv->getMaxTreeDepth();
	unsigned int lMinDepth = lMaxDepth;
	double       lSumDepth = (double)lMaxDepth;
	double       lPow2SumDepth = pow2Of<double>(lSumDepth);
	unsigned int lMaxSize = lFirstIndiv->getTotalNodes();
	unsigned int lMinSize = lMaxSize;
	double       lSumSize = (double)lMaxSize;
	double       lPow2SumSize = pow2Of<double>(lSumSize);

	for(unsigned int i = 1; i < ioDeme.size(); i++) {

		const GP::Individual::Handle lIndiv =
			castHandleT<GP::Individual>(ioDeme[i]);
		const EC::FitnessSimple::Handle lIndivFitness =
			castHandleT<EC::FitnessSimple>(lIndiv->getFitness());

		lSum += (double)lIndivFitness->getValue();
		lPow2Sum += pow2Of<double>((double)lIndivFitness->getValue());
		lMax = maxOf<double>(lMax, (double)lIndivFitness->getValue());
		lMin = minOf<double>(lMin, (double)lIndivFitness->getValue());

		unsigned int lTmpDepth = lIndiv->getMaxTreeDepth();
		lSumDepth += (double)lTmpDepth;
		lPow2SumDepth += pow2Of<double>((double)lTmpDepth);
		lMaxDepth = maxOf(lMaxDepth, lTmpDepth);
		lMinDepth = minOf(lMinDepth, lTmpDepth);

		unsigned int lTmpSize = lIndiv->getTotalNodes();
		lSumSize += (double)lTmpSize;
		lPow2SumSize += pow2Of<double>((double)lTmpSize);
		lMaxSize = maxOf(lMaxSize, lTmpSize);
		lMinSize = minOf(lMinSize, lTmpSize);
	}

	double lAverage = lSum / ioDeme.size();
	double lStdError = (lPow2Sum - (pow2Of<double>(lSum) / ioDeme.size())) / (ioDeme.size() - 1);
	// Rounding can make the one-pass variances slightly negative.
	lStdError = sqrt(std::max(lStdError, 0.0));

	float lDepthAverage = (float)(lSumDepth / ioDeme.size());
	float lDepthStdError =
		(float)(lPow2SumDepth - (pow2Of<double>(lSumDepth) / ioDeme.size())) / (ioDeme.size() - 1);
	lDepthStdError = sqrt(std::max(lDepthStdError, 0.0f));

	float lSizeAverage = (float)(lSumSize / ioDeme.size());
	float lSizeStdError =
		(float)(lPow2SumSize - (pow2Of<double>(lSumSize) / ioDeme.size())) / (ioDeme.size() - 1);
	lSizeStdError = sqrt(std::max(lSizeStdError, 0.0f));

	outStats.setGenerationValues(std::string("deme") + uint2str(ioContext.getDemeIndex()),
	                             ioContext.getGeneration(),
	                             ioDeme.size(),
	                             true);
	outStats.resize(3);
	outStats[0].mID = "fitness";
	outStats[0].mAvg = lAverage;
	outStats[0].mStd = lStdError;
	outStats[0].mMax = lMax;
	outStats[0].mMin = lMin;

	outStats[1].mID = "treedepth";
	outStats[1].mAvg = lDepthAverage;
	outStats[1].mStd = lDepthStdError;
	outStats[1].mMax = (float)lMaxDepth;
	outStats[1].mMin = (float)lMinDepth;

	outStats[2].mID = "treesize";
	outStats[2].mAvg = lSizeAverage;
	outStats[2].mStd = lSizeStdError;
	outStats[2].mMax = (float)lMaxSize;
	outStats[2].mMin = (float)lMinSize;
	Beagle_StackTraceEndM();
}
