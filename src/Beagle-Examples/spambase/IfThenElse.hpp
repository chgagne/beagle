/*
 *  SPAM e-mail database (spambase):
 *  Machine learning using strongly-typed GP with Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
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
 *  \file   Beagle-Examples/spambase/IfThenElse.hpp
 *  \brief  Definition of the class IfThenElse.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares IfThenElse, the strongly-typed if-then-else primitive of the
 *  spambase example.
 */

#ifndef IfThenElse_hpp
#define IfThenElse_hpp

#include "Beagle/GP.hpp"
#include <string>

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI


/*!
 *  \class IfThenElse IfThenElse.hpp "IfThenElse.hpp"
 *  \brief Primitive `IF`: returns its 2nd argument (Double) if its 1st (Bool) is
 *    true, its 3rd (Double) otherwise.
 *  \ingroup Spambase
 *
 *  The typed counterpart of the multiplexer's IfBoolean: the condition is a Bool
 *  and the two branches and the result are Double, as getArgType() and
 *  getReturnType() declare for the constrained operators. execute() evaluates
 *  the condition, then only the branch it selects. The library's
 *  Beagle::GP::IfThenElseT provides the same primitive for any pair of types.
 *
 *  \par Threading and life cycle
 *  The primitive has no state, so it may run in several OpenMP threads at once.
 */
class IfThenElse : public Beagle::GP::Primitive
{

public:

	//! IfThenElse allocator type.
	typedef Beagle::AllocatorT<IfThenElse, Beagle::GP::Primitive::Alloc>
		Alloc;
	//! IfThenElse handle type.
	typedef Beagle::PointerT<IfThenElse, Beagle::GP::Primitive::Handle>
		Handle;
	//! IfThenElse bag type.
	typedef Beagle::ContainerT<IfThenElse, Beagle::GP::Primitive::Bag>
		Bag;

	explicit IfThenElse();
	//! Destructs the primitive.
	virtual ~IfThenElse()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, Beagle::GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(Beagle::GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual void execute(Beagle::GP::Datum& outDatum, Beagle::GP::Context& ioContext);
};


#endif // IfThenElse_hpp
