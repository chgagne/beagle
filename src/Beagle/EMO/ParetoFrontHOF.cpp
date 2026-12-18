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
 *  \file   Beagle/EMO/ParetoFrontHOF.cpp
 *  \brief  Source code of class ParetoFrontHOF.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EMO.hpp"

#include <algorithm>

using namespace std;
using namespace Beagle;


/*!
 *  \brief Constructs a Pareto-front hall-of-fame.
 *  \param inN Initial number of entries, copies of \p inModel (default 0).
 *  \param inModel Entry used to fill the initial entries.
 */
EMO::ParetoFrontHOF::ParetoFrontHOF(unsigned int inN, const HallOfFame::Entry& inModel) :
	HallOfFame(inN, inModel)
{ }


/*!
 *  \brief Returns the type name of the hall-of-fame.
 *  \return `ParetoFrontHOF`, the value of the XML attribute `type`.
 */
const std::string& EMO::ParetoFrontHOF::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("ParetoFrontHOF");
	return lType;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Offers every individual of a deme to the Pareto front.
 *  \param inSizeHOF 0 empties the hall-of-fame; any other value is ignored.
 *  \param inDeme Deme whose individuals are offered, in order; not modified.
 *  \param ioContext Evolutionary context; gives the generation and deme index of
 *    the new entries, and the factory that allocates the copies.
 *  \return True if an entry was added or removed, false if the front is
 *    unchanged.
 *  \throw Beagle::RunTimeException If the factory has no allocator for the type
 *    of an individual to add.
 *
 *  Applies the update of the class description to each individual in turn, so
 *  that an individual of the deme can remove one added earlier in the same call.
 */
bool EMO::ParetoFrontHOF::updateWithDeme(unsigned int inSizeHOF, const Deme& inDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	if(inSizeHOF == 0) {
		if(mEntries.empty()) return false;
		mEntries.clear();
		return true;
	}

	unsigned int lIndividualsAdded = 0;
	unsigned int lIndividualsRemoved = 0;

	for(unsigned int i = 0; i < inDeme.size(); ++i) {
		bool            lIsDominated = false;
		Fitness::Handle lIndivFitness = inDeme[i]->getFitness();
		for(unsigned int j = 0; j < mEntries.size(); ++j) {
			Fitness::Handle lEntryFitness = mEntries[j].mIndividual->getFitness();
			if(lIndivFitness->isDominated(*lEntryFitness)) {
				lIsDominated = true;
				break;
			} else if(lEntryFitness->isDominated(*lIndivFitness)) {
				Beagle_LogDebugM(ioContext.getSystem().getLogger(), *mEntries[j].mIndividual);
				mEntries.erase(mEntries.begin() + j);
				--j;
				++lIndividualsRemoved;
			}
		}

		if(lIsDominated == false) {
			// Test if the individual is unique, and if so add it to the Pareto front.
			bool lIsIdentical = false;
			for(unsigned int k = 0; k < mEntries.size(); ++k) {
				if(inDeme[i]->isIdentical(*mEntries[k].mIndividual)) {
					lIsIdentical = true;
					break;
				}
			}
			if(lIsIdentical == false) {
				const Factory&            lFactory = ioContext.getSystem().getFactory();
				const std::string&        lIndividualType = inDeme[i]->getType();
				Individual::Alloc::Handle lIndividualAlloc =
					castHandleT<Individual::Alloc>(lFactory.getAllocator(lIndividualType));
				if(lIndividualAlloc == NULL) {
					std::ostringstream lOSS;
					lOSS << "Type '" << lIndividualType << "' associated to individual to add to hall-of-fame ";
					lOSS << "is not valid!";
					throw Beagle_RunTimeExceptionM(lOSS.str());
				}
				Individual::Handle lIndivCopy = castHandleT<Individual>(lIndividualAlloc->allocate());
				lIndivCopy->copy(*inDeme[i], ioContext.getSystem());
				HallOfFame::Entry lEntry(lIndivCopy, ioContext.getGeneration(), ioContext.getDemeIndex());
				mEntries.push_back(lEntry);
				Beagle_LogDebugM(ioContext.getSystem().getLogger(), *inDeme[i]);
				++lIndividualsAdded;
			}
		}
	}

	if(lIndividualsAdded != 0) {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"There are " << lIndividualsAdded << " individuals added to the Pareto front");
	}

	if(lIndividualsRemoved != 0) {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			"There are " << lIndividualsRemoved << " individuals removed from the Pareto front");
	}

	// Return if Pareto front has changed.
	return (lIndividualsAdded != 0) || (lIndividualsRemoved != 0);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Offers one individual to the Pareto front.
 *  \param inSizeHOF 0 empties the hall-of-fame; any other value is ignored.
 *  \param inIndividual Individual offered; not modified.
 *  \param ioContext Evolutionary context; gives the generation and deme index of
 *    the new entry, and the factory that allocates the copy.
 *  \return True if an entry was added or removed, false if the front is
 *    unchanged.
 *  \throw Beagle::RunTimeException If the factory has no allocator for the type
 *    of the individual.
 */
bool EMO::ParetoFrontHOF::updateWithIndividual(unsigned int      inSizeHOF,
                                               const Individual& inIndividual,
                                               Context&          ioContext)
{
	Beagle_StackTraceBeginM();

	if(inSizeHOF == 0) {
		if(mEntries.empty()) return false;
		mEntries.clear();
		return true;
	}

	bool            lParetoFrontModified = false;
	bool            lIsDominated = false;
	Fitness::Handle lIndivFitness = inIndividual.getFitness();
	for(unsigned int i = 0; i < mEntries.size(); ++i) {
		Fitness::Handle lEntryFitness = mEntries[i].mIndividual->getFitness();
		if(lIndivFitness->isDominated(*lEntryFitness)) {
			lIsDominated = true;
			break;
		} else if(lEntryFitness->isDominated(*lIndivFitness)) {
			Beagle_LogDebugM(ioContext.getSystem().getLogger(), *mEntries[i].mIndividual);
			mEntries.erase(mEntries.begin() + i);
			--i;
			lParetoFrontModified = true;
		}
	}
	if(lIsDominated == false) {
		// Test if the individual is unique, and if so add it to the Pareto front.
		bool lIsIdentical = false;
		for(unsigned int j = 0; j < mEntries.size(); ++j) {
			if(inIndividual.isIdentical(*mEntries[j].mIndividual)) {
				lIsIdentical = true;
				break;
			}
		}
		if(lIsIdentical == false) {
			const Factory&            lFactory = ioContext.getSystem().getFactory();
			const std::string&        lIndividualType = inIndividual.getType();
			Individual::Alloc::Handle lIndividualAlloc =
				castHandleT<Individual::Alloc>(lFactory.getAllocator(lIndividualType));
			if(lIndividualAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "Type '" << lIndividualType << "' associated to individual to add to hall-of-fame ";
				lOSS << "is not valid!";
				throw Beagle_RunTimeExceptionM(lOSS.str());
			}
			Individual::Handle lIndivCopy = castHandleT<Individual>(lIndividualAlloc->allocate());
			lIndivCopy->copy(inIndividual, ioContext.getSystem());
			HallOfFame::Entry lEntry(lIndivCopy, ioContext.getGeneration(), ioContext.getDemeIndex());
			mEntries.push_back(lEntry);
			Beagle_LogDebugM(ioContext.getSystem().getLogger(), inIndividual);
			lParetoFrontModified = true;
		}
	}

	// Return if Pareto front has been modified.
	return lParetoFrontModified;

	Beagle_StackTraceEndM();
}
