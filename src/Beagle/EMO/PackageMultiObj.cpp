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
 *  \file   Beagle/EMO/PackageMultiObj.cpp
 *  \brief  Source code of class PackageMultiObj.
 *  \author Christian Gagne
 */

#include "Beagle/EMO.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs the package, named `PackageMultiObj`.
 */
EMO::PackageMultiObj::PackageMultiObj(void) :
	PackageAbstract("PackageMultiObj")
{ }


/*!
 *  \brief Registers the EMO classes and sets the default concepts in the
 *    system's factory.
 *  \param ioSystem System whose factory is configured.
 *
 *  See the class description for the classes and concepts.
 */
void EMO::PackageMultiObj::configure(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Factory& lFactory = ioSystem.getFactory();

	// Add available basic types to the factory
	lFactory.insertAllocator("Beagle::EMO::AlgoNSGA2", new AlgoNSGA2::Alloc);
	lFactory.insertAllocator("Beagle::EMO::FitnessMultiObj", new FitnessMultiObj::Alloc);
	lFactory.insertAllocator("Beagle::EMO::FitnessMultiObjMin", new FitnessMultiObjMin::Alloc);
	lFactory.insertAllocator("Beagle::EMO::NPGA2Op", new NPGA2Op::Alloc);
	lFactory.insertAllocator("Beagle::EMO::NSGA2Op", new NSGA2Op::Alloc);
	lFactory.insertAllocator("Beagle::EMO::PackageMultiObj", new PackageMultiObj::Alloc);
	lFactory.insertAllocator("Beagle::EMO::ParetoFrontCalculateOp", new ParetoFrontCalculateOp::Alloc);
	lFactory.insertAllocator("Beagle::EMO::ParetoFrontHOF", new ParetoFrontHOF::Alloc);
	lFactory.insertAllocator("Beagle::EMO::StatsCalcFitnessMultiObjOp", new StatsCalcFitnessMultiObjOp::Alloc);

	// Set aliases
	lFactory.aliasAllocator("Beagle::EMO::AlgoNSGA2", "AlgoNSGA2");
	lFactory.aliasAllocator("Beagle::EMO::FitnessMultiObj", "FitnessMultiObj");
	lFactory.aliasAllocator("Beagle::EMO::FitnessMultiObjMin", "FitnessMultiObjMin");
	lFactory.aliasAllocator("Beagle::EMO::NPGA2Op", "NPGA2Op");
	lFactory.aliasAllocator("Beagle::EMO::NSGA2Op", "NSGA2Op");
	lFactory.aliasAllocator("Beagle::EMO::PackageMultiObj", "PackageMultiObj");
	lFactory.aliasAllocator("Beagle::EMO::ParetoFrontCalculateOp", "ParetoFrontCalculateOp");
	lFactory.aliasAllocator("Beagle::EMO::ParetoFrontHOF", "ParetoFrontHOF");
	lFactory.aliasAllocator("Beagle::EMO::StatsCalcFitnessMultiObjOp", "StatsCalcFitnessMultiObjOp");

	// Set some basic concept-type associations in factory
	lFactory.setConcept("Algorithm", "AlgoNSGA2");
	lFactory.setConcept("Fitness", "FitnessMultiObj");
	lFactory.setConcept("HallOfFame", "ParetoFrontHOF");
	lFactory.setConcept("StatsCalculateOp", "StatsCalcFitnessMultiObjOp");
	lFactory.setConcept("SelectionOp", "SelectTournamentOp");

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Lists the packages this package depends on.
 *  \return A bag holding a new Beagle::EC::Package.
 */
PackageAbstract::Bag EMO::PackageMultiObj::listDependencies(void)
{
	Beagle_StackTraceBeginM();
	PackageAbstract::Bag lDependencies;
	lDependencies.push_back(new EC::Package());
	return lDependencies;
	Beagle_StackTraceEndM();
}
