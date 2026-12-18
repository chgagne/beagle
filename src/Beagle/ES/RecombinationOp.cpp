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
 *  \file   Beagle/ES/RecombinationOp.cpp
 *  \brief  Source code of class ES::RecombinationOp.
 *  \author Christian Gagne
 */

#include "Beagle/ES.hpp"

#include <cfloat>
#include <cmath>
#include <float.h>
#include <algorithm>
#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs an intermediate recombination operator.
 *  \param inRecombPbName Register key of the recombination probability; it can
 *    also be set by the XML attribute `recombpb`.
 *  \param inNumberRecombName Register key of the number of parents; it can also
 *    be set by the XML attribute `nbrindrecomb`.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
Beagle::ES::RecombinationOp::RecombinationOp(std::string inRecombPbName,
                                             std::string inNumberRecombName,
                                             std::string inName) :
	EC::RecombinationOp(inRecombPbName, inNumberRecombName, inName)
{ }


/*!
 *  \brief Makes one child whose components are the means of the parents'.
 *  \param inIndivPool Parents; their genotypes must be
 *    Beagle::FltVec::FloatVector. They are not modified.
 *  \param ioContext Evolutionary context; its factory makes the child.
 *  \return The new child, as described in the class description.
 */
Individual::Handle Beagle::ES::RecombinationOp::recombine(Individual::Bag& inIndivPool,
                                                          Context&         ioContext)
{
	Beagle_StackTraceBeginM();

	// Recombine parents to generate new individual.
	const Factory&            lFactory = ioContext.getSystem().getFactory();
	Individual::Alloc::Handle lIndivAlloc =
		castHandleT<Individual::Alloc>(lFactory.getConceptAllocator("Individual"));
	Genotype::Alloc::Handle lGenotypeAlloc =
		castHandleT<Genotype::Alloc>(lFactory.getConceptAllocator("Genotype"));
	Individual::Handle                     lChildIndiv = castHandleT<Individual>(lIndivAlloc->allocate());
	std::vector<std::vector<unsigned int>> lCountGenoSum;
	for(unsigned int i = 0; i < inIndivPool.size(); ++i) {
		const unsigned int lPoolISize = inIndivPool[i]->size();
		const unsigned int lChildSize = lChildIndiv->size();
		if(lPoolISize > lChildSize) {
			lCountGenoSum.resize(lPoolISize);
			lChildIndiv->resize(lPoolISize);
			for(unsigned int j = lChildSize; j < lPoolISize; ++j) {
				(*lChildIndiv)[j] = castHandleT<Genotype>(lGenotypeAlloc->allocate());
			}
		}
		for(unsigned int j = 0; j < lPoolISize; ++j) {
			FltVec::FloatVector::Handle lChildGenoJ = castHandleT<FltVec::FloatVector>((*lChildIndiv)[j]);
			FltVec::FloatVector::Handle lPoolIGenoJ = castHandleT<FltVec::FloatVector>((*inIndivPool[i])[j]);
			const unsigned int          lPoolIGenoJSize = lPoolIGenoJ->size();
			if(lPoolIGenoJSize > lChildGenoJ->size()) {
				lChildGenoJ->resize(lPoolIGenoJSize, 0.0);
				lCountGenoSum[j].resize(lPoolIGenoJSize, 0);
			}
			for(unsigned int k = 0; k < lPoolIGenoJSize; ++k) {
				(*lChildGenoJ)[k] += (*lPoolIGenoJ)[k];
				++lCountGenoSum[j][k];
			}
		}
	}
	for(unsigned int i = 0; i < lChildIndiv->size(); ++i) {
		FltVec::FloatVector::Handle lChildGenoI = castHandleT<FltVec::FloatVector>((*lChildIndiv)[i]);
		for(unsigned int j = 0; j < lChildGenoI->size(); ++j) {
			(*lChildGenoI)[j] /= double(lCountGenoSum[i][j]);
		}
	}

	Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lChildIndiv);

	return lChildIndiv;
	Beagle_StackTraceEndM();
}
