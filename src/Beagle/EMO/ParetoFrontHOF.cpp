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
#include <cstring>
#include <sstream>
#include <typeinfo>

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


namespace
{

/*!
 *  \brief Kind of a fitness for the inline dominance test: 1 for an exact
 *    FitnessMultiObj (maximized), 2 for an exact FitnessMultiObjMin, 0 otherwise.
 */
inline int multiObjKind(const Fitness* inFitness)
{
	if(inFitness == NULL) return 0;
	const std::type_info& lType = typeid(*inFitness);
	if(lType == typeid(EMO::FitnessMultiObj)) return 1;
	if(lType == typeid(EMO::FitnessMultiObjMin)) return 2;
	return 0;
}

/*!
 *  \brief Same test as FitnessMultiObj::isDominated() (\p inKind 1) or
 *    FitnessMultiObjMin::isDominated() (\p inKind 2) on two valid fitnesses of
 *    \p inSize objectives: is \p inA dominated by \p inB?
 *
 *  The comparisons are the same, in the same order, so NaN objectives give the
 *  same answer.
 */
inline bool isDominatedInline(const double* inA, const double* inB, unsigned int inSize, int inKind)
{
	bool lNotEqual = false;
	if(inKind == 1) {
		for(unsigned int i = 0; i < inSize; ++i) {
			if(inA[i] > inB[i])
				return false;
			else if(inA[i] < inB[i])
				lNotEqual = true;
		}
	} else {
		for(unsigned int i = 0; i < inSize; ++i) {
			if(inA[i] < inB[i])
				return false;
			else if(inA[i] > inB[i])
				lNotEqual = true;
		}
	}
	return lNotEqual;
}

} // namespace


/*!
 *  \brief Brings the objective mirror in step with the entries, for fitnesses of
 *    kind \p inKind with \p inSize objectives.
 *  \param inKind 1 for exact Beagle::EMO::FitnessMultiObj fitnesses, 2 for exact
 *    Beagle::EMO::FitnessMultiObjMin.
 *  \param inSize Number of objectives.
 *  \return False if an entry's fitness is not of that exact type, is invalid, or
 *    has another number of objectives: the caller then takes the virtual path.
 *  \throw Beagle::RunTimeException In Debug builds, if an entry was modified in
 *    place since the mirror was built (see the class description).
 *
 *  The mirror is in step when it was built for the same kind and size and holds
 *  the entries' individuals, in order (#mMirrorKeys, compared by address; the
 *  handles keep the recorded individuals alive, so that a new individual never
 *  has the address of a recorded one). It is rebuilt from the entries otherwise.
 */
bool EMO::ParetoFrontHOF::syncMirror(int inKind, unsigned int inSize)
{
	bool lInStep = (mMirrorKind == inKind) && (mMirrorSize == inSize) && (mMirrorKeys.size() == mEntries.size());
	for(std::size_t j = 0; lInStep && (j < mEntries.size()); ++j) {
		if(mMirrorKeys[j].getPointer() != mEntries[j].mIndividual.getPointer()) lInStep = false;
	}
	if(lInStep) {
#ifndef BEAGLE_NDEBUG
		// The rule of the class description: an entry's individual is not modified in place.
		for(std::size_t j = 0; j < mEntries.size(); ++j) {
			const Fitness* lFitness = mEntries[j].mIndividual->getFitnessPointer();
			bool           lSame = (multiObjKind(lFitness) == inKind);
			if(lSame) {
				const FitnessMultiObj& lMO = static_cast<const FitnessMultiObj&>(*lFitness);
				lSame = lMO.isValid() && (lMO.size() == inSize) &&
					(std::memcmp(lMO.data(), mMirrorObjectives.data() + (j * inSize), inSize * sizeof(double)) == 0);
			}
			if(!lSame) {
				std::ostringstream lOSS;
				lOSS << "The fitness of entry " << j << " of a ParetoFrontHOF was changed in place since the ";
				lOSS << "last update. Give the entry a new individual instead (see EMO::ParetoFrontHOF).";
				throw Beagle_RunTimeExceptionM(lOSS.str());
			}
		}
#endif // BEAGLE_NDEBUG
		return true;
	}
	mMirrorKind = 0;
	mMirrorKeys.clear();
	mMirrorObjectives.clear();
	mMirrorObjectives.reserve(mEntries.size() * inSize);
	for(std::size_t j = 0; j < mEntries.size(); ++j) {
		const Individual* lIndiv = mEntries[j].mIndividual.getPointer();
		const Fitness*    lFitness = (lIndiv == NULL) ? NULL : lIndiv->getFitnessPointer();
		if(multiObjKind(lFitness) != inKind) return false;
		const FitnessMultiObj& lMO = static_cast<const FitnessMultiObj&>(*lFitness);
		if(!lMO.isValid() || (lMO.size() != inSize)) return false;
		mMirrorKeys.push_back(mEntries[j].mIndividual);
		mMirrorObjectives.insert(mMirrorObjectives.end(), lMO.begin(), lMO.end());
	}
	mMirrorKind = inKind;
	mMirrorSize = inSize;
	return true;
}


/*!
 *  \brief Empties the mirror and releases the individuals it holds.
 *
 *  Called when an update with a size of 0 empties the hall-of-fame, so that the
 *  handles of #mMirrorKeys do not keep the removed individuals alive. Entries
 *  erased by an inline offer have their keys erased with them. After
 *  HallOfFame::clear() (not virtual), readWithContext() or copy(), the old
 *  individuals are released at the next update, when the mirror is rebuilt.
 */
