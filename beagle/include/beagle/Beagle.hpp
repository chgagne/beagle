/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2003 by Christian Gagne and Marc Parizeau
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
 */

/*!
 *  \file   beagle/Beagle.hpp
 *  \brief  File to include to import all the basic/generic Beagle classes.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.18 $
 *  $Date: 2003/03/19 21:21:50 $
 */

/*!
 *  \namespace Beagle
 *  \brief     Namespace of all classes and global functions of the Open Beagle framework.
 */

/*!
 \mainpage Open BEAGLE Reference Manual
 \htmlonly
 <H2>by Christian Gagn&eacute; and Marc Parizeau</H2>
 <EM>Laboratoire de Vision et Syst&egrave;mes Num&eacute;riques,</EM><BR>
 <EM>D&eacute;partement de G&eacute;nie &Eacute;lectrique et de G&eacute;nie Informatique,</EM><BR>
 <EM>Universit&eacute; Laval, Qu&eacute;bec, CANADA.</EM><BR>
 <EM>E-Mail: {cgagne,parizeau}@gel.ulaval.ca</EM><BR>
 \endhtmlonly
 \latexonly
 by Christian Gagne\'e and Marc Parizeau\\ \\
 Laboratoire de Vision et Syst\`emes Num\'eriques,\\
 D\'epartement de G\'enie \'Electrique et de G\'enie Informatique,\\
 Universit\'e Laval, Qu\'ebec, CANADA.\\
 E-Mail: {cgagne,parizeau}@gel.ulaval.ca\\
 \endlatexonly
 */


#ifndef Beagle_Beagle_hpp
#define Beagle_Beagle_hpp


// Object Oriented Foundation

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/castObjectT.hpp"
#include "beagle/Allocator.hpp"
#include "beagle/AllocatorT.hpp"
#include "beagle/AbstractAllocT.hpp"
#include "beagle/Exception.hpp"
#include "beagle/TargetedException.hpp"
#include "beagle/ValidationException.hpp"
#include "beagle/AssertException.hpp"
#include "beagle/BadCastException.hpp"
#include "beagle/InternalException.hpp"
#include "beagle/ObjectException.hpp"
#include "beagle/IOException.hpp"
#include "beagle/InputStream.hpp"
#include "beagle/OutputStream.hpp"
#include "beagle/PipedInputStream.hpp"
#include "beagle/PipedOutputStream.hpp"
#include "beagle/IsEqualPointerPredicate.hpp"
#include "beagle/IsLessPointerPredicate.hpp"
#include "beagle/IsMorePointerPredicate.hpp"
#include "beagle/IsEqualMapPairPredicate.hpp"
#include "beagle/IsLessMapPairPredicate.hpp"
#include "beagle/ContainerAllocator.hpp"
#include "beagle/Container.hpp"
#include "beagle/ContainerT.hpp"
#include "beagle/ContainerAllocatorT.hpp"
#include "beagle/AbstractContainerAllocT.hpp"
#include "beagle/StreamerT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Bool.hpp"
#include "beagle/Char.hpp"
#include "beagle/Short.hpp"
#include "beagle/Int.hpp"
#include "beagle/Long.hpp"
#include "beagle/UChar.hpp"
#include "beagle/UShort.hpp"
#include "beagle/UInt.hpp"
#include "beagle/ULong.hpp"
#include "beagle/Float.hpp"
#include "beagle/Double.hpp"
#include "beagle/String.hpp"
#include "beagle/Map.hpp"
#include "beagle/IntegerVector.hpp"

// Generic EC framework

#include "beagle/MeasureStats.hpp"
#include "beagle/GenerationStats.hpp"
#include "beagle/PopulationStats.hpp"
#include "beagle/Fitness.hpp"
#include "beagle/SimpleFitness.hpp"
#include "beagle/Genotype.hpp"
#include "beagle/Individual.hpp"
#include "beagle/IndividualAlloc.hpp"
#include "beagle/IndividualAllocT.hpp"
#include "beagle/Deme.hpp"
#include "beagle/Vivarium.hpp"
#include "beagle/Register.hpp"
#include "beagle/Randomizer.hpp"
#include "beagle/RandomizerNR.hpp"
#include "beagle/Context.hpp"
#include "beagle/System.hpp"
#include "beagle/Operator.hpp"
#include "beagle/Evolver.hpp"
#include "beagle/IfThenElseOp.hpp"
#include "beagle/ReadParametersOp.hpp"
#include "beagle/ReadMilestoneOp.hpp"
#include "beagle/WriteMilestoneOp.hpp"
#include "beagle/TerminationOp.hpp"
#include "beagle/MaxGenerationTermOp.hpp"
#include "beagle/CalculateStatsOp.hpp"
#include "beagle/DisplayStatsOp.hpp"
#include "beagle/MigrationOp.hpp"
#include "beagle/RandomRingMigrationOp.hpp"
#include "beagle/EvaluationOp.hpp"
#include "beagle/InitializationOp.hpp"
#include "beagle/SelectionOp.hpp"
#include "beagle/TournamentSelectionOp.hpp"
#include "beagle/CrossoverOp.hpp"
#include "beagle/MutationOp.hpp"
#include "beagle/SteadyStateOp.hpp"

#endif // Beagle_Beagle_hpp

