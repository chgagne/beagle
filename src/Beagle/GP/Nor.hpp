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
 *  \file   Beagle/GP/Nor.hpp
 *  \brief  Definition of the class GP::Nor.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::Nor, the Boolean NOR primitive.
 */

#ifndef Beagle_GP_Nor_hpp
#define Beagle_GP_Nor_hpp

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
 *  \class Nor Beagle/GP/Nor.hpp "Beagle/GP/Nor.hpp"
 *  \brief Logical NOR of two Bool values: \f$\lnot(a \lor b)\f$.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup BoolPrimit
 *
 *  A primitive of two arguments, named `NOR` by default. It evaluates both
 *  children, the first into the result, even when the first is true. With RTTI,
 *  both arguments and the value are Beagle::Bool. Used by the parity example.
 *
 *  \sa Beagle::GP::Or, Beagle::GP::BitwiseNor
 */
class Nor : public Primitive
{

public:

	//! GP::Nor allocator type.
	typedef AllocatorT<Nor, Primitive::Alloc>
		Alloc;
	//! GP::Nor handle type.
	typedef PointerT<Nor, Primitive::Handle>
		Handle;
	//! GP::Nor bag type.
	typedef ContainerT<Nor, Primitive::Bag>
		Bag;

	explicit Nor(std::string inName = "NOR");
	//! Destructor.
	virtual ~Nor()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual void execute(GP::Datum& outResult, GP::Context& ioContext);
};

}
}


#endif // Beagle_GP_Nor_hpp
