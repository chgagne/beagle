/*
 *  Boolean 11-multiplexer (multiplexer)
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
 *  \file   Beagle-Examples/multiplexer/IfBoolean.hpp
 *  \brief  Definition of the class IfBoolean.
 *  \author Christian Gagne <cgagne@gmail.com>
 *
 *  Declares IfBoolean, the if-then-else primitive of the multiplexer example.
 */

#ifndef IfBoolean_hpp
#define IfBoolean_hpp

#include "Beagle/GP.hpp"
#include <string>


/*!
 *  \class IfBoolean IfBoolean.hpp "IfBoolean.hpp"
 *  \brief Boolean if-then-else primitive `IF`: returns its 2nd argument if its 1st
 *    is true, its 3rd otherwise.
 *  \ingroup Multiplexer
 *
 *  A user-defined GP function derives from Beagle::GP::Primitive, gives its arity
 *  and name to the base constructor (here 3 and `IF`), and implements execute().
 *  execute() computes its arguments on demand, by executing the corresponding
 *  child subtree (get1stArgument(), get2ndArgument(), ...), so a primitive
 *  evaluates only the arguments it needs: IF executes the condition and then
 *  one of the two branches, never both. All three arguments and the result are
 *  Beagle::Bool.
 *
 *  The class does not override getArgType() and getReturnType(), which the
 *  constrained (STGP) operators need to check types: it is meant for the plain GP
 *  operators of the multiplexer example. The library's Beagle::GP::IfThenElseT
 *  (`IFTEB` for Bool in the primitive super set) is a typed alternative.
 *
 *  \par Threading and life cycle
 *  The primitive has no state, so it may run in several OpenMP threads at once.
 */
class IfBoolean : public Beagle::GP::Primitive
{

public:

	//! IfBoolean allocator type.
	typedef Beagle::AllocatorT<IfBoolean, Beagle::GP::Primitive::Alloc>
		Alloc;
	//! IfBoolean handle type.
	typedef Beagle::PointerT<IfBoolean, Beagle::GP::Primitive::Handle>
		Handle;
	//! IfBoolean bag type.
	typedef Beagle::ContainerT<IfBoolean, Beagle::GP::Primitive::Bag>
		Bag;

	explicit IfBoolean();
	//! Destructs the primitive.
	virtual ~IfBoolean()
	{ }

	virtual void execute(Beagle::GP::Datum& outDatum, Beagle::GP::Context& ioContext);
};


#endif // IfBoolean_hpp
