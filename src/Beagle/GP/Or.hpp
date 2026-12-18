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
 *  \file   Beagle/GP/Or.hpp
 *  \brief  Definition of the class GP::Or.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::Or, the Boolean OR primitive.
 */

#ifndef Beagle_GP_Or_hpp
#define Beagle_GP_Or_hpp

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
 *  \class Or Beagle/GP/Or.hpp "Beagle/GP/Or.hpp"
 *  \brief Logical OR of two Bool values: \f$a \lor b\f$.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup BoolPrimit
 *
 *  A primitive of two arguments, named `OR` by default. It evaluates both
 *  children, the first into the result, even when the first is true. With RTTI,
 *  both arguments and the value are Beagle::Bool. Used by the parity,
 *  multiplexer and spambase examples.
 *
 *  \sa Beagle::GP::Nor, Beagle::GP::BitwiseOr
 */
class Or : public Primitive
{

public:

	//! GP::Or allocator type.
	typedef AllocatorT<Or, Primitive::Alloc>
		Alloc;
	//! GP::Or handle type.
	typedef PointerT<Or, Primitive::Handle>
		Handle;
	//! GP::Or bag type.
	typedef ContainerT<Or, Primitive::Bag>
		Bag;

	explicit Or(std::string inName = "OR");
	//! Destructor.
	virtual ~Or()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual void execute(GP::Datum& outResult, GP::Context& ioContext);
};

}
}


#endif // Beagle_GP_Or_hpp
