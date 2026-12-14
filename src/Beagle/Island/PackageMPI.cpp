/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2010 by Christian Gagne and Marc Parizeau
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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */


/*!
 *  \file   Beagle/Island/PackageMPI.cpp
 *  \brief  Source code of class Island::PackageMPI.
 */

#include "Beagle/IslandMPI.hpp"

using namespace Beagle;


/*!
 *  \brief Construct the package of the MPI island transport.
 */
Island::PackageMPI::PackageMPI() :
		PackageAbstract("Island-PackageMPI")
{ }


/*!
 *  \brief Put CommunicationsMPI in the Factory and add one to the System if it has no transport.
 *  \param ioSystem System to configure.
 */
void Island::PackageMPI::configure(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Factory& lFactory = ioSystem.getFactory();
	lFactory.insertAllocator("Beagle::Island::CommunicationsMPI", new Island::CommunicationsMPI::Alloc);
	lFactory.insertAllocator("Beagle::Island::PackageMPI", new Island::PackageMPI::Alloc);
	lFactory.aliasAllocator("Beagle::Island::CommunicationsMPI", "Island-CommunicationsMPI");
	lFactory.aliasAllocator("Beagle::Island::PackageMPI", "Island-PackageMPI");
	if(ioSystem.haveComponent("Island-Communications") == NULL) {
		ioSystem.addComponent(new Island::CommunicationsMPI("Island-Communications"));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief List the packages this package depends on: Island::Package.
 */
PackageAbstract::Bag Island::PackageMPI::listDependencies(void)
{
	Beagle_StackTraceBeginM();
	PackageAbstract::Bag lDependencies;
	lDependencies.push_back(new Island::Package());
	return lDependencies;
	Beagle_StackTraceEndM();
}
