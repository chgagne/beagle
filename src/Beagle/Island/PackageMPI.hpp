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
 *  \file   Beagle/Island/PackageMPI.hpp
 *  \brief  Definition of the class Island::PackageMPI.
 */

#ifndef Beagle_Island_PackageMPI_hpp
#define Beagle_Island_PackageMPI_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{
namespace Island
{

/*!
 *  \class PackageMPI Beagle/Island/PackageMPI.hpp "Beagle/Island/PackageMPI.hpp"
 *  \brief Package of the MPI island transport (library Beagle::IslandMPI).
 *  \ingroup Island
 *
 *  Adds Island::Package, puts CommunicationsMPI in the Factory
 *  (Beagle::Island::CommunicationsMPI, short name Island-CommunicationsMPI)
 *  and adds a CommunicationsMPI component named "Island-Communications" to
 *  the System if it has no component of that name. The addresses then come
 *  from the configuration file (see CommunicationsMPI).
 */
class PackageMPI : public Beagle::PackageAbstract
{

public:

	//! Island::PackageMPI allocator type.
	typedef AllocatorT< PackageMPI, Beagle::PackageAbstract::Alloc > Alloc;
	//! Island::PackageMPI handle type.
	typedef PointerT< PackageMPI, Beagle::PackageAbstract::Handle > Handle;
	//! Island::PackageMPI bag type.
	typedef ContainerT< PackageMPI, Beagle::PackageAbstract::Bag > Bag;

	PackageMPI(void);
	virtual ~PackageMPI()
	{ }

	virtual void                  configure(System& ioSystem);
	virtual PackageAbstract::Bag  listDependencies(void);

};

} // End of namespace Beagle::Island
} // End of namespace Beagle

#endif // Beagle_Island_PackageMPI_hpp
