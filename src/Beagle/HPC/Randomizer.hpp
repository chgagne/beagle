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
 *  \file   beagle/HPC/Randomizer.hpp
 *  \brief  Definition of the class Randomizer.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.13 $
 *  $Date: 2007/08/08 19:26:45 $
 */

#ifndef Beagle_HPC_Randomizer_hpp
#define Beagle_HPC_Randomizer_hpp

#include "Beagle/Core.hpp"

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Component.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/ULong.hpp"


namespace Beagle
{
namespace HPC
{

/*!
 *  \class Randomizer beagle/HPC/Randomizer.hpp "beagle/HPC/Randomizer.hpp"
 *  \brief Random number generator class.
 *  \note The operator() allow compliance with the STL random number generator interface.
 *  \ingroup ECF
 *  \ingroup Sys
 *  \ingroup HPC
 *
 */
class Randomizer : public Beagle::Randomizer
{

public:

	//! Randomizer allocator type.
	typedef AllocatorT<HPC::Randomizer,Beagle::Randomizer::Alloc> Alloc;
	//! Randomizer handle type.
	typedef PointerT<HPC::Randomizer,Beagle::Randomizer::Handle> Handle;
	//! Randomizer bag type.
	typedef ContainerT<HPC::Randomizer,Beagle::Randomizer::Bag> Bag;

	Randomizer(unsigned long inSeed=0);
	virtual ~Randomizer() { }

	virtual void init(System& ioSystem);

};

}
}

#endif // Beagle_HPC_Randomizer_hpp
