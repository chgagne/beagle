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
 *  \file   Beagle/GP/Exp.hpp
 *  \brief  Definition of the class GP::Exp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::Exp, the protected exponential primitive.
 */

#ifndef Beagle_GP_Exp_hpp
#define Beagle_GP_Exp_hpp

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
 *  \class Exp Beagle/GP/Exp.hpp "Beagle/GP/Exp.hpp"
 *  \brief Protected exponential of one Double value: \f$e^a\f$, or 1 when \f$a \geq 80\f$.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup MathPrimit
 *
 *  A primitive of one argument, named `EXP` by default. It evaluates its child
 *  into the result and replaces it by
 *  \f[
 *    \mathrm{EXP}(a) = \left\{ \begin{array}{ll}
 *      e^a & \mbox{if } a < 80, \\
 *      1 & \mbox{otherwise.}
 *    \end{array} \right.
 *  \f]
 *  The bound keeps the value below \f$e^{80} \approx 5.5 \times 10^{34}\f$, so
 *  that it does not overflow to infinity and spread through the tree. A NaN
 *  argument fails the test and also gives 1. With RTTI, the argument and the
 *  value are Beagle::Double. The primitive super set predefines it under the
 *  name `EXP`. The default deparse() of Beagle::GP::Primitive writes it as
 *  `EXP(a)`, without the protection.
 *
 *  \sa Beagle::GP::Log
 */
class Exp : public Primitive
{

public:

	//! GP::Exp allocator type.
	typedef AllocatorT<Exp, Primitive::Alloc>
		Alloc;
	//! GP::Exp handle type.
	typedef PointerT<Exp, Primitive::Handle>
		Handle;
	//! GP::Exp bag type.
	typedef ContainerT<Exp, Primitive::Bag>
		Bag;

	explicit Exp(std::string inName = "EXP");
	//! Destructor.
	virtual ~Exp()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual void execute(GP::Datum& outResult, GP::Context& ioContext);
};

}
}


#endif // Beagle_GP_Exp_hpp
