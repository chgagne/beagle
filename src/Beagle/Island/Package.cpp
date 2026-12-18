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
 *  \file   Beagle/Island/Package.cpp
 *  \brief  Source code of class Island::Package.
 *  \author Christian Gagne
 */

#include "Beagle/Island.hpp"

#include <string>

using namespace Beagle;


/*!
 *  \brief Constructs the package, named "Island-Package".
 */
Island::Package::Package() :
	PackageAbstract("Island-Package")
{ }


/*!
 *  \brief Puts the island-model classes in the Factory and adds the TransportComponent.
 *  \param ioSystem System to configure.
 *
 *  See the class description for the names registered.
 */
void Island::Package::configure(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Factory& lFactory = ioSystem.getFactory();

	// Add available basic types to the factory
	lFactory.insertAllocator("Beagle::Island::CommunicationsOp", new Island::CommunicationsOp::Alloc);
	lFactory.insertAllocator("Beagle::Island::Package", new Island::Package::Alloc);
	lFactory.insertAllocator("Beagle::Island::TermReceiveOp", new Island::TermReceiveOp::Alloc);
	lFactory.insertAllocator("Beagle::Island::TermSendOp", new Island::TermSendOp::Alloc);
	lFactory.insertAllocator("Beagle::Island::TransportComponent", new Island::TransportComponent::Alloc);
	lFactory.insertAllocator("Beagle::Island::TransportReceiveOp", new Island::TransportReceiveOp::Alloc);
	lFactory.insertAllocator("Beagle::Island::TransportSendOp", new Island::TransportSendOp::Alloc);

	// Aliases to short name of operators
	lFactory.aliasAllocator("Beagle::Island::CommunicationsOp", "Island-CommunicationsOp");
	lFactory.aliasAllocator("Beagle::Island::Package", "Island-Package");
	lFactory.aliasAllocator("Beagle::Island::TermReceiveOp", "Island-TermReceiveOp");
	lFactory.aliasAllocator("Beagle::Island::TermSendOp", "Island-TermSendOp");
	lFactory.aliasAllocator("Beagle::Island::TransportComponent", "Island-TransportComponent");
	lFactory.aliasAllocator("Beagle::Island::TransportReceiveOp", "Island-TransportReceiveOp");
	lFactory.aliasAllocator("Beagle::Island::TransportSendOp", "Island-TransportSendOp");

	// The 2007 names (never released) resolve to the short names, so that an
	// operator read under its old name gets the name the other operators use
	// as default recipient.
	lFactory.aliasLegacyAllocator("Island-CommunicationsOp", "DBIM-CommunicationsOp");
	lFactory.aliasLegacyAllocator("Island-Package", "DBIM-Package");
	lFactory.aliasLegacyAllocator("Island-TermReceiveOp", "DBIM-TermReceiveOp");
	lFactory.aliasLegacyAllocator("Island-TermSendOp", "DBIM-TermSendOp");
	lFactory.aliasLegacyAllocator("Island-TransportReceiveOp", "DBIM-TransportReceiveOp");
	lFactory.aliasLegacyAllocator("Island-TransportSendOp", "DBIM-TransportSendOp");

	// Add transport components
	if(ioSystem.haveComponent("Island-TransportComponent") == NULL) {
		ioSystem.addComponent(new Island::TransportComponent);
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Lists the packages this package depends on.
 *  \return A bag holding a new Beagle::EC::Package.
 */
PackageAbstract::Bag Island::Package::listDependencies(void)
{
	Beagle_StackTraceBeginM();
	PackageAbstract::Bag lDependencies;
	lDependencies.push_back(new EC::Package());
	return lDependencies;
	Beagle_StackTraceEndM();
}
