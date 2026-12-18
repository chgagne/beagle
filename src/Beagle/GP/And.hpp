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
 *  \file   Beagle/GP/And.hpp
 *  \brief  Definition of the class GP::And.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::And, the Boolean AND primitive. Also defines the
 *  documentation group BoolPrimit.
 */

/*!
 *  \defgroup BoolPrimit Boolean GP Primitives
 *  \ingroup Primit
 *  \brief Logical operations on Bool values, for Boolean problems (parity,
 *    multiplexer) and for conditions.
 *
 *  The group holds Beagle::GP::And, Beagle::GP::Or, Beagle::GP::Xor,
 *  Beagle::GP::Nand, Beagle::GP::Nor (two arguments) and Beagle::GP::Not (one
 *  argument). They take and return Beagle::Bool values; the primitives of two
 *  arguments always evaluate both children, the first one first, with no short
 *  circuit, so side effects of the children (in a simulation, for example) always
 *  take place. The primitive super set predefines them under the names `AND`,
 *  `OR`, `XOR`, `NAND`, `NOR` and `NOT`. Their bitwise counterparts on Int values,
 *  which evaluate many fitness cases at once, are in the group BitwisePrimit.
 */

#ifndef Beagle_GP_And_hpp
#define Beagle_GP_And_hpp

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
 *  \class And Beagle/GP/And.hpp "Beagle/GP/And.hpp"
 *  \brief Logical AND of two Bool values: \f$a \land b\f$.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup BoolPrimit
 *
 *  A primitive of two arguments, named `AND` by default. It evaluates both
 *  children, the first into the result, even when the first is false. With RTTI,
 *  both arguments and the value are Beagle::Bool. Used by the parity, multiplexer
 *  and spambase examples.
 *
 *  \sa Beagle::GP::Nand, Beagle::GP::BitwiseAnd
 */
class And : public Primitive
{

public:

	//! GP::And allocator type.
	typedef AllocatorT<And, Primitive::Alloc>
		Alloc;
	//! GP::And handle type.
	typedef PointerT<And, Primitive::Handle>
		Handle;
	//! GP::And bag type.
	typedef ContainerT<And, Primitive::Bag>
		Bag;

	explicit And(std::string inName = "AND");
	//! Destructor.
	virtual ~And()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual void execute(GP::Datum& outResult, GP::Context& ioContext);
};

}
}


#endif // Beagle_GP_And_hpp
