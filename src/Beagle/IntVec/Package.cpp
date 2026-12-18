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
 *  \file   Beagle/IntVec/Package.cpp
 *  \brief  Source code of class IntVec::Package.
 *  \author Christian Gagne
 */

#include "Beagle/IntVec.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the package, named `IntVec-Package`.
 *  \param inInitSize Size of the vectors created by the initialization
 *    operators; configure() makes it the default of `intvec.init.vectorsize`.
 */
IntVec::Package::Package(unsigned int inInitSize) :
	PackageAbstract("IntVec-Package"),
	mInitSize(inInitSize)
{ }


/*!
 *  \brief Registers the IntVec classes, concepts, component, default vector size and legacy names.
 *  \param ioSystem System to configure.
 *  \throw Beagle::RunTimeException If `intvec.init.vectorsize` is already
 *    registered (thrown by Beagle::Register::setEntryDefaultValue()).
 *
 *  See the class description for the list of what is added.
 */
void IntVec::Package::configure(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Factory& lFactory = ioSystem.getFactory();

	// Add available basic types to the factory
	lFactory.insertAllocator("Beagle::IntVec::CrossoverCycleOp", new IntVec::CrossoverCycleOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::CrossoverIndicesOp", new IntVec::CrossoverIndicesOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::CrossoverNonAbelOp", new IntVec::CrossoverNonAbelOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::CrossoverNWOXOp", new IntVec::CrossoverNWOXOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::CrossoverOnePointOp", new IntVec::CrossoverOnePointOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::CrossoverOrderedOp", new IntVec::CrossoverOrderedOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::CrossoverPMXOp", new IntVec::CrossoverPMXOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::CrossoverTwoPointsOp", new IntVec::CrossoverTwoPointsOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::CrossoverUniformOp", new IntVec::CrossoverUniformOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::CrossoverUPMXOp", new IntVec::CrossoverUPMXOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::InitIndicesOp", new IntVec::InitIndicesOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::InitializationOp", new IntVec::InitializationOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::InitializationQROp", new IntVec::InitializationQROp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::IntegerVector", new IntVec::IntegerVector::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::MutationMoveSequenceOp", new IntVec::MutationMoveSequenceOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::MutationUniformQROp", new IntVec::MutationUniformQROp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::MutationReverseSequenceOp", new IntVec::MutationReverseSequenceOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::MutationShuffleOp", new IntVec::MutationShuffleOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::MutationShuffleSequenceOp", new IntVec::MutationShuffleSequenceOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::MutationUniformOp", new IntVec::MutationUniformOp::Alloc);
	lFactory.insertAllocator("Beagle::IntVec::Package", new IntVec::Package::Alloc);

	// Aliases to short name of operators
	lFactory.aliasAllocator("Beagle::IntVec::CrossoverCycleOp", "IntVec-CrossoverCycleOp");
	lFactory.aliasAllocator("Beagle::IntVec::CrossoverIndicesOp", "IntVec-CrossoverIndicesOp");
	lFactory.aliasAllocator("Beagle::IntVec::CrossoverNonAbelOp", "IntVec-CrossoverNonAbelOp");
	lFactory.aliasAllocator("Beagle::IntVec::CrossoverNWOXOp", "IntVec-CrossoverNWOXOp");
	lFactory.aliasAllocator("Beagle::IntVec::CrossoverOnePointOp", "IntVec-CrossoverOnePointOp");
	lFactory.aliasAllocator("Beagle::IntVec::CrossoverOrderedOp", "IntVec-CrossoverOrderedOp");
	lFactory.aliasAllocator("Beagle::IntVec::CrossoverPMXOp", "IntVec-CrossoverPMXOp");
	lFactory.aliasAllocator("Beagle::IntVec::CrossoverTwoPointsOp", "IntVec-CrossoverTwoPointsOp");
	lFactory.aliasAllocator("Beagle::IntVec::CrossoverUniformOp", "IntVec-CrossoverUniformOp");
	lFactory.aliasAllocator("Beagle::IntVec::CrossoverUPMXOp", "IntVec-CrossoverUPMXOp");
	lFactory.aliasAllocator("Beagle::IntVec::InitIndicesOp", "IntVec-InitIndicesOp");
	lFactory.aliasAllocator("Beagle::IntVec::InitializationOp", "IntVec-InitializationOp");
	lFactory.aliasAllocator("Beagle::IntVec::InitializationQROp", "IntVec-InitializationQROp");
	lFactory.aliasAllocator("Beagle::IntVec::IntegerVector", "IntVec-IntegerVector");
	lFactory.aliasAllocator("Beagle::IntVec::MutationMoveSequenceOp", "IntVec-MutationMoveSequenceOp");
	lFactory.aliasAllocator("Beagle::IntVec::MutationUniformQROp", "IntVec-MutationUniformQROp");
	lFactory.aliasAllocator("Beagle::IntVec::MutationReverseSequenceOp", "IntVec-MutationReverseSequenceOp");
	lFactory.aliasAllocator("Beagle::IntVec::MutationShuffleOp", "IntVec-MutationShuffleOp");
	lFactory.aliasAllocator("Beagle::IntVec::MutationShuffleSequenceOp", "IntVec-MutationShuffleSequenceOp");
	lFactory.aliasAllocator("Beagle::IntVec::MutationUniformOp", "IntVec-MutationUniformOp");
	lFactory.aliasAllocator("Beagle::IntVec::Package", "IntVec-Package");

	// Legacy names (Open BEAGLE 4.0.0-alpha2 and earlier)
	lFactory.aliasLegacyAllocator("IntVec-IntegerVector", "GA-IntegerVector");
	lFactory.aliasLegacyAllocator("IntVec-CrossoverCycleOp", "GA-CrossoverCycleOp");
	lFactory.aliasLegacyAllocator("IntVec-CrossoverNonAbelOp", "GA-CrossoverNonAbelOp");
	lFactory.aliasLegacyAllocator("IntVec-CrossoverNWOXOp", "GA-CrossoverNWOXOp");
	lFactory.aliasLegacyAllocator("IntVec-CrossoverOrderedOp", "GA-CrossoverOrderedOp");
	lFactory.aliasLegacyAllocator("IntVec-CrossoverPMXOp", "GA-CrossoverPMXOp");
	lFactory.aliasLegacyAllocator("IntVec-CrossoverUPMXOp", "GA-CrossoverUPMXOp");
	lFactory.aliasLegacyAllocator("IntVec-CrossoverIndicesOp", "GA-CrossoverIndicesIntVecOp");
	lFactory.aliasLegacyAllocator("IntVec-CrossoverOnePointOp", "GA-CrossoverOnePointIntVecOp");
	lFactory.aliasLegacyAllocator("IntVec-CrossoverTwoPointsOp", "GA-CrossoverTwoPointsIntVecOp");
	lFactory.aliasLegacyAllocator("IntVec-CrossoverUniformOp", "GA-CrossoverUniformIntVecOp");
	lFactory.aliasLegacyAllocator("IntVec-InitIndicesOp", "GA-InitIndicesIntVecOp");
	lFactory.aliasLegacyAllocator("IntVec-InitializationOp", "GA-InitIntVecOp");
	lFactory.aliasLegacyAllocator("IntVec-InitializationQROp", "GA-InitQRIntVecOp");
	lFactory.aliasLegacyAllocator("IntVec-MutationMoveSequenceOp", "GA-MutationMoveSequenceOp");
	lFactory.aliasLegacyAllocator("IntVec-MutationReverseSequenceOp", "GA-MutationReverseSequenceOp");
	lFactory.aliasLegacyAllocator("IntVec-MutationShuffleSequenceOp", "GA-MutationShuffleSequenceOp");
	lFactory.aliasLegacyAllocator("IntVec-MutationShuffleOp", "GA-MutationShuffleIntVecOp");
	lFactory.aliasLegacyAllocator("IntVec-MutationUniformOp", "GA-MutationUniformIntVecOp");
	lFactory.aliasLegacyAllocator("IntVec-MutationUniformQROp", "GA-MutationQRUniformIntVecOp");
	lFactory.aliasLegacyAllocator("IntVec-Package", "GA-PackageIntegerVector");

	// Set some basic concept-type associations in factory
	lFactory.setConcept("CrossoverOp", "IntVec-CrossoverUniformOp");
	lFactory.setConcept("Genotype", "IntVec-IntegerVector");
	lFactory.setConcept("InitializationOp", "IntVec-InitializationOp");
	lFactory.setConcept("MutationOp", "IntVec-MutationUniformOp");

	// Add components
	if(ioSystem.haveComponent("QuasiRandom") == NULL) {
		ioSystem.addComponent(new QuasiRandom);
	}

	// Set default initialization size
	ioSystem.getRegister().setEntryDefaultValue("intvec.init.vectorsize",
	                                            new UInt(mInitSize),
	                                            uint2str(mInitSize));

	// Legacy register keys (Open BEAGLE 4.0.0-alpha2 and earlier)
	Register& lRegister = ioSystem.getRegister();
	lRegister.aliasLegacyKey("intvec.cx1p.prob", "ga.cx1p.prob");
	lRegister.aliasLegacyKey("intvec.cx2p.prob", "ga.cx2p.prob");
	lRegister.aliasLegacyKey("intvec.cxc.prob", "ga.cxc.prob");
	lRegister.aliasLegacyKey("intvec.cxind.prob", "ga.cxind.prob");
	lRegister.aliasLegacyKey("intvec.cxna.prob", "ga.cxna.prob");
	lRegister.aliasLegacyKey("intvec.cxnwo.prob", "ga.cxnwo.prob");
	lRegister.aliasLegacyKey("intvec.cxo.prob", "ga.cxo.prob");
	lRegister.aliasLegacyKey("intvec.cxpm.prob", "ga.cxpm.prob");
	lRegister.aliasLegacyKey("intvec.cxunif.distribprob", "ga.cxunif.distribprob");
	lRegister.aliasLegacyKey("intvec.cxunif.prob", "ga.cxunif.prob");
	lRegister.aliasLegacyKey("intvec.cxupm.distribprob", "ga.cxupm.distribprob");
	lRegister.aliasLegacyKey("intvec.cxupm.prob", "ga.cxupm.prob");
	lRegister.aliasLegacyKey("intvec.init.maxvalue", "ga.init.maxvalue");
	lRegister.aliasLegacyKey("intvec.init.minvalue", "ga.init.minvalue");
	lRegister.aliasLegacyKey("intvec.init.vectorsize", "ga.init.vectorsize");
	lRegister.aliasLegacyKey("intvec.int.maxvalue", "ga.int.maxvalue");
	lRegister.aliasLegacyKey("intvec.int.minvalue", "ga.int.minvalue");
	lRegister.aliasLegacyKey("intvec.mutmov.indpb", "ga.mutmov.indpb");
	lRegister.aliasLegacyKey("intvec.mutrev.indpb", "ga.mutrev.indpb");
	lRegister.aliasLegacyKey("intvec.mutshf.indpb", "ga.mutshf.indpb");
	lRegister.aliasLegacyKey("intvec.mutshuf.indpb", "ga.mutshuf.indpb");
	lRegister.aliasLegacyKey("intvec.mutshuf.intpb", "ga.mutshuf.intpb");
	lRegister.aliasLegacyKey("intvec.mutunif.indpb", "ga.mutunif.indpb");
	lRegister.aliasLegacyKey("intvec.mutunif.intpb", "ga.mutunif.intpb");

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Lists the packages this package needs.
 *  \return A bag holding a new Beagle::Package and a new Beagle::EC::Package.
 */
PackageAbstract::Bag IntVec::Package::listDependencies(void)
{
	Beagle_StackTraceBeginM();
	PackageAbstract::Bag lDependencies;
	lDependencies.push_back(new Beagle::Package());
	lDependencies.push_back(new Beagle::EC::Package());
	return lDependencies;
	Beagle_StackTraceEndM();
}
