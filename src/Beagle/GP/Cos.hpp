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
 *  \file   Beagle/GP/Cos.hpp
 *  \brief  Definition of the class GP::Cos.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::Cos, the cosine primitive.
 */

#ifndef Beagle_GP_Cos_hpp
#define Beagle_GP_Cos_hpp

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
 *  \class Cos Beagle/GP/Cos.hpp "Beagle/GP/Cos.hpp"
 *  \brief Cosine of one Double value, in radians: \f$\cos a\f$.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup MathPrimit
 *
 *  A primitive of one argument, named `COS` by default. It evaluates its child
 *  into the result and replaces it by its cosine (`cos` of the C library); for a
 *  finite argument the value is in [-1, 1]. With RTTI, the argument and the
 *  value are Beagle::Double. Used by the symbreg example. The default
 *  deparse() of Beagle::GP::Primitive writes it as `COS(a)`.
 *
 *  \sa Beagle::GP::Sin
 */
class Cos : public Primitive
{

public:

	//! GP::Cos allocator type.
	typedef AllocatorT<Cos, Primitive::Alloc>
		Alloc;
	//! GP::Cos handle type.
	typedef PointerT<Cos, Primitive::Handle>
		Handle;
	//! GP::Cos bag type.
	typedef ContainerT<Cos, Primitive::Bag>
		Bag;

	explicit Cos(std::string inName = "COS");
	//! Destructor.
	virtual ~Cos()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual void execute(GP::Datum& outResult, GP::Context& ioContext);
};

}
}


#endif // Beagle_GP_Cos_hpp
