/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2007 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Island.hpp
 *  \brief  File to include to import the island-model classes.
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 */

/*!
 *  \namespace Beagle::Island
 *  \brief     Namespace of the island-model classes.
 *  \ingroup   Island
 */

/*!
 *  \defgroup Island Island-model distributed EC
 *  \brief Island-model evolution: several evolutions (islands), each with its
 *    own System and Evolver, exchange individuals through a transport.
 *
 *  The transport is a Island::Communications component (name
 *  "Island-Communications") that the program adds to each island's System.
 *  This header includes the transport-independent classes and the in-process
 *  transport (Island::LocalNetwork, Island::CommunicationsLocal: islands as
 *  threads of one program); a transport with an external dependency has its
 *  own header and library: the MPI transport (Island::CommunicationsMPI,
 *  CMake option BEAGLE_MPI) is in Beagle/IslandMPI.hpp and Beagle::IslandMPI.
 */

#ifndef Beagle_Island_hpp
#define Beagle_Island_hpp

// Beagle generic framework
#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"

// Transport-independent island-model classes
#include "Beagle/Island/Communications.hpp"
#include "Beagle/Island/CommunicationsOp.hpp"
#include "Beagle/Island/SendOp.hpp"
#include "Beagle/Island/TermReceiveOp.hpp"
#include "Beagle/Island/TermSendOp.hpp"
#include "Beagle/Island/TransportComponent.hpp"
#include "Beagle/Island/TransportReceiveOp.hpp"
#include "Beagle/Island/TransportSendOp.hpp"
#include "Beagle/Island/Package.hpp"

// In-process transport
#include "Beagle/Island/LocalNetwork.hpp"
#include "Beagle/Island/CommunicationsLocal.hpp"

#endif // Beagle_Island_hpp
