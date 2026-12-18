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
 *  \file   Beagle/BitStr/InitRampedOp.cpp
 *  \brief  Source code of class BitStr::InitRampedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */


#include "Beagle/BitStr.hpp"

#include <sstream>


using namespace Beagle;


/*!
 *  \brief Constructs the operator.
 *  \param inNumberBits Length of the strings; becomes the default of
 *    `bitstr.init.numberbits` if the key is not registered yet and the package
 *    gave it no default.
 *  \param inReproProbaName Register key of the reproduction probability, passed to
 *    Beagle::EC::InitializationOp.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
BitStr::InitRampedOp::InitRampedOp(unsigned int inNumberBits,
                                   std::string  inReproProbaName,
                                   std::string  inName) :
	EC::InitializationOp(inReproProbaName, inName),
	mNumberBits(new UInt(inNumberBits))
{ }


/*!
 *  \brief Registers the string length and the parameters of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::EC::InitializationOp::registerParams(), then registers
 *  `bitstr.init.numberbits` (UInt, default the constructor argument, or the
 *  package's default), or takes the existing entry. From then on the operator's
 *  handles are the register's entries.
 */
void BitStr::InitRampedOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	EC::InitializationOp::registerParams(ioSystem);
	{
		Register::Description lDescription(
			"Initial number of bits in strings",
			"UInt",
			mNumberBits->serialize(),
			"Number of bits used to initialize individuals.");
		mNumberBits = castHandleT<UInt>(
			ioSystem.getRegister().insertEntry("bitstr.init.numberbits", mNumberBits, lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the genotypes of an individual by one random bit string.
 *  \param outIndividual Individual to initialize; its genotypes are removed and
 *    replaced by one bit string of `bitstr.init.numberbits` bits.
 *  \param ioContext Evolutionary context; the system's factory, randomizer and
 *    logger are used.
 *  \throw Beagle::RunTimeException In Debug builds, if `bitstr.init.numberbits` is 0.
 *
 *  The bit string is allocated through the factory's `Genotype` concept. The number
 *  of ones is drawn uniformly in [0, \e n], then their positions by a random
 *  shuffle; see the class description. The fitness is not touched here:
 *  Beagle::EC::InitializationOp::operate() invalidates it.
 */
void BitStr::InitRampedOp::initIndividual(Individual& outIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
	if(mNumberBits->getWrappedValue() == 0) {
		std::string lMessage = "BitStr::InitRampedOp::initIndividual: number of bits to use to ";
		lMessage += " initialize individuals parameter is zero. ";
		lMessage += "Could not initialize the individuals!";
		throw Beagle_RunTimeExceptionM(lMessage);
	}
#endif // BEAGLE_NDEBUG
	const Factory&                   lFactory = ioContext.getSystem().getFactory();
	BitStr::BitString::Alloc::Handle lBitStringAlloc =
		castHandleT<BitStr::BitString::Alloc>(lFactory.getConceptAllocator("Genotype"));
	BitStr::BitString::Handle lBitString = castHandleT<BitStr::BitString>(lBitStringAlloc->allocate());
	lBitString->resize(mNumberBits->getWrappedValue());
	outIndividual.clear();
	outIndividual.push_back(lBitString);
	const unsigned int lNumberTrueBits =
		ioContext.getSystem().getRandomizer().rollInteger(0, mNumberBits->getWrappedValue());
	std::vector<unsigned int> lIndices(mNumberBits->getWrappedValue());
	for(unsigned int i = 0; i < lIndices.size(); ++i) lIndices[i] = i;
	Beagle::randomShuffle(lIndices.begin(), lIndices.end(), ioContext.getSystem().getRandomizer());
	for(unsigned int i = 0; i < lNumberTrueBits; ++i) {
		(*lBitString)[lIndices[i]] = true;
	}
	for(unsigned int i = lNumberTrueBits; i < lIndices.size(); ++i) {
		(*lBitString)[lIndices[i]] = false;
	}
	Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lBitString);
	Beagle_StackTraceEndM();
}
