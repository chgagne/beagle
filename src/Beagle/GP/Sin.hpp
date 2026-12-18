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
 *  \file   Beagle/GP/Sin.hpp
 *  \brief  Definition of the class GP::Sin.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::Sin, the sine primitive.
 */

#ifndef Beagle_GP_Sin_hpp
#define Beagle_GP_Sin_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/Double.hpp"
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
 *  \class Sin Beagle/GP/Sin.hpp "Beagle/GP/Sin.hpp"
 *  \brief Sine of one Double value, in radians: \f$\sin a\f$.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup MathPrimit
 *
 *  A primitive of one argument, named `SIN` by default. It evaluates its child
 *  into the result and replaces it by its sine (`std::sin`); for a finite argument
 *  the value is in [-1, 1]. With RTTI, the argument and the value are
 *  Beagle::Double. Used by the symbreg example. The default deparse() of
 *  Beagle::GP::Primitive writes it as `SIN(a)`.
 *
 *  \sa Beagle::GP::Cos
 */
class Sin : public Primitive
{

public:

	//! GP::Sin allocator type.
	typedef AllocatorT<Sin, Primitive::Alloc>
		Alloc;
	//! GP::Sin handle type.
	typedef PointerT<Sin, Primitive::Handle>
		Handle;
	//! GP::Sin bag type.
	typedef ContainerT<Sin, Primitive::Bag>
		Bag;

	explicit Sin(std::string inName = "SIN");
	//! Destructor.
	virtual ~Sin()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual void execute(GP::Datum& outResult, GP::Context& ioContext);
};

}
}


#endif // Beagle_GP_Sin_hpp
