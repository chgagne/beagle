/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2007 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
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
 *  \brief Construct package with island-model distribution basic objects.
 */
Island::Package::Package() :
		PackageAbstract("Island-Package")
{ }


/*!
 *  \brief Configure system by adding necessary components into it.
 *  \param ioSystem System to configure.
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
 *  \brief List packages which current package depends.
 *  \return Bag with the packages instanciation on which current package depends.
 *
 *  Island::Package depends on EC::Package.
 */
PackageAbstract::Bag Island::Package::listDependencies(void)
{
	Beagle_StackTraceBeginM();
	PackageAbstract::Bag lDependencies;
	lDependencies.push_back(new EC::Package());
	return lDependencies;
	Beagle_StackTraceEndM();
}
