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
 *  \file   Beagle/GP/Not.hpp
 *  \brief  Definition of the class GP::Not.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::Not, the Boolean NOT primitive.
 */

#ifndef Beagle_GP_Not_hpp
#define Beagle_GP_Not_hpp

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
 *  \class Not Beagle/GP/Not.hpp "Beagle/GP/Not.hpp"
 *  \brief Logical negation of a Bool value: \f$\lnot a\f$.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup BoolPrimit
 *
 *  A primitive of one argument, named `NOT` by default. It evaluates its child
 *  into the result and negates it. With RTTI, the argument and the value are
 *  Beagle::Bool. Used by the multiplexer and spambase examples.
 *
 *  \sa Beagle::GP::Nand, Beagle::GP::BitwiseNot
 */
class Not : public Primitive
{

public:

	//! GP::Not allocator type.
	typedef AllocatorT<Not, Primitive::Alloc>
		Alloc;
	//! GP::Not handle type.
	typedef PointerT<Not, Primitive::Handle>
		Handle;
	//! GP::Not bag type.
	typedef ContainerT<Not, Primitive::Bag>
		Bag;

	explicit Not(std::string inName = "NOT");
	//! Destructor.
	virtual ~Not()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual void execute(GP::Datum& outResult, GP::Context& ioContext);
};

}
}


#endif // Beagle_GP_Not_hpp
