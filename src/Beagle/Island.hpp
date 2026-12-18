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
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/Island.hpp
 *  \brief  Umbrella header of the Island library (island model, in-process transport).
 *  \author Matthew Walker <m.g.walker@massey.ac.nz>
 *
 *  Includes the Core and EC headers, the transport-independent island-model
 *  classes and the in-process transport (link with `Beagle::Island`). It also
 *  defines the namespace Beagle::Island and the documentation group Island.
 *  The MPI transport has its own umbrella header, Beagle/IslandMPI.hpp.
 */

/*!
 *  \namespace Beagle::Island
 *  \brief     Island-model evolution: islands, transports and migration operators.
 *  \ingroup   Island
 */

/*!
 *  \defgroup Island Island-model distributed EC
 *  \brief Island-model evolution: several evolutions (islands), each with its
 *    own System and Evolver, exchange individuals through a transport.
 *
 *  In the island model, several populations evolve apart and, every few
 *  generations, send some of their individuals (emigrants) to other
 *  populations, which put them in place of some of their own (immigrants).
 *  In Open BEAGLE each island is a complete evolution: its own
 *  Beagle::System (register, randomizer, logger), its own Beagle::Evolver and
 *  configuration file, its own Beagle::Vivarium and milestones. The islands
 *  run in parallel (threads of one program, or MPI processes) and talk only
 *  through messages. Migration between the demes of one vivarium is a
 *  different mechanism (Beagle::EC::MigrationOp and its subclasses).
 *
 *  \par The pieces
 *  - A transport, a System component derived from
 *    Beagle::Island::Communications and named "Island-Communications",
 *    delivers messages between islands. A message has a sender (the address
 *    of the island that sent it), a recipient (the name of the operator that
 *    reads it on the receiving island) and a body (a string). Two transports
 *    are built: Beagle::Island::CommunicationsLocal (islands as threads of one
 *    program, messages in memory, through a shared Beagle::Island::LocalNetwork)
 *    and Beagle::Island::CommunicationsMPI (one island per MPI process; CMake
 *    option `BEAGLE_MPI`, header Beagle/IslandMPI.hpp, library
 *    `Beagle::IslandMPI`). The 2007 TCP/IP transport is in the source tree but
 *    not built.
 *  - The operators, put in each island's configuration file:
 *    Beagle::Island::TransportSendOp selects emigrants and sends them as one
 *    serialized bag to its `SendTo` islands; Beagle::Island::TransportReceiveOp
 *    takes the bags sent to it and puts the immigrants in the deme;
 *    Beagle::Island::TermSendOp tells the `SendTo` islands that this island
 *    stops; Beagle::Island::TermReceiveOp stops the evolution when another
 *    island has stopped; Beagle::Island::CommunicationsOp fills the
 *    transport's local message queue (needed by the asynchronous mode only).
 *  - Beagle::Island::TransportComponent ("Island-TransportComponent") keeps,
 *    per deme, the indices of the individuals sent, so that the immigrants
 *    take the place of the emigrants. Beagle::Island::Package puts the
 *    operators in the Factory and adds the TransportComponent.
 *
 *  \par One migration step
 *  The migration operators sit in the main loop after breeding and before
 *  the evaluation and termination operators. The configuration of island1 of
 *  the example island_maxfct (a ring island1 to island2 to island3 to
 *  island1) holds:
 *  \code{.xml}
 *  <MainLoopSet>
 *    <GenerationalOp> ... </GenerationalOp>
 *    <Island-TransportSendOp>
 *      <SendTo address="island2"/>
 *    </Island-TransportSendOp>
 *    <Island-CommunicationsOp/>
 *    <Island-TransportReceiveOp>
 *      <ReceiveFrom address="island3"/>
 *    </Island-TransportReceiveOp>
 *    <MaxFctEvalOp/>
 *    <StatsCalcFitnessSimpleOp/>
 *    <TermMaxGenOp/>
 *    <Island-TermReceiveOp/>
 *    <Island-TermSendOp>
 *      <SendTo address="island2"/>
 *    </Island-TermSendOp>
 *    <MilestoneWriteOp/>
 *  </MainLoopSet>
 *  \endcode
 *  Its bootstrap set holds CommunicationsOp, TermReceiveOp and TermSendOp
 *  too, so that an island that stops during the bootstrap tells its
 *  successor. At
 *  every migration generation (`ec.transport.sendinterval`, which must equal
 *  `ec.transport.recvinterval` in synchronous mode; never at generation 0),
 *  for each deme: TransportSendOp sends its emigrants first, then
 *  TransportReceiveOp takes the message of its predecessor of the same
 *  generation and deme. The send must come first: in a synchronous ring,
 *  islands that all wait before sending wait for each other forever (until
 *  the timeout). The immigrants have an invalid fitness and are evaluated by
 *  the evaluation operator that follows.
 *
 *  \par Synchronous and asynchronous migration
 *  With `ec.transport.sync` true (the default), every send step sends
 *  exactly one message to each `SendTo` island, even an empty bag, and every
 *  receive step waits for exactly one message from each `ReceiveFrom` island
 *  not known to have stopped, in the `ReceiveFrom` order
 *  (Communications::receiveFrom(), bounded by `ec.transport.timeout`). Each message starts with the sender's generation
 *  and deme ("<generation>/<deme>"), and the receiver checks it, so islands
 *  out of step stop with an error instead of pairing the wrong messages.
 *  Together with the stable sort of the immigrants, this makes a seeded run
 *  reproducible whatever the timing of the threads or processes. With
 *  `ec.transport.sync` false (the 2007 behaviour), CommunicationsOp moves
 *  whatever has arrived into the local queue, TransportReceiveOp takes all
 *  of it, and nobody waits; runs then depend on timing. The mode, the
 *  interval and the number of demes must be the same on every island (the
 *  in-process transport checks it at init).
 *
 *  \par Termination
 *  An island stops when one of its own termination operators fires or when
 *  TermReceiveOp learns that another island has stopped. In synchronous
 *  mode, TermSendOp then sends "Terminate", stamped like a migration
 *  message, to the TransportReceiveOp of its `SendTo` islands; it takes the
 *  place of the migration message that the receiver would have waited for
 *  next, so no island waits for a stopped one. The stop travels along the
 *  ring one migration step per island. With three islands, migration at
 *  every generation, one deme, and island1 reaching its last generation 5:
 *  \verbatim
    generation  island1                     island2                          island3
    5           sends m5 to island2         sends m5 to island3              sends m5 to island1
                takes m5 of island3         takes m5 of island1              takes m5 of island2
                stops: Terminate(5/0)
                to island2
    6           (stopped)                   sends m6 to island3              sends m6 to island1
                                            takes Terminate(5/0): island1    takes m6 of island2
                                            stopped, TermReceiveOp stops it:
                                            Terminate(6/0) to island3
    7                                       (stopped)                        sends m7 to island1
                                                                             takes Terminate(6/0): stops
    \endverbatim
 *  The messages sent to island1 after it stopped are dropped or left
 *  unread. In a cycle of N islands, the last island stops up to N-1
 *  migration intervals after the first, so `ec.transport.timeout` must
 *  exceed the time the slowest islands take for that many generations.
 *
 *  \par Running islands as threads
 *  A minimal in-process setup, three islands in three threads (each island
 *  has its own configuration file, which lists the Island operators and the
 *  `SendTo` and `ReceiveFrom` addresses; see src/Beagle-Examples/island_maxfct):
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
 *  evolveIsland() initializes an Evolver with the island's System and
 *  arguments, runs evolve(), and, in a catch block for every exception,
 *  calls lNetwork->abort() so that the other islands stop with an exception
 *  instead of waiting for the failed one. Each thread works on its own
 *  System and Evolver; the LocalNetwork, which locks its own data, is the
 *  only Island object the threads share. With MPI, each process builds one
 *  System, between MPI_Init and MPI_Finalize, with Island::PackageMPI or, as
 *  island_maxfct does, with Island::Package and a CommunicationsMPI that the
 *  program fills with addAddress() (see Beagle::Island::CommunicationsMPI).
 *
 *  \par Limits
 *  Synchronous islands need the same number of demes and the same migration
 *  interval. The TransportComponent keeps the slots of the individuals
 *  sent, which accumulate if an island sends more than it replaces. With
 *  MPI, an island that fails and is destroyed normally says goodbye like an
 *  island that has finished, and its neighbours stop as if the run had
 *  ended; a program stops the other processes with MPI_Abort instead (see
 *  Beagle::Island::CommunicationsMPI).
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
