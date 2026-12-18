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
 *  \file   Beagle/BitStr/Package.cpp
 *  \brief  Source code of class BitStr::Package.
 *  \author Christian Gagne
 */

#include "Beagle/BitStr.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the package.
 *  \param inInitSize Length of the bit strings created by initialization; set as
 *    the default of `bitstr.init.numberbits` by configure(). The default 0 leaves
 *    the length to the configuration.
 */
BitStr::Package::Package(unsigned int inInitSize) :
	PackageAbstract("BitStr-Package"),
	mInitSize(inInitSize)
{ }


/*!
 *  \brief Adds the library's classes, names, concepts and defaults to a System.
 *  \param ioSystem System to configure; its factory and register are changed.
 *  \throw Beagle::RunTimeException If `bitstr.init.numberbits` is already registered
 *    (see Beagle::Register::setEntryDefaultValue()), or if a name is already in
 *    the factory.
 *
 *  See the class description for the list of changes.
 */
void BitStr::Package::configure(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Factory& lFactory = ioSystem.getFactory();

	// Add available basic types to the factory
	lFactory.insertAllocator("Beagle::BitStr::BitString", new BitStr::BitString::Alloc);
	lFactory.insertAllocator("Beagle::BitStr::CrossoverOnePointOp", new BitStr::CrossoverOnePointOp::Alloc);
	lFactory.insertAllocator("Beagle::BitStr::CrossoverTwoPointsOp", new BitStr::CrossoverTwoPointsOp::Alloc);
	lFactory.insertAllocator("Beagle::BitStr::CrossoverUniformOp", new BitStr::CrossoverUniformOp::Alloc);
	lFactory.insertAllocator("Beagle::BitStr::InitRampedOp", new BitStr::InitRampedOp::Alloc);
	lFactory.insertAllocator("Beagle::BitStr::InitUniformOp", new BitStr::InitUniformOp::Alloc);
	lFactory.insertAllocator("Beagle::BitStr::MutationFlipBitOp", new BitStr::MutationFlipBitOp::Alloc);
	lFactory.insertAllocator("Beagle::BitStr::Package", new BitStr::Package::Alloc);

	// Aliases to short name of operators
	lFactory.aliasAllocator("Beagle::BitStr::BitString", "BitStr-BitString");
	lFactory.aliasAllocator("Beagle::BitStr::CrossoverOnePointOp", "BitStr-CrossoverOnePointOp");
	lFactory.aliasAllocator("Beagle::BitStr::CrossoverTwoPointsOp", "BitStr-CrossoverTwoPointsOp");
	lFactory.aliasAllocator("Beagle::BitStr::CrossoverUniformOp", "BitStr-CrossoverUniformOp");
	lFactory.aliasAllocator("Beagle::BitStr::InitRampedOp", "BitStr-InitRampedOp");
	lFactory.aliasAllocator("Beagle::BitStr::InitUniformOp", "BitStr-InitUniformOp");
	lFactory.aliasAllocator("Beagle::BitStr::MutationFlipBitOp", "BitStr-MutationFlipBitOp");
	lFactory.aliasAllocator("Beagle::BitStr::Package", "BitStr-Package");

	// Legacy names (Open BEAGLE 4.0.0-alpha2 and earlier)
	lFactory.aliasLegacyAllocator("BitStr-BitString", "GA-BitString");
	lFactory.aliasLegacyAllocator("BitStr-CrossoverOnePointOp", "GA-CrossoverOnePointBitStrOp");
	lFactory.aliasLegacyAllocator("BitStr-CrossoverTwoPointsOp", "GA-CrossoverTwoPointsBitStrOp");
	lFactory.aliasLegacyAllocator("BitStr-CrossoverUniformOp", "GA-CrossoverUniformBitStrOp");
	lFactory.aliasLegacyAllocator("BitStr-InitUniformOp", "GA-InitBitStrOp");
	lFactory.aliasLegacyAllocator("BitStr-InitRampedOp", "GA-InitBitStrRampedOp");
	lFactory.aliasLegacyAllocator("BitStr-MutationFlipBitOp", "GA-MutationFlipBitStrOp");
	lFactory.aliasLegacyAllocator("BitStr-Package", "GA-PackageBitString");

	// Set some basic concept-type associations in factory
	lFactory.setConcept("CrossoverOp", "BitStr-CrossoverUniformOp");
	lFactory.setConcept("Genotype", "BitStr-BitString");
	lFactory.setConcept("InitializationOp", "BitStr-InitUniformOp");
	lFactory.setConcept("MutationOp", "BitStr-MutationFlipBitOp");

	// Set default initialization size
	ioSystem.getRegister().setEntryDefaultValue("bitstr.init.numberbits",
	                                            new UInt(mInitSize),
	                                            uint2str(mInitSize));

	// Legacy register keys (Open BEAGLE 4.0.0-alpha2 and earlier)
	Register& lRegister = ioSystem.getRegister();
	lRegister.aliasLegacyKey("bitstr.cx1p.prob", "ga.cx1p.prob");
	lRegister.aliasLegacyKey("bitstr.cx2p.prob", "ga.cx2p.prob");
	lRegister.aliasLegacyKey("bitstr.cxunif.distribprob", "ga.cxunif.distribprob");
	lRegister.aliasLegacyKey("bitstr.cxunif.prob", "ga.cxunif.prob");
	lRegister.aliasLegacyKey("bitstr.init.bitpb", "ga.init.bitpb");
	lRegister.aliasLegacyKey("bitstr.init.numberbits", "ga.init.numberbits");
	lRegister.aliasLegacyKey("bitstr.mutflip.bitpb", "ga.mutflip.bitpb");
	lRegister.aliasLegacyKey("bitstr.mutflip.indpb", "ga.mutflip.indpb");

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Lists the packages this package depends on.
 *  \return A bag holding a new Beagle::EC::Package.
 */
PackageAbstract::Bag BitStr::Package::listDependencies()
{
	Beagle_StackTraceBeginM();
	PackageAbstract::Bag lDependencies;
	lDependencies.push_back(new EC::Package());
	return lDependencies;
	Beagle_StackTraceEndM();
}
