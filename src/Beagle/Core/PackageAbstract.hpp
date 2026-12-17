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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Core/PackageAbstract.hpp
 *  \brief  Definition of the class PackageAbstract.
 *  \author Christian Gagne
 *
 *  Declares Beagle::PackageAbstract, the interface of the packages that set up a
 *  system.
 */

#ifndef Beagle_Core_PackageAbstract_hpp
#define Beagle_Core_PackageAbstract_hpp

#include <map>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/System.hpp"


namespace Beagle
{

/*!
 *  \class PackageAbstract Beagle/Core/PackageAbstract.hpp "Beagle/Core/PackageAbstract.hpp"
 *  \brief Interface of a package: a named set of classes, concepts and components to install into a system.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  A package fills a Beagle::System with what a library or an application
 *  needs: allocators in the factory (under their full and short names),
 *  concepts (which class plays the role of "Genotype", "Fitness", and so on),
 *  default algorithms, components, and the legacy names and keys of earlier
 *  versions. Each library has one (Beagle::Package for Core, EC::Package,
 *  GP::Package, BitStr::Package...), and a program adds the one it needs before
 *  initializing the evolver:
 *  \code
 *  System::Handle lSystem = new System;
 *  lSystem->addPackage(new BitStr::Package(lNumberOfBits));
 *  \endcode
 *
 *  \par Installation
 *  Beagle::System::addPackage() installs a package as follows:
 *  1. If a package of the same name (getName()) is already installed, it does
 *     nothing: the name identifies a package, so each one is installed once
 *     even when several packages depend on it.
 *  2. It records the name, then installs each package returned by
 *     listDependencies(), in order, by the same procedure (depth first).
 *  3. It calls configure() on the package.
 *  A package therefore configures after the packages it depends on, and can
 *  override their concepts and settings. For example, BitStr::Package depends
 *  on EC::Package, which depends on Beagle::Package; Beagle::Package configures
 *  first.
 *
 *  \sa Beagle::Package, Beagle::System, Beagle::Factory
 */
class PackageAbstract : public NamedObject
{

public:

	//! PackageAbstract allocator type.
	typedef AbstractAllocT<PackageAbstract, NamedObject::Alloc> Alloc;
	//! PackageAbstract handle type.
	typedef PointerT<PackageAbstract, NamedObject::Handle> Handle;
	//! PackageAbstract bag type.
	typedef ContainerT<PackageAbstract, NamedObject::Bag> Bag;

	explicit PackageAbstract(std::string inName = "PackageAbstract");
	//! Destructor.
	virtual ~PackageAbstract()
	{ }

	/*!
	 *  \brief Installs the package's allocators, concepts and components into a system.
	 *  \param ioSystem System configured.
	 *
	 *  Called once by Beagle::System::addPackage(), after the dependencies are
	 *  configured.
	 */
	virtual void configure(System& ioSystem) = 0;

	/*!
	 *  \brief Returns new instances of the packages this package depends on.
	 *  \return The packages to install before this one, in installation order; an
	 *    empty bag if there are none.
	 */
	virtual ContainerT<PackageAbstract, NamedObject::Bag> listDependencies(void) = 0;
};

}

#endif // Beagle_Core_PackageAbstract_hpp
