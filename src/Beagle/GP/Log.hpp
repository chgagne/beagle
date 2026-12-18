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
 *  \file   Beagle/GP/Log.hpp
 *  \brief  Definition of the class GP::Log.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::Log, the protected natural logarithm primitive.
 */

#ifndef Beagle_GP_Log_hpp
#define Beagle_GP_Log_hpp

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
 *  \class Log Beagle/GP/Log.hpp "Beagle/GP/Log.hpp"
 *  \brief Protected natural logarithm of one Double value: \f$\ln |a|\f$, or 1 near 0.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup MathPrimit
 *
 *  A primitive of one argument, named `LOG` by default. It evaluates its child
 *  into the result and replaces it by the logarithm of its absolute value,
 *  protected near 0:
 *  \f[
 *    \mathrm{LOG}(a) = \left\{ \begin{array}{ll}
 *      \ln |a| & \mbox{if } |a| > 10^{-6}, \\
 *      1 & \mbox{otherwise.}
 *    \end{array} \right.
 *  \f]
 *  The value is therefore always finite for a finite argument. A NaN argument
 *  fails the test and gives 1. With RTTI, the argument and the value are
 *  Beagle::Double. The primitive super set predefines it under the name `LOG`.
 *  The default deparse() of Beagle::GP::Primitive writes it as `LOG(a)`, without
 *  the protection.
 *
 *  \sa Beagle::GP::Exp
 */
class Log : public Primitive
{

public:

	//! GP::Log allocator type.
	typedef AllocatorT<Log, Primitive::Alloc>
		Alloc;
	//! GP::Log handle type.
	typedef PointerT<Log, Primitive::Handle>
		Handle;
	//! GP::Log bag type.
	typedef ContainerT<Log, Primitive::Bag>
		Bag;

	explicit Log(std::string inName = "LOG");
	//! Destructor.
	virtual ~Log()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual void execute(GP::Datum& outResult, GP::Context& ioContext);
};

}
}


#endif // Beagle_GP_Log_hpp
