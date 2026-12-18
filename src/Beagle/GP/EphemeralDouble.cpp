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
 *  \file   Beagle/GP/EphemeralDouble.cpp
 *  \brief  Implementation of the class GP::EphemeralDouble.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs an ephemeral constant, or a generator when no value is given.
 *  \param inValue Value of the constant; NULL (the default) makes the primitive a
 *    generator, the form put in a primitive set.
 *  \param inName Name of the primitive.
 */
GP::EphemeralDouble::EphemeralDouble(Double::Handle inValue, std::string inName) :
	EphemeralT<Double>(inValue, inName)
{ }


/*!
 *  \brief Draws a new constant uniformly in [-1, 1).
 *  \param inName Name of the new primitive (the generator's name).
 *  \param ioContext Context whose system's randomizer draws the value.
 *  \return A new EphemeralDouble holding the drawn value.
 */
GP::Primitive::Handle GP::EphemeralDouble::generate(std::string inName, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Double::Handle lValue = new Double(ioContext.getSystem().getRandomizer().rollUniform(-1., 1.));
	return new EphemeralDouble(lValue, inName);
	Beagle_StackTraceEndM();
}
