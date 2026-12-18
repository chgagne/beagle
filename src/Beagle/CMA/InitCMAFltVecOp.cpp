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
 *  \file   Beagle/CMA/InitCMAFltVecOp.cpp
 *  \brief  Source code of class CMA::InitCMAFltVecOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/CMA.hpp"
#include "Beagle/FltVec.hpp"

#include <cmath>
#include <sstream>

using namespace std;
using namespace Beagle;


/*!
 *  \brief Constructs the CMA-ES initialization operator.
 *  \param inFloatVectorSize Size of the float vectors, passed to
 *    Beagle::FltVec::InitGaussianOp: the value of `fltvec.init.vectorsize` if
 *    this operator registers that key first and no package set its default.
 *  \param inReproProbaName Register key of the reproduction probability, passed to
 *    Beagle::EC::InitializationOp.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
CMA::InitCMAFltVecOp::InitCMAFltVecOp(unsigned int inFloatVectorSize,
                                      std::string  inReproProbaName,
                                      std::string  inName) :
	FltVec::InitGaussianOp(inFloatVectorSize, inReproProbaName, inName)
{ }


/*!
 *  \brief Replaces the deme by one individual, read from the seeds file or drawn.
 *  \param ioDeme Deme to initialize; its individuals are discarded.
 *  \param ioContext Evolutionary context; its individual index and handle are
 *    used during the initialization and restored afterwards.
 *
 *  Clears the deme and adds one individual allocated from the `Individual`
 *  concept. If `ec.init.seedsfile` is not empty, reads the first individual of
 *  that file into it (Beagle::EC::InitializationOp::readSeeds()); otherwise
 *  initializes it with initIndividual() (see the class description) and, if it
 *  has a fitness object, marks that fitness invalid and, when the system has a
 *  History component, records the individual as created by this operator.
 *  Unlike Beagle::EC::InitializationOp::operate(), an individual without a
 *  fitness object is not recorded in the History.
 */
void CMA::InitCMAFltVecOp::operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext)
{
	Beagle_StackTraceBeginM();

	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		string("Initializing the ") + uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		"Resizing the deme to one individual (CMA-ES initialization)");

	const Factory&            lFactory = ioContext.getSystem().getFactory();
	Individual::Alloc::Handle lIndividualAlloc =
		castHandleT<Individual::Alloc>(lFactory.getConceptAllocator("Individual"));
	ioDeme.clear();
	ioDeme.push_back(castHandleT<Individual>(lIndividualAlloc->allocate()));

	unsigned int lSeededIndividuals = 0;
	if(mSeedsFile->getWrappedValue().empty() == false) {
		Beagle_LogInfoM(
			ioContext.getSystem().getLogger(),
			string("Reading seeds file '") + mSeedsFile->getWrappedValue() +
				string("' to initialize the ") + uint2ordinal(ioContext.getDemeIndex() + 1) +
				string(" deme"));
		lSeededIndividuals = readSeeds(mSeedsFile->getWrappedValue(), ioDeme, ioContext);
		Beagle_LogDetailedM(
			ioContext.getSystem().getLogger(),
			uint2str(lSeededIndividuals) + string(" individuals read to seed the deme"));
	}

	History::Handle lHistory = castHandleT<History>(ioContext.getSystem().haveComponent("History"));

	Individual::Handle lOldIndividualHandle = ioContext.getIndividualHandle();
	unsigned int       lOldIndividualIndex = ioContext.getIndividualIndex();
	for(unsigned int i = lSeededIndividuals; i < ioDeme.size(); ++i) {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			string("Initializing the ") + uint2ordinal(i + 1) + " individual");
		ioContext.setIndividualHandle(ioDeme[i]);
		ioContext.setIndividualIndex(i);
		initIndividual(*ioDeme[i], ioContext);
		if(ioDeme[i]->getFitness() != NULL) {
			ioDeme[i]->getFitness()->setInvalid();
			if(lHistory != NULL) {
				lHistory->incrementHistoryVar(*ioDeme[i]);
				lHistory->trace(ioContext, std::vector<HistoryID>(), ioDeme[i], getName(), "initialization");
			}
		}
	}
	ioContext.setIndividualIndex(lOldIndividualIndex);
	ioContext.setIndividualHandle(lOldIndividualHandle);
	Beagle_StackTraceEndM();
}
