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
 *  \file   ant/Progn.hpp
 *  \brief  Definition of the class Progn.
 *  \author Christian Gagne <cgagne@gmail.com>
 *
 *  Declares Progn, the `P2` and `P3` primitives of the artificial ant example.
 */

#ifndef Progn_hpp
#define Progn_hpp

#include "Beagle/GP.hpp"
#include <string>


/*!
 *  \class Progn Progn.hpp "Progn.hpp"
 *  \brief Primitives `P2` and `P3`: run their arguments one after the other.
 *  \ingroup Ant
 *
 *  The sequence of Lisp's PROGN: the only way for an ant program to chain
 *  several actions. One class serves for any number of arguments; the name is
 *  `P` followed by that number, so the main routine inserts two instances,
 *  `Progn(2)` and `Progn(3)`, which are two distinct primitives of the set.
 *  The arguments are run left to right with the same datum, the AntSimulator,
 *  and the sequence stops as soon as the action budget is spent.
 */
class Progn : public Beagle::GP::Primitive
{

public:

	//! Progn allocator type.
	typedef Beagle::AllocatorT<Progn, Beagle::GP::Primitive::Alloc>
		Alloc;
	//! Progn handle type.
	typedef Beagle::PointerT<Progn, Beagle::GP::Primitive::Handle>
		Handle;
	//! Progn bag type.
	typedef Beagle::ContainerT<Progn, Beagle::GP::Primitive::Bag>
		Bag;

	explicit Progn(unsigned int inNbArguments = 2);
	//! Destructor.
	virtual ~Progn()
	{ }

	virtual void execute(Beagle::GP::Datum& outDatum, Beagle::GP::Context& ioContext);
};


#endif // Progn_hpp
