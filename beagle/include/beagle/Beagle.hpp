/*
 *  Open Beagle v0.16.1
 *  Copyright (C) 2001 by Christian Gagné and Marc Parizeau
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
 *  \file    Beagle.hpp
 *  \brief   File to include to import all the basic/generic Beagle classes.
 *  \author  Christian Gagné
 *  \author  Marc Parizeau
 *  \version 0.16.1
 *  \date    September 20, 2001
 *
 *  $Id: Beagle.hpp,v 1.16 2002/03/21 00:12:34 cgagne Exp cgagne $
 */

/*!
 *  \namespace Beagle
 *  \brief     Namespace of all the classes and global functions of the Open Beagle framework.
 */

/*!
 * \mainpage
 * Reference manual on the Open BEAGLE framework for evolutionnary computations.
 *
 * Copyright 1999-2002, by Christian Gagne and Marc Parizeau.
 *
 * Computer Vision and Systems Laboratory,
 *
 * Electrical and Computer Engineering Department,
 *
 * Universite Laval, Quebec City, Canada.
 *
 * E-Mail: {cgagne,parizeau}@gel.ulaval.ca.
 */

#ifndef Beagle_Beagle_hpp
#define Beagle_Beagle_hpp


// Object Oriented Foundation

#include "beagle/config.hpp"
#include "beagle/macros.hpp"
#include "beagle/Object.hpp"
#include "beagle/Pointer.hpp"
#include "beagle/PointerT.hpp"
#include "beagle/object_cast.hpp"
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
#include "beagle/AbstractUnifBagAllocT.hpp"
#include "beagle/UnifBagAlloc.hpp"
#include "beagle/UnifBagAllocT.hpp"
#include "beagle/Bag.hpp"
#include "beagle/BagT.hpp"
#include "beagle/UniformBag.hpp"
#include "beagle/UniformBagT.hpp"
#include "beagle/AbstractUnifBagT.hpp"
#include "beagle/StreamerT.hpp"
#include "beagle/WrapperT.hpp"
#include "beagle/Map.hpp"
#include "beagle/IntegerVector.hpp"

// Generic EC framework

#include "beagle/Stats.hpp"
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
#include "beagle/ReadParametersOp.hpp"
#include "beagle/WriteMilestoneOp.hpp"
#include "beagle/RepriseCheckOp.hpp"
#include "beagle/TerminationCheckOp.hpp"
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

#endif // Beagle_Beagle_hpp

