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
 *  \file   beagle/HPC/PackageBase.hpp
 *  \brief  Definition of the class HPC::PackageBase.
 *  \author Christian Gagne
 *  $Revision: 1.2 $
 *  $Date: 2007/08/08 19:26:34 $
 */

#ifndef Beagle_HPC_PackageBase_hpp
#define Beagle_HPC_PackageBase_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Core/Evolver.hpp"
#include "Beagle/Core/Package.hpp"


namespace Beagle
{

namespace HPC
{

/*!
 *  \class Beagle::HPC::PackageBase beagle/HPC/PackageBase.hpp "beagle/HPC/PackageBase.hpp"
 *  \brief Package for adding objects related to real-valued HPC.
 *  \ingroup GA
 *  \ingroup HPC
 */
class PackageBase : public Package
{

public:

	//! HPC::PackageBase allocator type.
	typedef AllocatorT< PackageBase, Package::Alloc > Alloc;
	//! HPC::PackageBase handle type.
	typedef PointerT< PackageBase, Package::Handle > Handle;
	//! HPC::PackageBase bag type.
	typedef ContainerT< PackageBase, Package::Bag > Bag;

	explicit PackageBase();

	virtual void          configure(System& ioSystem);
	virtual Package::Bag  listDependencies(void);

protected:


};

}
}

#endif // Beagle_HPC_PackageBase_hpp
