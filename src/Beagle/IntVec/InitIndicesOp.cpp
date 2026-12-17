/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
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
 *  \file   Beagle/IntVec/InitIndicesOp.cpp
 *  \brief  Source code of class IntVec::InitIndicesOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/IntVec.hpp"

#include <cmath>
#include <sstream>

using namespace std;
using namespace Beagle;


/*!
 *  \brief Constructs a permutation initialization operator.
 *  \param inIntVectorSize Size of the permutations, registered as the default of
 *    `intvec.init.vectorsize` unless a default was already set.
 *  \param inReproProbaName Register key of the reproduction probability.
 *  \param inName Name of the operator, used as its XML tag.
 */
IntVec::InitIndicesOp::InitIndicesOp(unsigned int inIntVectorSize,
                                     std::string  inReproProbaName,
                                     std::string  inName) :
	InitializationOp(inReproProbaName, inName),
	mIntVectorSize(new UInt(inIntVectorSize))
{ }


/*!
 *  \brief Registers the vector size and the parameters of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::EC::InitializationOp::registerParams(), then registers
 *  `intvec.init.vectorsize` (UInt, the constructor's value), or takes the
 *  existing entry or the default set by Beagle::Register::setEntryDefaultValue().
 */
void IntVec::InitIndicesOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	EC::InitializationOp::registerParams(ioSystem);
	Register::Description lDescription(
		"Initial integer vectors sizes",
		"UInt",
		mIntVectorSize->serialize(),
		"Integer vector size of initialized individuals.");
	mIntVectorSize = castHandleT<UInt>(
		ioSystem.getRegister().insertEntry("intvec.init.vectorsize", mIntVectorSize, lDescription));
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the genotypes of an individual by one random permutation of 0 to \e n - 1.
 *  \param outIndividual Individual to initialize; its genotypes are removed first.
 *  \param ioContext Evolutionary context; its system's factory, randomizer and
 *    logger are used.
 *  \throw Beagle::RunTimeException If `intvec.init.vectorsize` is 0 (Debug
 *    builds only).
 */
void IntVec::InitIndicesOp::initIndividual(Beagle::Individual& outIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
	if(mIntVectorSize->getWrappedValue() == 0) {
		string lMessage = "IntVec::InitIndicesOp::initIndividual: ";
		lMessage += "integer vector size parameter is zero; ";
		lMessage += "could not initialize the individuals!";
		throw Beagle_RunTimeExceptionM(lMessage);
	}
#endif // BEAGLE_NDEBUG
	const Factory&                       lFactory = ioContext.getSystem().getFactory();
	IntVec::IntegerVector::Alloc::Handle lIntegerVectorAlloc =
		castHandleT<IntVec::IntegerVector::Alloc>(lFactory.getConceptAllocator("Genotype"));
	IntVec::IntegerVector::Handle lIntegerVector = castHandleT<IntVec::IntegerVector>(lIntegerVectorAlloc->allocate());
	lIntegerVector->resize(mIntVectorSize->getWrappedValue());
	outIndividual.clear();
	outIndividual.push_back(lIntegerVector);
	for(unsigned int j = 0; j < lIntegerVector->size(); ++j) (*lIntegerVector)[j] = (int)j;
	Beagle::randomShuffle(lIntegerVector->begin(), lIntegerVector->end(), ioContext.getSystem().getRandomizer());
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Integer vector initialized as: " << *lIntegerVector);
	Beagle_StackTraceEndM();
}
