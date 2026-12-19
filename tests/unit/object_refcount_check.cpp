/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2026 by Christian Gagne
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

// An object on the stack that a reference still counts when it goes out of
// scope. In Debug builds, Beagle::Object's destructor throws
// Beagle::InternalException, which ends the program through std::terminate with
// the message "Reference counter of actual object is non-zero (value: 1)".
// Release builds do not check, and the program returns 0. Run by the test
// object_destroyed_while_referenced (Debug builds only).

#include "Beagle/Core.hpp"

int main(int, char**)
{
	{
		Beagle::Object lObject;
		lObject.refer();
	}
	return 0;
}
