/*
 *  SPAM e-mail database (spambase):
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
 *  \file   Beagle-Examples/spambase/EphemeralPercent.cpp
 *  \brief  Implementation of the class EphemeralPercent.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"
#include "EphemeralPercent.hpp"

#include <cmath>
#include <fstream>

using namespace Beagle;


/*!
 *  \brief Constructs the primitive, named `EPR`.
 *  \param inValue Value of the constant; a null handle (the default) makes the
 *    generator that goes in the primitive set.
 */
EphemeralPercent::EphemeralPercent(Beagle::Double::Handle inValue) :
	GP::EphemeralT<Double>(inValue, "EPR")
{ }


/*!
 *  \brief Creates a new constant with a value drawn uniformly in \f$[0,100)\f$.
 *  \param inName Name of the primitive (not used: the new instance is named `EPR`).
 *  \param ioContext Evolutionary context; the system's randomizer draws the value.
 *  \return A new EphemeralPercent holding the drawn value.
 */
GP::Primitive::Handle EphemeralPercent::generate(std::string /*inName*/, GP::Context& ioContext)
{
	Double::Handle lValue = new Double(ioContext.getSystem().getRandomizer().rollUniform(0., 100.));
	return new EphemeralPercent(lValue);
}
