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
 *  \file   beagle/Distrib/Master.hpp
 *  \brief  File to include to import all the master-slave distribution classes.
 *  \author Christian Gagne
 *  $Revision: 1.5 $
 *  $Date: 2007/08/08 17:02:59 $
 */

/*!
 *  \namespace Beagle::Distrib::Master
 *  \brief     Namespace of all master-slave distribution classes.
 *  \ingroup   DBMS
 */

/*!
 *  \defgroup DBMS Master-slave TCP/IP distributed EC
 *  \brief Specialized framework for master-slave TCP/IP distributed evolutionary computations.
 */

#ifndef Beagle_Distrib_Master_hpp
#define Beagle_Distrib_Master_hpp

#include "Beagle/config.hpp"

#include "PACC/Util.hpp"
#include "PACC/XML.hpp"
#include "PACC/Math.hpp"
#include "PACC/Threading.hpp"
#ifdef BEAGLE_HAVE_SYS_SOCKET_H
#include "PACC/Socket.hpp"
#endif // BEAGLE_HAVE_SYS_SOCKET_H

// DAGS
#ifdef BEAGLE_HAVE_SYS_SOCKET_H
#include "DAGS/Dags.hpp"
#endif // BEAGLE_HAVE_SYS_SOCKET_H

// Beagle frameworks
#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
// include "Beagle/GP.hpp"

// Beagle::Distrib TCP-IP master-slave
#ifdef BEAGLE_HAVE_SYS_SOCKET_H
#include "Beagle/Master/BootStrapBeginOp.hpp"
#include "Beagle/Master/BootStrapEndOp.hpp"
#include "Beagle/Master/DistribEvalOp.hpp"
#include "Beagle/Master/EnvironmentManager.hpp"
#include "Beagle/Master/EvalClient.hpp"
#include "Beagle/Master/EvolClient.hpp"
#include "Beagle/Master/FetchCruncherDataOp.hpp"
#include "Beagle/Master/MainLoopBeginOp.hpp"
#include "Beagle/Master/MainLoopEndOp.hpp"
#include "Beagle/Master/MilestoneWriteOp.hpp"
#include "Beagle/Master/AlgoCruncher.hpp"
#include "Beagle/Master/AlgoSequential.hpp"
#include "Beagle/Master/Package.hpp"
#endif // BEAGLE_HAVE_SYS_SOCKET_H

#endif // Beagle_Distrib_Master_hpp