void EMO::ParetoFrontHOF::releaseMirror()
{
	mMirrorKind = 0;
	mMirrorSize = 0;
	std::vector<Individual::Handle>().swap(mMirrorKeys);
	std::vector<double>().swap(mMirrorObjectives);
}


/*!
 *  \brief Offers one individual to the front on the inline path.
 *  \param inIndividual Individual offered.
 *  \param ioContext Evolutionary context.
 *  \param ioAdded Incremented when the individual is added.
 *  \param ioRemoved Incremented by the number of entries removed.
 *  \return False, with nothing changed, if the inline path does not apply: the
 *    caller then takes the virtual path.
 *  \throw Beagle::RunTimeException If the factory has no allocator for the type
 *    of the individual to add.
 *
 *  Applies when the offered fitness is a valid exact
 *  Beagle::EMO::FitnessMultiObj or Beagle::EMO::FitnessMultiObjMin and
 *  syncMirror() succeeds. The decisions, the order of the erasures and the logs
 *  are those of the virtual path; the mirror is kept in step with the entries.
 */
bool EMO::ParetoFrontHOF::offerInline(const Individual& inIndividual,
                                      Context&          ioContext,
                                      unsigned int&     ioAdded,
                                      unsigned int&     ioRemoved)
{
	const Fitness* lIndivFitness = inIndividual.getFitnessPointer();
	const int      lKind = multiObjKind(lIndivFitness);
	if(lKind == 0) return false;
	const FitnessMultiObj& lFit = static_cast<const FitnessMultiObj&>(*lIndivFitness);
	if(!lFit.isValid()) return false;
	const unsigned int lM = lFit.size();
	if(!syncMirror(lKind, lM)) return false;

	const double* lA = lFit.data();
	bool          lIsDominated = false;
	for(std::size_t j = 0; j < mEntries.size(); ++j) {
		const double* lB = mMirrorObjectives.data() + (j * lM);
		if(isDominatedInline(lA, lB, lM, lKind)) {
			lIsDominated = true;
			break;
		} else if(isDominatedInline(lB, lA, lM, lKind)) {
			Beagle_LogDebugM(ioContext.getSystem().getLogger(), *mEntries[j].mIndividual);
			mEntries.erase(mEntries.begin() + j);
			mMirrorKeys.erase(mMirrorKeys.begin() + j);
			mMirrorObjectives.erase(mMirrorObjectives.begin() + (j * lM), mMirrorObjectives.begin() + ((j + 1) * lM));
			--j;
			++ioRemoved;
		}
	}
	if(lIsDominated) return true;

	// Individual::isIdentical() starts with the fitnesses' isEqual(), false unless
	// every objective compares equal: for an individual of the exact type
	// Beagle::Individual, only those entries need the genotype comparison. A
	// subclass may override isIdentical() or isEqual(), so it is compared with
	// every entry, as on the virtual path.
	const bool lFilter = (typeid(inIndividual) == typeid(Individual));
	for(std::size_t k = 0; k < mEntries.size(); ++k) {
		if(lFilter) {
			const double* lB = mMirrorObjectives.data() + (k * lM);
			bool          lEqual = true;
			for(unsigned int i = 0; lEqual && (i < lM); ++i) lEqual = (lA[i] == lB[i]);
			if(!lEqual) continue;
		}
		if(inIndividual.isIdentical(*mEntries[k].mIndividual)) return true;
	}

	const Factory&            lFactory = ioContext.getSystem().getFactory();
	const std::string&        lIndividualType = inIndividual.getType();
	Individual::Alloc::Handle lIndividualAlloc = castHandleT<Individual::Alloc>(lFactory.getAllocator(lIndividualType));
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
	// The copy has the offered objectives; a user copy() that gave it others
	// would be caught by the Debug check of syncMirror().
	mMirrorKeys.push_back(lIndivCopy);
	mMirrorObjectives.insert(mMirrorObjectives.end(), lA, lA + lM);
	Beagle_LogDebugM(ioContext.getSystem().getLogger(), inIndividual);
	++ioAdded;
	return true;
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
		releaseMirror();
		if(mEntries.empty()) return false;
		mEntries.clear();
		return true;
	}

	unsigned int lIndividualsAdded = 0;
	unsigned int lIndividualsRemoved = 0;

	for(unsigned int i = 0; i < inDeme.size(); ++i) {
		if(offerInline(*inDeme[i], ioContext, lIndividualsAdded, lIndividualsRemoved)) continue;
		bool           lIsDominated = false;
		const Fitness* lIndivFitness = inDeme[i]->getFitnessPointer();
		for(unsigned int j = 0; j < mEntries.size(); ++j) {
			const Fitness* lEntryFitness = mEntries[j].mIndividual->getFitnessPointer();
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
		releaseMirror();
		if(mEntries.empty()) return false;
		mEntries.clear();
		return true;
	}

	{
		unsigned int lAdded = 0, lRemoved = 0;
		if(offerInline(inIndividual, ioContext, lAdded, lRemoved)) return (lAdded != 0) || (lRemoved != 0);
	}
	bool           lParetoFrontModified = false;
	bool           lIsDominated = false;
	const Fitness* lIndivFitness = inIndividual.getFitnessPointer();
	for(unsigned int i = 0; i < mEntries.size(); ++i) {
		const Fitness* lEntryFitness = mEntries[i].mIndividual->getFitnessPointer();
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
