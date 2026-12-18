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
 *  \file   Beagle/CMA/PackageCMAES.cpp
 *  \brief  Source code of class CMA::PackageCMAES.
 *  \author Christian Gagne
 */

#include "Beagle/CMA.hpp"
#include "Beagle/FltVec.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the CMA-ES package, named `CMA-PackageCMAES`.
 *  \param inInitSize Size \e n of the float vectors; it sets the default of
 *    `fltvec.init.vectorsize` and the default population size (see the class
 *    description). It should be at least 1: configure() takes its logarithm.
 */
CMA::PackageCMAES::PackageCMAES(unsigned int inInitSize) :
	PackageAbstract("CMA-PackageCMAES"),
	mInitSize(inInitSize)
{ }


/*!
 *  \brief Registers the CMA classes, concepts, component and register defaults in a system.
 *  \param ioSystem System to configure; its factory, components and register are
 *    changed.
 *  \throw Beagle::RunTimeException If `fltvec.init.vectorsize`, `ec.pop.size` or
 *    `cma.mulambdaratio` is already registered (the package is added after the
 *    evolver was initialized).
 *
 *  See the class description for what is set.
 */
void CMA::PackageCMAES::configure(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Factory& lFactory = ioSystem.getFactory();

	// Add available basic types to the factory
	lFactory.insertAllocator("Beagle::CMA::AlgoCMAES", new CMA::AlgoCMAES::Alloc);
	lFactory.insertAllocator("Beagle::CMA::CMAHolder", new CMA::CMAHolder::Alloc);
	lFactory.insertAllocator("Beagle::CMA::InitCMAFltVecOp", new CMA::InitCMAFltVecOp::Alloc);
	lFactory.insertAllocator("Beagle::CMA::MutationCMAFltVecOp", new CMA::MutationCMAFltVecOp::Alloc);
	lFactory.insertAllocator("Beagle::CMA::MutationQRCMAFltVecOp", new CMA::MutationQRCMAFltVecOp::Alloc);
	lFactory.insertAllocator("Beagle::CMA::MuWCommaLambdaCMAFltVecOp", new CMA::MuWCommaLambdaCMAFltVecOp::Alloc);
	lFactory.insertAllocator("Beagle::CMA::PackageCMAES", new CMA::PackageCMAES::Alloc);
	lFactory.insertAllocator("Beagle::CMA::TermCMAOp", new CMA::TermCMAOp::Alloc);

	// Aliases to short name of operators
	lFactory.aliasAllocator("Beagle::CMA::AlgoCMAES", "CMA-AlgoCMAES");
	lFactory.aliasAllocator("Beagle::CMA::CMAHolder", "CMA-CMAHolder");
	lFactory.aliasAllocator("Beagle::CMA::InitCMAFltVecOp", "CMA-InitCMAFltVecOp");
	lFactory.aliasAllocator("Beagle::CMA::MutationCMAFltVecOp", "CMA-MutationCMAFltVecOp");
	lFactory.aliasAllocator("Beagle::CMA::MutationQRCMAFltVecOp", "CMA-MutationQRCMAFltVecOp");
	lFactory.aliasAllocator("Beagle::CMA::MuWCommaLambdaCMAFltVecOp", "CMA-MuWCommaLambdaCMAFltVecOp");
	lFactory.aliasAllocator("Beagle::CMA::PackageCMAES", "CMA-PackageCMAES");
	lFactory.aliasAllocator("Beagle::CMA::TermCMAOp", "CMA-TermCMAOp");

	// Legacy names (Open BEAGLE 4.0.0-alpha2 and earlier)
	lFactory.aliasLegacyAllocator("CMA-AlgoCMAES", "GA-AlgoCMAES");
	lFactory.aliasLegacyAllocator("CMA-CMAHolder", "GA-CMAHolder");
	lFactory.aliasLegacyAllocator("CMA-InitCMAFltVecOp", "GA-InitCMAFltVecOp");
	lFactory.aliasLegacyAllocator("CMA-MutationCMAFltVecOp", "GA-MutationCMAFltVecOp");
	lFactory.aliasLegacyAllocator("CMA-MutationQRCMAFltVecOp", "GA-MutationQRCMAFltVecOp");
	lFactory.aliasLegacyAllocator("CMA-MuWCommaLambdaCMAFltVecOp", "GA-MuWCommaLambdaCMAFltVecOp");
	lFactory.aliasLegacyAllocator("CMA-PackageCMAES", "GA-PackageCMAES");
	lFactory.aliasLegacyAllocator("CMA-TermCMAOp", "GA-TermCMAOp");

	// Set some basic concept-type associations in factory
	lFactory.setConcept("Algorithm", "CMA-AlgoCMAES");
	lFactory.setConcept("InitializationOp", "CMA-InitCMAFltVecOp");
	lFactory.setConcept("MutationOp", "CMA-MutationCMAFltVecOp");
	lFactory.setConcept("TerminationOp", "CMA-TermCMAOp");

	// Add components
	if(ioSystem.haveComponent("CMAHolder") == NULL) {
		ioSystem.addComponent(new CMAHolder);
	}

	// Set default initialization size
	ioSystem.getRegister().setEntryDefaultValue("fltvec.init.vectorsize",
	                                            new UInt(mInitSize),
	                                            uint2str(mInitSize));

	// Set default pop size, as advised in CMA tutorial of Hansen. Without a vector
	// size (0), use n = 1 (log(0) is -inf, which no unsigned int can hold).
	const unsigned int lLambda = 4 + (unsigned int)std::floor(3. * std::log((double)maxOf<unsigned int>(mInitSize, 1)));
	const unsigned int lMu = (unsigned int)std::ceil((double(lLambda) - 1.) / 2.);
	ioSystem.getRegister().setEntryDefaultValue("ec.pop.size",
	                                            new UIntArray(1, lMu),
	                                            uint2str(lMu));
	ioSystem.getRegister().setEntryDefaultValue("cma.mulambdaratio",
	                                            new Float(2.f),
	                                            "2.0");

	// Legacy register keys (Open BEAGLE 4.0.0-alpha2 and earlier)
	Register& lRegister = ioSystem.getRegister();
	lRegister.aliasLegacyKey("cma.mulambdaratio", "ga.cmaes.mulambdaratio");
	lRegister.aliasLegacyKey("cma.mutpb", "ga.cmaes.mutpb");
	lRegister.aliasLegacyKey("cma.sigma", "ga.cmaes.sigma");
	lRegister.aliasLegacyKey("cma.tolcond", "ga.cmaes.tolcond");
	lRegister.aliasLegacyKey("cma.tolval", "ga.cmaes.tolval");

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Lists the packages the CMA package depends on.
 *  \return A new Beagle::EC::Package and a new Beagle::FltVec::Package built with
 *    the same vector size; Beagle::System::addPackage() adds them before this one.
 */
PackageAbstract::Bag CMA::PackageCMAES::listDependencies(void)
{
	Beagle_StackTraceBeginM();
	PackageAbstract::Bag lDependencies;
	lDependencies.push_back(new EC::Package());
	lDependencies.push_back(new FltVec::Package(mInitSize));
	return lDependencies;
	Beagle_StackTraceEndM();
}
