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
 *  \file   beagle/Distrib/Master/AlgoCruncher.hpp
 *  \brief  Definition of the class Distrib::Master::AlgoCruncher.
 *  \author Christian Gagne
 *  $Revision: 1.1 $
 *  $Date: 2007/08/08 14:51:33 $
 */

#ifndef Beagle_Distrib_Master_AlgoCruncher_hpp
#define Beagle_Distrib_Master_AlgoCruncher_hpp

#include <map>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Algorithm.hpp"


namespace Beagle
{

namespace Distrib
{

namespace Master
{


/*!
 *  \class AlgoCruncher beagle/AlgoCruncher.hpp "beagle/AlgoCruncher.hpp"
 *  \brief Algorithm for master-slave crunchers (clients evaluating fitnesses).
 *  \ingroup DBMS
 */
class AlgoCruncher : public Algorithm
{

public:

	//! AlgoCruncher allocator type.
	typedef AllocatorT< AlgoCruncher, Algorithm::Alloc > Alloc;
	//! AlgoCruncher handle type.
	typedef PointerT< AlgoCruncher, Algorithm::Handle > Handle;
	//! AlgoCruncher bag type.
	typedef ContainerT< AlgoCruncher, Algorithm::Bag > Bag;

	AlgoCruncher(void);

	virtual void configure(Evolver& ioEvolver, System& ioSystem);

};

}
}
}

#endif // Beagle_Distrib_Master_AlgoCruncher_hpp
