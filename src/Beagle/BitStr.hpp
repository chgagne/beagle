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
 *  \file   Beagle/BitStr.hpp
 *  \brief  File to include to import the bit string library.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Includes Beagle/Core.hpp, Beagle/EC.hpp and every header of the BitStr
 *  library (target `Beagle::BitStr`), that is every class of the namespace
 *  Beagle::BitStr.
 */

/*!
 *  \namespace Beagle::BitStr
 *  \brief     Classes of the bit string library: the bit string genotype and its operators.
 *  \ingroup BitStrF
 */

/*!
 *  \defgroup BitStrF Bit string library
 *  \brief The classic genetic algorithm representation: individuals made of bit strings.
 *
 *  The BitStr library (namespace Beagle::BitStr, header Beagle/BitStr.hpp, CMake
 *  target `Beagle::BitStr`) supplies the genotype of the classic genetic
 *  algorithm, Beagle::BitStr::BitString, a string of bits stored as a
 *  `std::vector<bool>`, and the operators that create and vary it. Everything
 *  else (selection, replacement strategies, evaluation framework, statistics,
 *  termination) comes from the EC library, on which it depends.
 *
 *  \par Operators
 *  | Class | Factory name | Role |
 *  |---|---|---|
 *  | Beagle::BitStr::InitUniformOp | `BitStr-InitUniformOp` | Each bit is 1 with probability `bitstr.init.bitpb`. |
 *  | Beagle::BitStr::InitRampedOp | `BitStr-InitRampedOp` | The number of ones is drawn uniformly, then their positions. |
 *  | Beagle::BitStr::CrossoverOnePointOp | `BitStr-CrossoverOnePointOp` | Exchanges the prefixes before one cut point. |
 *  | Beagle::BitStr::CrossoverTwoPointsOp | `BitStr-CrossoverTwoPointsOp` | Exchanges the section between two cut points. |
 *  | Beagle::BitStr::CrossoverUniformOp | `BitStr-CrossoverUniformOp` | Exchanges each position independently. |
 *  | Beagle::BitStr::MutationFlipBitOp | `BitStr-MutationFlipBitOp` | Inverts each bit independently. |
 *
 *  \par Using the library
 *  A program adds a Beagle::BitStr::Package to its System, giving it the string
 *  length, for example `new BitStr::Package(100)`; the package adds the EC
 *  package, registers the classes above in the factory, makes the bit string
 *  the `Genotype` concept and sets the default of `bitstr.init.numberbits`. The
 *  evaluation operator, written by the user, reads each individual's string,
 *  directly or decoded into real numbers with Beagle::BitStr::BitString::decode()
 *  or Beagle::BitStr::BitString::decodeGray(). The onemax, onemax_api, maxfct,
 *  zeromin, knapsack, ipd and island_maxfct examples use this library.
 *
 *  \par Legacy names
 *  Up to Open BEAGLE 4.0.0-alpha2 these classes were in the GA library, with
 *  names such as `GA-BitString` and `GA-InitBitStrOp`, and their keys started
 *  with `ga.`. The package declares the old names and keys as legacy aliases, so
 *  that configuration files of those versions still load, with a deprecation
 *  warning. A genotype written with the old type name does not (see
 *  Beagle::BitStr::BitString).
 */

#ifndef Beagle_BitStr_hpp
#define Beagle_BitStr_hpp

// Basic frameworks
#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"

// BitStr framework
#include "Beagle/BitStr/BitString.hpp"
#include "Beagle/BitStr/CrossoverOnePointOp.hpp"
#include "Beagle/BitStr/CrossoverTwoPointsOp.hpp"
#include "Beagle/BitStr/CrossoverUniformOp.hpp"
#include "Beagle/BitStr/InitRampedOp.hpp"
#include "Beagle/BitStr/InitUniformOp.hpp"
#include "Beagle/BitStr/MutationFlipBitOp.hpp"
#include "Beagle/BitStr/Package.hpp"

#endif // Beagle_BitStr_hpp
