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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */


/*!
 *  \file   Beagle/IslandMPI.hpp
 *  \brief  Umbrella header of the MPI island transport (library Beagle::IslandMPI).
 *  \author Christian Gagne
 *
 *  Built only with the CMake option `BEAGLE_MPI`; link with `Beagle::IslandMPI`
 *  (an installed package provides it with
 *  `find_package(OpenBEAGLE COMPONENTS IslandMPI)`). Includes Beagle/Island.hpp
 *  and the MPI transport (Beagle::Island::CommunicationsMPI,
 *  Beagle::Island::PackageMPI). It does not include mpi.h, which the program
 *  includes to call MPI_Init and MPI_Finalize; Beagle::Island itself never
 *  depends on MPI.
 */

#ifndef Beagle_IslandMPI_hpp
#define Beagle_IslandMPI_hpp

#include "Beagle/Island.hpp"
#include "Beagle/Island/CommunicationsMPI.hpp"
#include "Beagle/Island/PackageMPI.hpp"

#endif // Beagle_IslandMPI_hpp
