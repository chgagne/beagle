/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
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
 *
 *  A minimal in-process setup, three islands in three threads (each island
 *  has its own configuration file, which lists the Island operators and the
 *  SendTo and ReceiveFrom addresses; see src/Beagle-Examples/island_maxfct):
 *
 *  \code
 *  Island::LocalNetwork::Handle lNetwork = new Island::LocalNetwork;
 *  std::vector<IslandRun> lIslands(3);   // IslandRun: name, arguments, System, failed flag
 *  for(unsigned int i=0; i<lIslands.size(); ++i) {
 *    lIslands[i].mName = "island" + std::to_string(i+1);
 *    lIslands[i].mSystem = new System;
 *    lIslands[i].mSystem->addPackage(new BitStr::Package(8));
 *    lIslands[i].mSystem->addPackage(new Island::Package);
 *    lIslands[i].mSystem->setEvaluationOp("MyEvalOp", new MyEvalOp::Alloc);
 *    lIslands[i].mSystem->addComponent(new Island::CommunicationsLocal(lNetwork, lIslands[i].mName));
 *  }
 *  // every island is attached before the first thread starts
 *  std::vector<std::thread> lThreads;
 *  for(auto& lIsland : lIslands) lThreads.push_back(std::thread(evolveIsland, lNetwork, std::ref(lIsland)));
 *  for(auto& lThread : lThreads) lThread.join();   // the Systems stay alive until here
 *  \endcode
 *
 *  evolveIsland() initializes an Evolver with the island's System and
 *  arguments, runs evolve(), and, in a catch block for every exception,
 *  calls lNetwork->abort() so that the other islands stop with an exception
 *  instead of waiting for the failed one.
 *
 *  Limits that apply to every transport: migration is synchronous by default
 *  (\c ec.transport.sync), so every island waits for its ReceiveFrom
 *  neighbours at each migration, and \c ec.transport.timeout (seconds, default
 *  60, counted from the start of each wait; in a cycle of N islands an
 *  island can lag its successor by up to N-1 migration intervals) bounds the
 *  wait; synchronous islands need the same
 *  number of demes and migration interval (messages carry the sender's
 *  generation and deme, checked on receipt); the TransportComponent keeps
 *  the slots of the individuals sent, which accumulate if an island sends
 *  more than it replaces.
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
