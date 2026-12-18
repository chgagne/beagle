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
 *  \file   Beagle/SAES/Package.cpp
 *  \brief  Source code of class SAES::Package.
 *  \author Christian Gagne
 */

#include "Beagle/SAES.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the package, named `SAES-Package`.
 *  \param inInitSize Number of pairs of the vectors made by initialization: the
 *    default of `saes.init.vectorsize`. With 0, the configuration must set it.
 */
SAES::Package::Package(unsigned int inInitSize) :
	PackageAbstract("SAES-Package"),
	mInitSize(inInitSize)
{ }


/*!
 *  \brief Adds the SA-ES classes, legacy names, concepts, default vector size,
 *    default elitism size and legacy keys to a system.
 *  \param ioSystem System whose factory, components and register are configured.
 *  \throw Beagle::RunTimeException If `saes.init.vectorsize` or
 *    `ec.elite.keepsize` is already registered, so that its default can no
 *    longer be set.
 *
 *  See the class description for the full list.
 */
void SAES::Package::configure(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Factory& lFactory = ioSystem.getFactory();

	// Add available basic types to the factory
	lFactory.insertAllocator("Beagle::SAES::Algorithm", new SAES::Algorithm::Alloc);
	lFactory.insertAllocator("Beagle::SAES::InitializationOp", new SAES::InitializationOp::Alloc);
	lFactory.insertAllocator("Beagle::SAES::InitializationQROp", new SAES::InitializationQROp::Alloc);
	lFactory.insertAllocator("Beagle::SAES::MutationOp", new SAES::MutationOp::Alloc);
	lFactory.insertAllocator("Beagle::SAES::MutationQROp", new SAES::MutationQROp::Alloc);
	lFactory.insertAllocator("Beagle::SAES::Package", new SAES::Package::Alloc);
	lFactory.insertAllocator("Beagle::SAES::PairVector", new SAES::PairVector::Alloc);
	lFactory.insertAllocator("Beagle::SAES::RecombinationOp", new SAES::RecombinationOp::Alloc);
	lFactory.insertAllocator("Beagle::SAES::RecombinationWeightedOp", new SAES::RecombinationWeightedOp::Alloc);

	// Aliases to short name of operators
	lFactory.aliasAllocator("Beagle::SAES::Algorithm", "SAES-Algorithm");
	lFactory.aliasAllocator("Beagle::SAES::InitializationOp", "SAES-InitializationOp");
	lFactory.aliasAllocator("Beagle::SAES::InitializationQROp", "SAES-InitializationQROp");
	lFactory.aliasAllocator("Beagle::SAES::MutationOp", "SAES-MutationOp");
	lFactory.aliasAllocator("Beagle::SAES::MutationQROp", "SAES-MutationQROp");
	lFactory.aliasAllocator("Beagle::SAES::Package", "SAES-Package");
	lFactory.aliasAllocator("Beagle::SAES::PairVector", "SAES-PairVector");
	lFactory.aliasAllocator("Beagle::SAES::RecombinationOp", "SAES-RecombinationOp");
	lFactory.aliasAllocator("Beagle::SAES::RecombinationWeightedOp", "SAES-RecombinationWeightedOp");

	// Legacy names (Open BEAGLE 4.0.0-alpha2 and earlier)
	lFactory.aliasLegacyAllocator("SAES-Algorithm", "GA-AlgoSAESComma");
	lFactory.aliasLegacyAllocator("SAES-PairVector", "GA-ESVector");
	lFactory.aliasLegacyAllocator("SAES-InitializationOp", "GA-InitESVecOp");
	lFactory.aliasLegacyAllocator("SAES-InitializationQROp", "GA-InitQRESVecOp");
	lFactory.aliasLegacyAllocator("SAES-MutationOp", "GA-MutationESVecOp");
	lFactory.aliasLegacyAllocator("SAES-MutationQROp", "GA-MutationQRESVecOp");
	lFactory.aliasLegacyAllocator("SAES-RecombinationOp", "GA-RecombinationESVecOp");
	lFactory.aliasLegacyAllocator("SAES-RecombinationWeightedOp", "GA-RecombinationWeightedESVecOp");
	lFactory.aliasLegacyAllocator("SAES-Package", "GA-PackageES");

	// Set some basic concept-type associations in factory
	lFactory.setConcept("Algorithm", "SAES-Algorithm");
	lFactory.setConcept("Genotype", "SAES-PairVector");
	lFactory.setConcept("InitializationOp", "SAES-InitializationOp");
	lFactory.setConcept("MutationOp", "SAES-MutationOp");
	lFactory.setConcept("SelectionOp", "SelectRandomOp");

	// Add quasi-random component
	if(ioSystem.haveComponent("QuasiRandom") == NULL) {
		ioSystem.addComponent(new QuasiRandom);
	}

	// Set default initialization size
	ioSystem.getRegister().setEntryDefaultValue("saes.init.vectorsize",
	                                            new UInt(mInitSize),
	                                            uint2str(mInitSize));

	// No elitism by default: a pure (mu,lambda) comma selection (4.0.0).
	ioSystem.getRegister().setEntryDefaultValue("ec.elite.keepsize", new UInt(0), "0");

	// Legacy register keys (Open BEAGLE 4.0.0-alpha2 and earlier)
	Register& lRegister = ioSystem.getRegister();
	lRegister.aliasLegacyKey("saes.init.strategy", "es.init.strategy");
	lRegister.aliasLegacyKey("saes.init.vectorsize", "es.init.vectorsize");
	lRegister.aliasLegacyKey("saes.mut.minstrategy", "es.mut.minstrategy");
	lRegister.aliasLegacyKey("saes.mut.prob", "es.mut.prob");
	lRegister.aliasLegacyKey("saes.recomb.nbind", "es.rec.nbrind");
	lRegister.aliasLegacyKey("saes.recomb.prob", "es.rec.prob");
	lRegister.aliasLegacyKey("saes.value.max", "es.value.max");
	lRegister.aliasLegacyKey("saes.value.min", "es.value.min");

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Lists the packages this one depends on.
 *  \return A new instance of Beagle::EC::Package; the system configures it
 *    before this package.
 */
PackageAbstract::Bag SAES::Package::listDependencies(void)
{
	Beagle_StackTraceBeginM();
	PackageAbstract::Bag lDependencies;
	lDependencies.push_back(new EC::Package());
	return lDependencies;
	Beagle_StackTraceEndM();
}
