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
 *  \file   Beagle/GP/BitwiseAnd.hpp
 *  \brief  Definition of the class GP::BitwiseAnd.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  \author Matthew Walker
 *
 *  Declares Beagle::GP::BitwiseAnd, the bitwise AND primitive on Int values.
 *  Also defines the documentation group BitwisePrimit.
 */

/*!
 *  \defgroup BitwisePrimit Bitwise GP Primitives
 *  \ingroup Primit
 *  \brief Boolean operations applied to every bit of Int values, to evaluate up
 *    to 32 fitness cases of a Boolean problem in one execution.
 *
 *  The primitives of this group take and return Beagle::Int values and apply the
 *  Boolean operation to each bit independently (C++ operators `&`, `|`, `^`, `~`
 *  on `int`). When bit \e k of every input holds the value of that input in
 *  fitness case \e k, bit \e k of the tree's value is the program's output for
 *  case \e k: one execution of the tree evaluates as many cases as `int` has bits
 *  (32 on the supported platforms). The `parity_fast` example uses this technique
 *  for the even-4 parity problem: it registers the six bitwise primitives under
 *  the names of the Boolean ones and builds its primitive set from `AND`, `OR`,
 *  `NAND` and `NOR`.
 *
 *  The primitive super set predefines `BITWISE-AND`, `BITWISE-OR`,
 *  `BITWISE-NAND`, `BITWISE-NOR`, `BITWISE-NOT` and `BITWISE-XOR`. Their Boolean
 *  counterparts on Beagle::Bool values are in the group BoolPrimit.
 */

#ifndef Beagle_GP_BitwiseAnd_hpp
#define Beagle_GP_BitwiseAnd_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/Bool.hpp"
#include "Beagle/GP/Primitive.hpp"
#include "Beagle/GP/PrimitiveInline.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Datum.hpp"

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI


namespace Beagle
{
namespace GP
{

/*!
 *  \class BitwiseAnd Beagle/GP/BitwiseAnd.hpp "Beagle/GP/BitwiseAnd.hpp"
 *  \brief Bitwise AND of two Int values: `a & b`.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup BitwisePrimit
 *
 *  A primitive of two arguments, named `BITWISE-AND` by default. It evaluates
 *  both children, the first into the result, and computes `a & b` on their `int`
 *  values. With RTTI, both arguments and the value are Beagle::Int. See the group
 *  BitwisePrimit for the use of bitwise primitives to evaluate several fitness
 *  cases at once.
 *
 *  \sa Beagle::GP::And
 */
class BitwiseAnd : public Primitive
{

public:

	//! GP::BitwiseAnd allocator type.
	typedef AllocatorT<BitwiseAnd, Primitive::Alloc>
		Alloc;
	//! GP::BitwiseAnd handle type.
	typedef PointerT<BitwiseAnd, Primitive::Handle>
		Handle;
	//! GP::BitwiseAnd bag type.
	typedef ContainerT<BitwiseAnd, Primitive::Bag>
		Bag;

	explicit BitwiseAnd(std::string inName = "BITWISE-AND");
	//! Destructor.
	virtual ~BitwiseAnd()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual void execute(GP::Datum& outResult, GP::Context& ioContext);
};

}
}


#endif // Beagle_GP_BitwiseAnd_hpp
