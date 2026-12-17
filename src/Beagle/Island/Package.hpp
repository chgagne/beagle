/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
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
 *  \file   Beagle/Island/Package.hpp
 *  \brief  Definition of the class Island::Package.
 *  \author Christian Gagne
 *
 *  Declares Beagle::Island::Package, which configures a System for the island model.
 */

#ifndef Beagle_Island_Package_hpp
#define Beagle_Island_Package_hpp

#include <string>

#include "Beagle/Core.hpp"


namespace Beagle
{
namespace Island
{

/*!
 *  \class Package Beagle/Island/Package.hpp "Beagle/Island/Package.hpp"
 *  \brief Package of the island-model operators and of the TransportComponent.
 *  \ingroup Island
 *
 *  Added to each island's System (System::addPackage()); depends on
 *  Beagle::EC::Package, which System adds first. configure() puts in the
 *  Factory, under their class names and short names:
 *  | Class name | Short name | Legacy (2007) name |
 *  |---|---|---|
 *  | Beagle::Island::CommunicationsOp | Island-CommunicationsOp | DBIM-CommunicationsOp |
 *  | Beagle::Island::Package | Island-Package | DBIM-Package |
 *  | Beagle::Island::TermReceiveOp | Island-TermReceiveOp | DBIM-TermReceiveOp |
 *  | Beagle::Island::TermSendOp | Island-TermSendOp | DBIM-TermSendOp |
 *  | Beagle::Island::TransportComponent | Island-TransportComponent | |
 *  | Beagle::Island::TransportReceiveOp | Island-TransportReceiveOp | DBIM-TransportReceiveOp |
 *  | Beagle::Island::TransportSendOp | Island-TransportSendOp | DBIM-TransportSendOp |
 *  The legacy names resolve to the short names, so an operator read under
 *  its 2007 name gets the name that the other operators use as default
 *  recipient; the Factory logs a deprecation notice once. It also adds a
 *  TransportComponent named "Island-TransportComponent" to the System if
 *  there is none.
 *
 *  It adds no transport: the program adds one (a Communications component
 *  named "Island-Communications"). The in-process one, CommunicationsLocal,
 *  needs a LocalNetwork and is not in the Factory; the MPI one,
 *  CommunicationsMPI, is added by Island::PackageMPI (library
 *  Beagle::IslandMPI).
 *
 *  \sa PackageMPI
 */
class Package : public Beagle::PackageAbstract
{

public:

	//! Island::Package allocator type.
	typedef AllocatorT<Package, Beagle::PackageAbstract::Alloc> Alloc;
	//! Island::Package handle type.
	typedef PointerT<Package, Beagle::PackageAbstract::Handle> Handle;
	//! Island::Package bag type.
	typedef ContainerT<Package, Beagle::PackageAbstract::Bag> Bag;

	Package(void);
	//! Destructor.
	virtual ~Package()
	{ }

	virtual void                 configure(System& ioSystem);
	virtual PackageAbstract::Bag listDependencies(void);
};

} // End of namespace Beagle::Island
} // End of namespace Beagle

#endif // Beagle_Island_Package_hpp
