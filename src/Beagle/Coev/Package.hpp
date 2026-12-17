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
 *  \file   Beagle/Coev/Package.hpp
 *  \brief  Definition of the class Coev::Package.
 *  \author Christian Gagne
 *
 *  Declares Beagle::Coev::Package, the package that makes the co-evolution
 *  operators available to the factory of a System.
 */

#ifndef Beagle_Coev_Package_hpp
#define Beagle_Coev_Package_hpp

#include <map>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Core/Evolver.hpp"
#include "Beagle/Core/Package.hpp"


namespace Beagle
{

namespace Coev
{

/*!
 *  \class Package Beagle/Coev/Package.hpp "Beagle/Coev/Package.hpp"
 *  \brief Package of the co-evolution termination operator.
 *  \ingroup COEVF
 *
 *  Added to the System of each population of a co-evolution with
 *  Beagle::System::addPackage(). It depends on Beagle::EC::Package, which
 *  System::addPackage installs first. configure() adds to the factory the
 *  allocators of Coev::Package and Beagle::Coev::TermBroadcastOp, with the
 *  short names `Coev-Package` and `Coev-TermBroadcastOp`, so that
 *  configuration files can name `<Coev-TermBroadcastOp/>`.
 *
 *  The package does not add the other pieces of a co-evolution: the
 *  evaluation operators (Beagle::Coev::EvaluationOp is abstract; the program
 *  registers its own subclass, for example with System::setEvaluationOp) and
 *  the Beagle::Coev::Exchange, which the program creates with its trigger and
 *  adds with System::addComponent.
 *
 *  \sa Beagle::PackageAbstract
 */
class Package : public Beagle::PackageAbstract
{

public:

	//! Coev::Package allocator type.
	typedef AllocatorT<Package, Beagle::PackageAbstract::Alloc> Alloc;
	//! Coev::Package handle type.
	typedef PointerT<Package, Beagle::PackageAbstract::Handle> Handle;
	//! Coev::Package bag type.
	typedef ContainerT<Package, Beagle::PackageAbstract::Bag> Bag;

	Package(void);
	//! Destructor.
	virtual ~Package()
	{ }

	virtual void                 configure(System& ioSystem);
	virtual PackageAbstract::Bag listDependencies(void);
};

}
}

#endif // Beagle_Coev_Package_hpp
