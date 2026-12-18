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
 *  \file   Beagle/FltVec/Package.cpp
 *  \brief  Source code of class FltVec::Package.
 *  \author Christian Gagne
 */

#include "Beagle/FltVec.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the package.
 *  \param inInitSize Size of the vectors created by initialization; set as the
 *    default of `fltvec.init.vectorsize` by configure(). The default 0 leaves the
 *    size to the configuration.
 */
FltVec::Package::Package(unsigned int inInitSize) :
	PackageAbstract("FltVec-Package"),
	mInitSize(inInitSize)
{ }


/*!
 *  \brief Adds the library's classes, names, concepts, component and defaults to a System.
 *  \param ioSystem System to configure; its factory, register and components are changed.
 *  \throw Beagle::RunTimeException If `fltvec.init.vectorsize` is already
 *    registered (see Beagle::Register::setEntryDefaultValue()), or if a name is
 *    already in the factory.
 *
 *  See the class description for the list of changes.
 */
void FltVec::Package::configure(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Factory& lFactory = ioSystem.getFactory();

	// Add available basic types to the factory
	lFactory.insertAllocator("Beagle::FltVec::CrossoverBlendOp", new FltVec::CrossoverBlendOp::Alloc);
	lFactory.insertAllocator("Beagle::FltVec::CrossoverOnePointOp", new FltVec::CrossoverOnePointOp::Alloc);
	lFactory.insertAllocator("Beagle::FltVec::CrossoverSBXOp", new FltVec::CrossoverSBXOp::Alloc);
	lFactory.insertAllocator("Beagle::FltVec::CrossoverTwoPointsOp", new FltVec::CrossoverTwoPointsOp::Alloc);
	lFactory.insertAllocator("Beagle::FltVec::CrossoverUniformOp", new FltVec::CrossoverUniformOp::Alloc);
	lFactory.insertAllocator("Beagle::FltVec::FloatVector", new FltVec::FloatVector::Alloc);
	lFactory.insertAllocator("Beagle::FltVec::InitGaussianOp", new FltVec::InitGaussianOp::Alloc);
	lFactory.insertAllocator("Beagle::FltVec::InitGaussianQROp", new FltVec::InitGaussianQROp::Alloc);
	lFactory.insertAllocator("Beagle::FltVec::InitUniformOp", new FltVec::InitUniformOp::Alloc);
	lFactory.insertAllocator("Beagle::FltVec::InitUniformQROp", new FltVec::InitUniformQROp::Alloc);
	lFactory.insertAllocator("Beagle::FltVec::MutationGaussianOp", new FltVec::MutationGaussianOp::Alloc);
	lFactory.insertAllocator("Beagle::FltVec::MutationGaussianQROp", new FltVec::MutationGaussianQROp::Alloc);
	lFactory.insertAllocator("Beagle::FltVec::Package", new FltVec::Package::Alloc);

	// Aliases to short name of operators
	lFactory.aliasAllocator("Beagle::FltVec::CrossoverBlendOp", "FltVec-CrossoverBlendOp");
	lFactory.aliasAllocator("Beagle::FltVec::CrossoverSBXOp", "FltVec-CrossoverSBXOp");
	lFactory.aliasAllocator("Beagle::FltVec::CrossoverOnePointOp", "FltVec-CrossoverOnePointOp");
	lFactory.aliasAllocator("Beagle::FltVec::CrossoverTwoPointsOp", "FltVec-CrossoverTwoPointsOp");
	lFactory.aliasAllocator("Beagle::FltVec::CrossoverUniformOp", "FltVec-CrossoverUniformOp");
	lFactory.aliasAllocator("Beagle::FltVec::FloatVector", "FltVec-FloatVector");
	lFactory.aliasAllocator("Beagle::FltVec::InitGaussianOp", "FltVec-InitGaussianOp");
	lFactory.aliasAllocator("Beagle::FltVec::InitGaussianQROp", "FltVec-InitGaussianQROp");
	lFactory.aliasAllocator("Beagle::FltVec::InitUniformOp", "FltVec-InitUniformOp");
	lFactory.aliasAllocator("Beagle::FltVec::InitUniformQROp", "FltVec-InitUniformQROp");
	lFactory.aliasAllocator("Beagle::FltVec::MutationGaussianOp", "FltVec-MutationGaussianOp");
	lFactory.aliasAllocator("Beagle::FltVec::MutationGaussianQROp", "FltVec-MutationGaussianQROp");
	lFactory.aliasAllocator("Beagle::FltVec::Package", "FltVec-Package");

	// Legacy names (Open BEAGLE 4.0.0-alpha2 and earlier)
	lFactory.aliasLegacyAllocator("FltVec-FloatVector", "GA-FloatVector");
	lFactory.aliasLegacyAllocator("FltVec-CrossoverBlendOp", "GA-CrossoverBlendFltVecOp");
	lFactory.aliasLegacyAllocator("FltVec-CrossoverSBXOp", "GA-CrossoverSBXFltVecOp");
	lFactory.aliasLegacyAllocator("FltVec-CrossoverOnePointOp", "GA-CrossoverOnePointFltVecOp");
	lFactory.aliasLegacyAllocator("FltVec-CrossoverTwoPointsOp", "GA-CrossoverTwoPointsFltVecOp");
	lFactory.aliasLegacyAllocator("FltVec-CrossoverUniformOp", "GA-CrossoverUniformFltVecOp");
	lFactory.aliasLegacyAllocator("FltVec-InitUniformOp", "GA-InitFltVecOp");
	lFactory.aliasLegacyAllocator("FltVec-InitUniformQROp", "GA-InitQRFltVecOp");
	lFactory.aliasLegacyAllocator("FltVec-MutationGaussianOp", "GA-MutationGaussianFltVecOp");
	lFactory.aliasLegacyAllocator("FltVec-MutationGaussianQROp", "GA-MutationQRGaussianFltVecOp");
	lFactory.aliasLegacyAllocator("FltVec-Package", "GA-PackageFloatVector");

	// Set some basic concept-type associations in factory
	lFactory.setConcept("CrossoverOp", "FltVec-CrossoverSBXOp");
	lFactory.setConcept("Genotype", "FltVec-FloatVector");
	lFactory.setConcept("InitializationOp", "FltVec-InitUniformOp");
	lFactory.setConcept("MutationOp", "FltVec-MutationGaussianOp");

	// Add components
	if(ioSystem.haveComponent("QuasiRandom") == NULL) {
		ioSystem.addComponent(new QuasiRandom);
	}

	// Set default initialization size
	ioSystem.getRegister().setEntryDefaultValue("fltvec.init.vectorsize",
	                                            new UInt(mInitSize),
	                                            uint2str(mInitSize));

	// Legacy register keys (Open BEAGLE 4.0.0-alpha2 and earlier)
	Register& lRegister = ioSystem.getRegister();
	lRegister.aliasLegacyKey("fltvec.cx1p.prob", "ga.cx1p.prob");
	lRegister.aliasLegacyKey("fltvec.cx2p.prob", "ga.cx2p.prob");
	lRegister.aliasLegacyKey("fltvec.cxblend.alpha", "ga.cxblend.alpha");
	lRegister.aliasLegacyKey("fltvec.cxblend.prob", "ga.cxblend.prob");
	lRegister.aliasLegacyKey("fltvec.cxsbx.nu", "ga.cxsbx.nu");
	lRegister.aliasLegacyKey("fltvec.cxsbx.prob", "ga.cxsbx.prob");
	lRegister.aliasLegacyKey("fltvec.cxunif.distribprob", "ga.cxunif.distribprob");
	lRegister.aliasLegacyKey("fltvec.cxunif.prob", "ga.cxunif.prob");
	lRegister.aliasLegacyKey("fltvec.float.inc", "ga.float.inc");
	lRegister.aliasLegacyKey("fltvec.float.maxvalue", "ga.float.maxvalue");
	lRegister.aliasLegacyKey("fltvec.float.minvalue", "ga.float.minvalue");
	lRegister.aliasLegacyKey("fltvec.initunif.maxvalue", "ga.init.maxvalue");
	lRegister.aliasLegacyKey("fltvec.initunif.minvalue", "ga.init.minvalue");
	lRegister.aliasLegacyKey("fltvec.init.vectorsize", "ga.init.vectorsize");
	lRegister.aliasLegacyKey("fltvec.mutgauss.floatpb", "ga.mutgauss.floatpb");
	lRegister.aliasLegacyKey("fltvec.mutgauss.indpb", "ga.mutgauss.indpb");
	lRegister.aliasLegacyKey("fltvec.mutgauss.mu", "ga.mutgauss.mu");
	lRegister.aliasLegacyKey("fltvec.mutgauss.sigma", "ga.mutgauss.sigma");

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Lists the packages this package depends on.
 *  \return A bag holding a new Beagle::EC::Package.
 */
PackageAbstract::Bag FltVec::Package::listDependencies(void)
{
	Beagle_StackTraceBeginM();
	PackageAbstract::Bag lDependencies;
	lDependencies.push_back(new EC::Package());
	return lDependencies;
	Beagle_StackTraceEndM();
}
