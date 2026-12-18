/*
 *  Traveling Salesman Problem (tsp):
 *  Indices integer vector GA example
 *
 *  Copyright (C) 2005-2026 by Christian Gagne
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle-Examples/tsp/TSPDistanceMap.cpp
 *  \brief  Implementation of the class TSPDistanceMap.
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "Beagle/EC.hpp"
#include "TSPDistanceMap.hpp"

#include <cmath>
#include <sstream>

using namespace Beagle;


/*!
 *  \brief Constructs an empty distance map, named `TSPDistanceMap`.
 *  \param inNumberOfTowns Number of towns, the default value of `tsp.map.size`.
 */
TSPDistanceMap::TSPDistanceMap(unsigned int inNumberOfTowns) :
	Component("TSPDistanceMap"),
	mNumberOfTowns(new UInt(inNumberOfTowns))
{ }


/*!
 *  \brief Draws a random map of `tsp.map.size` towns, unless the matrix already
 *    holds one.
 *  \param ioSystem Evolutionary system; its randomizer draws the map.
 *  \throw Beagle::RunTimeException If a matrix already read is not square, or
 *    not of `tsp.map.size` towns.
 *
 *  The draw is described in the class description.
 */
void TSPDistanceMap::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();

	// The distance map is already initialized (read from a file), don't touch it;
	// it must be square and of tsp.map.size towns, as the evaluation and the
	// vector size (TSPEvalOp::init()) take that number.
	if((mDistancesMatrix.eigen().rows() != 0) && (mDistancesMatrix.eigen().cols() != 0)) {
		if((mDistancesMatrix.eigen().rows() != mDistancesMatrix.eigen().cols()) ||
		   ((unsigned int)mDistancesMatrix.eigen().rows() != mNumberOfTowns->getWrappedValue())) {
			std::ostringstream lOSS;
			lOSS << "The TSP distance matrix read is " << mDistancesMatrix.eigen().rows() << " by ";
			lOSS << mDistancesMatrix.eigen().cols() << "; it must be square, of 'tsp.map.size' (";
			lOSS << mNumberOfTowns->getWrappedValue() << ") towns!";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
		return;
	}

	// Resize the distance map to the size given by parameter 'tsp.map.size'.
	mDistancesMatrix.eigen().setZero(mNumberOfTowns->getWrappedValue(),
	                                 mNumberOfTowns->getWrappedValue());

	// Generating randomly the TSP graph to solve.
	std::vector<std::pair<double, double>> lNodePosition(mNumberOfTowns->getWrappedValue());
	for(unsigned int i = 0; i < mNumberOfTowns->getWrappedValue(); ++i) {
		lNodePosition[i].first = ioSystem.getRandomizer().rollUniform(0.0, 10.0);
		lNodePosition[i].second = ioSystem.getRandomizer().rollUniform(0.0, 10.0);
	}

	// Computing distance (simply Euclidean distances) between the nodes.
	for(unsigned int i = 0; i < mNumberOfTowns->getWrappedValue(); ++i) {
		for(unsigned int j = (i + 1); j < mNumberOfTowns->getWrappedValue(); ++j) {
			double lDistance = ((lNodePosition[j].first - lNodePosition[i].first) *
			                    (lNodePosition[j].first - lNodePosition[i].first)) +
				((lNodePosition[j].second - lNodePosition[i].second) *
				 (lNodePosition[j].second - lNodePosition[i].second));
			lDistance = std::sqrt(lDistance);
			lDistance += ioSystem.getRandomizer().rollGaussian(0.0, 0.5);       // Add some noise
			if(lDistance < 0.0) lDistance = 0.0;                                 // A distance is never negative
			mDistancesMatrix.eigen()(i, j) = mDistancesMatrix.eigen()(j, i) = lDistance;
		}
	}

	// Set distance to self to 0.
	for(unsigned int i = 0; i < mNumberOfTowns->getWrappedValue(); ++i) {
		mDistancesMatrix.eigen()(i, i) = 0.;
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the distance matrix from the component's XML element.
 *  \param inIter Element named `TSPDistanceMap`.
 *  \param ioSystem Evolutionary system (not used).
 *  \throw Beagle::IOException If \p inIter is not a `TSPDistanceMap` element.
 *
 *  Reads the `TSPDistanceMatrix` child into the matrix (see the class
 *  description); other children are ignored, and without that child the matrix is
 *  left as it is.
 */
void TSPDistanceMap::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "TSPDistanceMap"))
		throw Beagle_IOExceptionNodeM(*inIter, "invalid node type or tag name!");
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild)
		if(lChild->getValue() == "TSPDistanceMatrix")
			mDistancesMatrix.read(lChild);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Registers `tsp.map.size`, with the constructor's number of towns as default.
 *  \param ioSystem Evolutionary system whose register receives the key.
 *
 *  From then on the component uses the register value, so the number of towns
 *  can be set in a configuration file or on the command line.
 */
void TSPDistanceMap::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Component::registerParams(ioSystem);
	const unsigned int    lNumberOfTowns = mNumberOfTowns->getWrappedValue();
	Register::Description lDescription(
		"Number of towns of TSP problem",
		"UInt",
		uint2str(lNumberOfTowns),
		std::string("Integer giving the number of town of the TSP problem, that is the number of ") +
			std::string("nodes in the graph in which the optimization is done."));
	mNumberOfTowns = castHandleT<UInt>(
		ioSystem.getRegister().insertEntry("tsp.map.size", new UInt(lNumberOfTowns), lDescription));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the distance matrix as a `TSPDistanceMatrix` element.
 *  \param ioStreamer XML streamer, inside the component's element.
 *  \param inIndent Not used: the matrix is written on one line.
 */
void TSPDistanceMap::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	mDistancesMatrix.writeElement(ioStreamer, "TSPDistanceMatrix");
	Beagle_StackTraceEndM();
}
