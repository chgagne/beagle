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
 *  \file   Beagle/ES/Package.cpp
 *  \brief  Source code of class ES::Package.
 *  \author Christian Gagne
 */

#include "Beagle/ES.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the package, named `ES-Package`.
 */
ES::Package::Package() :
	PackageAbstract("ES-Package")
{ }


/*!
 *  \brief Adds the ES classes, legacy names, concepts and legacy keys to a system.
 *  \param ioSystem System whose factory, components and register are configured.
 *
 *  See the class description for the full list.
 */
void ES::Package::configure(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Factory& lFactory = ioSystem.getFactory();

	// Add available basic types to the factory
	lFactory.insertAllocator("Beagle::ES::AdaptOneFifthRuleOp", new ES::AdaptOneFifthRuleOp::Alloc);
	lFactory.insertAllocator("Beagle::ES::AlgoOneFifthRule", new ES::AlgoOneFifthRule::Alloc);
	lFactory.insertAllocator("Beagle::ES::Package", new ES::Package::Alloc);
	lFactory.insertAllocator("Beagle::ES::RecombinationOp", new ES::RecombinationOp::Alloc);
	lFactory.insertAllocator("Beagle::ES::RecombinationWeightedOp", new ES::RecombinationWeightedOp::Alloc);

	// Aliases to short name of operators
	lFactory.aliasAllocator("Beagle::ES::AdaptOneFifthRuleOp", "ES-AdaptOneFifthRuleOp");
	lFactory.aliasAllocator("Beagle::ES::AlgoOneFifthRule", "ES-AlgoOneFifthRule");
	lFactory.aliasAllocator("Beagle::ES::Package", "ES-Package");
	lFactory.aliasAllocator("Beagle::ES::RecombinationOp", "ES-RecombinationOp");
	lFactory.aliasAllocator("Beagle::ES::RecombinationWeightedOp", "ES-RecombinationWeightedOp");

	// Legacy names (Open BEAGLE 4.0.0-alpha2 and earlier)
	lFactory.aliasLegacyAllocator("ES-AdaptOneFifthRuleOp", "GA-AdaptOneFifthRuleFltVecOp");
	lFactory.aliasLegacyAllocator("ES-AlgoOneFifthRule", "GA-AlgoESOneFifthRule");
	lFactory.aliasLegacyAllocator("ES-RecombinationOp", "GA-RecombinationFltVecOp");
	lFactory.aliasLegacyAllocator("ES-RecombinationWeightedOp", "GA-RecombinationWeightedFltVecOp");

	// Set some basic concept-type associations in factory
	lFactory.setConcept("Algorithm", "ES-AlgoOneFifthRule");
	lFactory.setConcept("Genotype", "FltVec-FloatVector");
	lFactory.setConcept("InitializationOp", "FltVec-InitGaussianOp");
	lFactory.setConcept("MutationOp", "FltVec-MutationGaussianOp");
	lFactory.setConcept("SelectionOp", "SelectRandomOp");

	// Add quasi-random component
	if(ioSystem.haveComponent("QuasiRandom") == NULL) {
		ioSystem.addComponent(new QuasiRandom);
	}

	// Legacy register keys (Open BEAGLE 4.0.0-alpha2 and earlier)
	Register& lRegister = ioSystem.getRegister();
	lRegister.aliasLegacyKey("es.adapt.alpha", "ga.adapt.alpha");
	lRegister.aliasLegacyKey("es.adapt.count", "ga.adapt.count");
	lRegister.aliasLegacyKey("es.adapt.period", "ga.adapt.period");
	lRegister.aliasLegacyKey("es.adapt.success", "ga.adapt.success");
	lRegister.aliasLegacyKey("es.recomb.nbind", "ga.rec.nbrind");
	lRegister.aliasLegacyKey("es.recomb.prob", "ga.rec.prob");

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Lists the packages this one depends on.
 *  \return New instances of Beagle::EC::Package and Beagle::FltVec::Package, in
 *    that order; the system configures them before this package.
 */
PackageAbstract::Bag ES::Package::listDependencies(void)
{
	Beagle_StackTraceBeginM();
	PackageAbstract::Bag lDependencies;
	lDependencies.push_back(new EC::Package());
	lDependencies.push_back(new FltVec::Package());
	return lDependencies;
	Beagle_StackTraceEndM();
}
