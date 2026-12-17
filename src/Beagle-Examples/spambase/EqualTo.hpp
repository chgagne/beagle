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
 *  \file   Beagle-Examples/spambase/EqualTo.hpp
 *  \brief  Definition of the class EqualTo.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares EqualTo, the strongly-typed equality test primitive of the spambase example.
 */

#ifndef EqualTo_hpp
#define EqualTo_hpp

#include "Beagle/GP.hpp"
#include <string>

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI


/*!
 *  \class EqualTo EqualTo.hpp "EqualTo.hpp"
 *  \brief Primitive `EQ`: true if its two Double arguments are equal.
 *  \ingroup Spambase
 *
 *  A strongly-typed primitive whose argument type (Double) differs from its
 *  result type (Bool). It overrides getArgType() and getReturnType(), which the
 *  constrained operators of the STGP library call (through
 *  Beagle::GP::Primitive::validate()) to place only Double subtrees under it and
 *  to put it only where a Bool is expected. execute() evaluates both arguments
 *  (getArguments()) and compares them with `==`, an exact comparison: two values
 *  computed differently are rarely equal, so the primitive is mostly true when
 *  both arguments come from the same terminals.
 *
 *  \par Threading and life cycle
 *  The primitive has no state, so it may run in several OpenMP threads at once.
 */
class EqualTo : public Beagle::GP::Primitive
{

public:

	//! EqualTo allocator type.
	typedef Beagle::AllocatorT<EqualTo, Beagle::GP::Primitive::Alloc>
		Alloc;
	//! EqualTo handle type.
	typedef Beagle::PointerT<EqualTo, Beagle::GP::Primitive::Handle>
		Handle;
	//! EqualTo bag type.
	typedef Beagle::ContainerT<EqualTo, Beagle::GP::Primitive::Bag>
		Bag;

	explicit EqualTo();
	//! Destructs the primitive.
	virtual ~EqualTo()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, Beagle::GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(Beagle::GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual void execute(Beagle::GP::Datum& outDatum, Beagle::GP::Context& ioContext);
};


#endif // EqualTo_hpp
