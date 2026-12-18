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
 *  \file   beagle/Distrib/Island/PackageTCPIP.hpp
 *  \brief  Definition of the class Distrib::Island::PackageTCPIP.
 *  \author Christian Gagne
 *  $Revision: 1.1 $
 *  $Date: 2007/08/08 14:51:31 $
 */

#ifndef Beagle_Distrib_Island_PackageTCPIP_hpp
#define Beagle_Distrib_Island_PackageTCPIP_hpp

#include <map>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Core/Evolver.hpp"
#include "Beagle/Core/Package.hpp"


namespace Beagle
{

namespace Distrib
{

namespace Island
{

/*!
 *  \class Distrib::Island::PackageTCPIP beagle/Distrib/Island/PackageTCPIP.hpp
 *    "beagle/Distrib/Island/PackageTCPIP.hpp"
 *  \brief Package for adding objects related to island-model TCP/IP distribution.
 *  \ingroup DBIM
 */
class PackageTCPIP : public PackageAbstract
{

public:

	//! Distrib::Island::PackageTCPIP allocator type.
	typedef AllocatorT< PackageTCPIP, PackageAbstract::Alloc > Alloc;
	//! Distrib::Island::PackageTCPIP handle type.
	typedef PointerT< PackageTCPIP, PackageAbstract::Handle > Handle;
	//! Distrib::Island::PackageTCPIP bag type.
	typedef ContainerT< PackageTCPIP, PackageAbstract::Bag > Bag;

	PackageTCPIP(void);

	virtual void                  configure(System& ioSystem);
	virtual PackageAbstract::Bag  listDependencies(void);

};

}
}
}

#endif // Beagle_Distrib_Island_PackageTCPIP_hpp
