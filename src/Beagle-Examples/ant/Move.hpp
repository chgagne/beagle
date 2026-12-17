/*
 *  Artifical ant (ant)
 *  Copyright (C) 2006-2026 by Christian Gagne
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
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
 *  \file   ant/Move.hpp
 *  \brief  Definition of the class Move.
 *  \author Christian Gagne <cgagne@gmail.com>
 *
 *  Declares Move, the `M` primitive of the artificial ant example.
 */

#ifndef Move_hpp
#define Move_hpp

#include "Beagle/GP.hpp"
#include <string>


/*!
 *  \class Move Move.hpp "Move.hpp"
 *  \brief Terminal `M`: moves the ant one cell forward, eating the food there.
 *  \ingroup Ant
 *
 *  A terminal (no argument) that acts on the AntSimulator passed as the datum
 *  instead of returning a value. It uses one action of the budget.
 */
class Move : public Beagle::GP::Primitive
{

public:

	//! Move allocator type.
	typedef Beagle::AllocatorT<Move, Beagle::GP::Primitive::Alloc>
		Alloc;
	//! Move handle type.
	typedef Beagle::PointerT<Move, Beagle::GP::Primitive::Handle>
		Handle;
	//! Move bag type.
	typedef Beagle::ContainerT<Move, Beagle::GP::Primitive::Bag>
		Bag;

	explicit Move();
	//! Destructor.
	virtual ~Move()
	{ }

	virtual void execute(Beagle::GP::Datum& outDatum, Beagle::GP::Context& ioContext);
};


#endif // Move_hpp
