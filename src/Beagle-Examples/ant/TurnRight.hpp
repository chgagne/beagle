/*
 *  Artifical ant (ant)
 *  Copyright (C) 2006-2026 by Christian Gagne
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
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   ant/TurnRight.hpp
 *  \brief  Definition of the class TurnRight.
 *  \author Christian Gagne <cgagne@gmail.com>
 *
 *  Declares TurnRight, the `R` primitive of the artificial ant example.
 */

#ifndef TurnRight_hpp
#define TurnRight_hpp

#include "Beagle/GP.hpp"
#include <string>


/*!
 *  \class TurnRight TurnRight.hpp "TurnRight.hpp"
 *  \brief Terminal `R`: turns the ant 90 degrees clockwise.
 *  \ingroup Ant
 *
 *  A terminal (no argument) that acts on the AntSimulator passed as the datum.
 *  It uses one action of the budget and does not move the ant.
 */
class TurnRight : public Beagle::GP::Primitive
{

public:

	//! TurnRight allocator type.
	typedef Beagle::AllocatorT<TurnRight, Beagle::GP::Primitive::Alloc>
		Alloc;
	//! TurnRight handle type.
	typedef Beagle::PointerT<TurnRight, Beagle::GP::Primitive::Handle>
		Handle;
	//! TurnRight bag type.
	typedef Beagle::ContainerT<TurnRight, Beagle::GP::Primitive::Bag>
		Bag;

	explicit TurnRight();
	//! Destructor.
	virtual ~TurnRight()
	{ }

	virtual void execute(Beagle::GP::Datum& outDatum, Beagle::GP::Context& ioContext);
};


#endif // TurnRight_hpp
