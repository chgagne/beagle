/*
 *  SPAM e-mail database (spambase):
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
 *  \file   Beagle-Examples/spambase/LessThan.hpp
 *  \brief  Definition of the class LessThan.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares LessThan, the strongly-typed comparison primitive of the spambase example.
 */

#ifndef LessThan_hpp
#define LessThan_hpp

#include "Beagle/GP.hpp"
#include <string>

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI


/*!
 *  \class LessThan LessThan.hpp "LessThan.hpp"
 *  \brief Primitive `LT`: true if its first Double argument is less than its
 *    second.
 *  \ingroup Spambase
 *
 *  A strongly-typed primitive whose argument type (Double) differs from its
 *  result type (Bool). It overrides getArgType() and getReturnType(), which the
 *  constrained operators of the STGP library call (through
 *  Beagle::GP::Primitive::validate()) to place only Double subtrees under it and
 *  to put it only where a Bool is expected. execute() evaluates both arguments
 *  (getArguments()) and compares them.
 *
 *  \par Threading and life cycle
 *  The primitive has no state, so it may run in several OpenMP threads at once.
 */
class LessThan : public Beagle::GP::Primitive
{

public:

	//! LessThan allocator type.
	typedef Beagle::AllocatorT<LessThan, Beagle::GP::Primitive::Alloc>
		Alloc;
	//! LessThan handle type.
	typedef Beagle::PointerT<LessThan, Beagle::GP::Primitive::Handle>
		Handle;
	//! LessThan bag type.
	typedef Beagle::ContainerT<LessThan, Beagle::GP::Primitive::Bag>
		Bag;

	explicit LessThan();
	//! Destructs the primitive.
	virtual ~LessThan()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, Beagle::GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(Beagle::GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual void execute(Beagle::GP::Datum& outDatum, Beagle::GP::Context& ioContext);
};


#endif // LessThan_hpp
