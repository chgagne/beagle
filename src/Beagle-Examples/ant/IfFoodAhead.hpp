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
 *  \file   ant/IfFoodAhead.hpp
 *  \brief  Definition of the class IfFoodAhead.
 *  \author Christian Gagne <cgagne@gmail.com>
 *
 *  Declares IfFoodAhead, the `IFA` primitive of the artificial ant example.
 */

#ifndef IfFoodAhead_hpp
#define IfFoodAhead_hpp

#include "Beagle/GP.hpp"
#include <string>


/*!
 *  \class IfFoodAhead IfFoodAhead.hpp "IfFoodAhead.hpp"
 *  \brief Primitive `IFA`: runs its first argument if food is ahead of the ant, its second otherwise.
 *  \ingroup Ant
 *
 *  The only conditional of the ant's function set, and the only access the
 *  programs have to the trail: it calls AntSimulator::senseFood(), which costs
 *  no action, and runs one of its two subtrees. It shows how a GP primitive
 *  controls which of its arguments are evaluated: execute() calls
 *  get1stArgument() or get2ndArgument() (Beagle::GP::Primitive), each of which
 *  runs one subtree, so the other subtree is not run at all.
 *
 *  Like the other ant primitives, it derives directly from
 *  Beagle::GP::Primitive, gives its name and number of arguments to the
 *  constructor, and overrides execute() only.
 */
class IfFoodAhead : public Beagle::GP::Primitive
{

public:

	//! IfFoodAhead allocator type.
	typedef Beagle::AllocatorT<IfFoodAhead, Beagle::GP::Primitive::Alloc>
		Alloc;
	//! IfFoodAhead handle type.
	typedef Beagle::PointerT<IfFoodAhead, Beagle::GP::Primitive::Handle>
		Handle;
	//! IfFoodAhead bag type.
	typedef Beagle::ContainerT<IfFoodAhead, Beagle::GP::Primitive::Bag>
		Bag;

	explicit IfFoodAhead();
	//! Destructor.
	virtual ~IfFoodAhead()
	{ }

	virtual void execute(Beagle::GP::Datum& outDatum, Beagle::GP::Context& ioContext);
};


#endif // IfFoodAhead_hpp
