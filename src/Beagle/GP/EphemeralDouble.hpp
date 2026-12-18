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
 *  \file   Beagle/GP/EphemeralDouble.hpp
 *  \brief  Definition of the class GP::EphemeralDouble.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::EphemeralDouble, the ephemeral random constant drawn
 *  uniformly in [-1, 1).
 */

#ifndef Beagle_GP_EphemeralDouble_hpp
#define Beagle_GP_EphemeralDouble_hpp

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
#include "Beagle/GP/EphemeralT.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class EphemeralDouble Beagle/GP/EphemeralDouble.hpp "Beagle/GP/EphemeralDouble.hpp"
 *  \brief Ephemeral random constant: a Double drawn uniformly in [-1, 1) when the
 *    node is created.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup FunctPrimit
 *
 *  An ephemeral random constant (Koza, 1992) is a terminal whose value is drawn
 *  once, when the node is created, and then stays with the node. The instance put
 *  in a primitive set has no value and is a generator: when an operator places it
 *  in a tree, Beagle::GP::EphemeralT::giveReference() calls generate(), which
 *  draws a value with the system's randomizer and returns a new EphemeralDouble
 *  holding it. Executing the node returns its value. The rest of the behaviour
 *  comes from Beagle::GP::EphemeralT.
 *
 *  The default name is `E`; the primitive super set predefines it under that
 *  name, and the symbreg and coev_symbreg examples insert it in their primitive
 *  sets. A node is written with its value, at full precision:
 *  \code{.xml}
 *  <E value="0.57033052993938327"/>
 *  \endcode
 *  Reading a tree restores the value without moving the randomizer (see
 *  Beagle::GP::Tree). The value of an existing node is changed only by a mutation
 *  such as Beagle::GP::MutationEphemeralDoubleOp.
 *
 *  \sa Beagle::GP::EphemeralT, Beagle::GP::MutationEphemeralDoubleOp
 */
class EphemeralDouble : public EphemeralT<Double>
{

public:

	//! GP::EphemeralDouble allocator type.
	typedef AllocatorT<EphemeralDouble, EphemeralT<Double>::Alloc>
		Alloc;
	//! GP::EphemeralDouble handle type.
	typedef PointerT<EphemeralDouble, EphemeralT<Double>::Handle>
		Handle;
	//! GP::EphemeralDouble bag type.
	typedef ContainerT<EphemeralDouble, EphemeralT<Double>::Bag>
		Bag;

	explicit EphemeralDouble(Double::Handle inValue = NULL, std::string inName = "E");
	//! Destructor.
	virtual ~EphemeralDouble()
	{ }

	virtual GP::Primitive::Handle generate(std::string inName, GP::Context& ioContext);
};

}
}


#endif // Beagle_GP_EphemeralDouble_hpp
