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
 *  \file   Beagle/LinGP/Package.cpp
 *  \brief  Source code of class LinGP::Package.
 *  \author Christian Gagne
 *  \author Alain-Daniel Bourdage
 */

#include "Beagle/LinGP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the package, named `LinGP-Package`.
 */
LinGP::Package::Package() :
	PackageAbstract("LinGP-Package")
{ }


/*!
 *  \brief Registers the LinGP classes, concepts, legacy key and instruction super set.
 *  \param ioSystem System configured.
 *
 *  See the class description for what is added.
 */
void LinGP::Package::configure(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Factory& lFactory = ioSystem.getFactory();

	// Add available basic types to the factory
	lFactory.insertAllocator("Beagle::LinGP::Context", new LinGP::Context::Alloc);
	lFactory.insertAllocator("Beagle::LinGP::CrossoverOnePointOp", new LinGP::CrossoverOnePointOp::Alloc);
	lFactory.insertAllocator("Beagle::LinGP::CrossoverTwoPointsOp", new LinGP::CrossoverTwoPointsOp::Alloc);
	lFactory.insertAllocator("Beagle::LinGP::CrossoverUniformOp", new LinGP::CrossoverUniformOp::Alloc);
	lFactory.insertAllocator("Beagle::LinGP::InitializationOp", new LinGP::InitializationOp::Alloc);
	lFactory.insertAllocator("Beagle::LinGP::InstructionSet", new LinGP::InstructionSet::Alloc);
	lFactory.insertAllocator("Beagle::LinGP::InstructionSuperSet", new LinGP::InstructionSuperSet::Alloc);
	lFactory.insertAllocator("Beagle::LinGP::Memory", new LinGP::Memory::Alloc);
	lFactory.insertAllocator("Beagle::LinGP::MutationOp", new LinGP::MutationOp::Alloc);
	lFactory.insertAllocator("Beagle::LinGP::Package", new LinGP::Package::Alloc);
	lFactory.insertAllocator("Beagle::LinGP::Program", new LinGP::Program::Alloc);

	// Set aliases
	lFactory.aliasAllocator("Beagle::LinGP::Context", "LinGP-Context");
	lFactory.aliasAllocator("Beagle::LinGP::CrossoverOnePointOp", "LinGP-CrossoverOnePointOp");
	lFactory.aliasAllocator("Beagle::LinGP::CrossoverTwoPointsOp", "LinGP-CrossoverTwoPointsOp");
	lFactory.aliasAllocator("Beagle::LinGP::CrossoverUniformOp", "LinGP-CrossoverUniformOp");
	lFactory.aliasAllocator("Beagle::LinGP::InitializationOp", "LinGP-InitializationOp");
	lFactory.aliasAllocator("Beagle::LinGP::InstructionSet", "LinGP-InstructionSet");
	lFactory.aliasAllocator("Beagle::LinGP::InstructionSuperSet", "LinGP-InstructionSuperSet");
	lFactory.aliasAllocator("Beagle::LinGP::Memory", "LinGP-Memory");
	lFactory.aliasAllocator("Beagle::LinGP::MutationOp", "LinGP-MutationOp");
	lFactory.aliasAllocator("Beagle::LinGP::Package", "LinGP-Package");
	lFactory.aliasAllocator("Beagle::LinGP::Program", "LinGP-Program");

	// Set some basic concept-type associations in factory
	lFactory.setConcept("Context", "LinGP-Context");
	lFactory.setConcept("CrossoverOp", "LinGP-CrossoverOnePointOp");
	lFactory.setConcept("Genotype", "LinGP-Program");
	lFactory.setConcept("InitializationOp", "LinGP-InitializationOp");
	lFactory.setConcept("MutationOp", "LinGP-MutationOp");

	// Legacy register key: before 4.0, LinGP-InitializationOp registered the
	// reproduction probability under its own name.
	ioSystem.getRegister().aliasLegacyKey("ec.repro.prob", "LinGP-InitializationOp");

	// Add LinGP components
	if(ioSystem.haveComponent("LinGP-InstructionSuperSet") == NULL) {
		ioSystem.addComponent(new LinGP::InstructionSuperSet);
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Lists the packages this package depends on.
 *  \return A bag holding a new Beagle::EC::Package.
 */
PackageAbstract::Bag LinGP::Package::listDependencies(void)
{
	Beagle_StackTraceBeginM();
	PackageAbstract::Bag lDependencies;
	lDependencies.push_back(new EC::Package());
	return lDependencies;
	Beagle_StackTraceEndM();
}
