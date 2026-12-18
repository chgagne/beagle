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
 *  \file   Beagle/BitStr/InitUniformOp.cpp
 *  \brief  Source code of class BitStr::InitUniformOp.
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
BitStr::InitUniformOp::InitUniformOp(unsigned int inNumberBits,
                                     std::string  inReproProbaName,
                                     std::string  inName) :
	EC::InitializationOp(inReproProbaName, inName),
	mNumberBits(new UInt(inNumberBits)),
	mBitOneProba(NULL)
{ }


/*!
 *  \brief Registers the string length and the parameters of the base class.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Calls Beagle::EC::InitializationOp::registerParams(), then registers
 *  `bitstr.init.numberbits` (UInt, default the constructor argument, or the
 *  package's default) and `bitstr.init.bitpb` (Float, default 0.5), or takes the
 *  existing entries. From then on the operator's handles are the register's
 *  entries.
 */
void BitStr::InitUniformOp::registerParams(System& ioSystem)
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
	{
		std::ostringstream lOSS;
		lOSS << "Distribution probability of bit values. ";
		lOSS << "A probability of 1.0 means that the bits values are all initialized to 1, ";
		lOSS << "while a probability of 0.0 means that they are all initialized to 0. ";
		lOSS << "Probability of 0.5 means that the bits are uniformly, ";
		lOSS << "randomly initialized with equally 0s and 1s.";
		Register::Description lDescription(
			"Initial bit distribution prob.",
			"Float",
			"0.5",
			lOSS.str());
		mBitOneProba = castHandleT<Float>(
			ioSystem.getRegister().insertEntry("bitstr.init.bitpb", new Float(0.5), lDescription));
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
 *  The bit string is allocated through the factory's `Genotype` concept. Each bit
 *  is 1 if a uniform draw in [0, 1) is smaller than `bitstr.init.bitpb`. The
 *  fitness is not touched here: Beagle::EC::InitializationOp::operate() invalidates
 *  it.
 */
void BitStr::InitUniformOp::initIndividual(Beagle::Individual& outIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
#ifndef BEAGLE_NDEBUG
	if(mNumberBits->getWrappedValue() == 0) {
		std::string lMessage = "BitStr::InitUniformOp::initIndividual: number of bits to use to ";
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
	for(unsigned int i = 0; i < lBitString->size(); ++i) {
		(*lBitString)[i] =
			(ioContext.getSystem().getRandomizer().rollUniform() < mBitOneProba->getWrappedValue());
	}
	Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lBitString);
	Beagle_StackTraceEndM();
}
