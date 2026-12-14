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
 *  \file   Beagle/Island/Package.hpp
 *  \brief  Definition of the class Island::Package.
 *  \author Christian Gagne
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
 *  \brief Package of the island-model operators.
 *  \ingroup Island
 *
 *  Registers the operators under their class names
 *  (Beagle::Island::TransportSendOp, ...) and short names
 *  (Island-TransportSendOp, ...); the 2007 names (DBIM-TransportSendOp, ...)
 *  are kept as legacy names of the short names. Adds a TransportComponent
 *  ("Island-TransportComponent") to the System if there is none. The
 *  transport (a Communications component) is added by the program; the
 *  in-process one, CommunicationsLocal, needs a LocalNetwork and is not in
 *  the Factory; the MPI one, CommunicationsMPI, is added by PackageMPI
 *  (library Beagle::IslandMPI).
 */
class Package : public Beagle::PackageAbstract
{

public:

	//! Island::Package allocator type.
	typedef AllocatorT< Package, Beagle::PackageAbstract::Alloc > Alloc;
	//! Island::Package handle type.
	typedef PointerT< Package, Beagle::PackageAbstract::Handle > Handle;
	//! Island::Package bag type.
	typedef ContainerT< Package, Beagle::PackageAbstract::Bag > Bag;

	Package(void);
	virtual ~Package()
	{ }

	virtual void                  configure(System& ioSystem);
	virtual PackageAbstract::Bag  listDependencies(void);

};

} // End of namespace Beagle::Island
} // End of namespace Beagle

#endif // Beagle_Island_Package_hpp
