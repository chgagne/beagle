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
 *  \file   Beagle/GP/Datum.hpp
 *  \brief  Definition of the type GP::Datum.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::Datum, the type of the values computed by GP primitives.
 */

#ifndef Beagle_GP_Datum_hpp
#define Beagle_GP_Datum_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Container.hpp"

namespace Beagle
{
namespace GP
{

/*!
 *  \brief Type of the values that GP primitives compute: any Beagle::Object.
 *  \ingroup GPF
 *
 *  Beagle::GP::Primitive::execute() receives the object in which to write its
 *  value as a Datum and casts it to the type it computes (Beagle::Double,
 *  Beagle::Bool, Beagle::Int, or a user type). The caller allocates that object
 *  with the right type: the evaluation operator for the root, and each primitive
 *  for the values of its children. Nothing checks the types at run time beyond
 *  the casts, which throw on a mismatch in Debug builds; strongly typed GP checks
 *  them when trees are built.
 */
typedef Beagle::Object Datum;

}
}

#endif // Beagle_GP_Datum_hpp
