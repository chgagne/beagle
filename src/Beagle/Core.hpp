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
 *  \file   Beagle/Core.hpp
 *  \brief  Umbrella header of the Core library.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Includes every public header of the Core library (Beagle::Core), the
 *  configuration header and the utility macros, and, in an OpenMP build, the
 *  OpenMP component and the per-thread randomizer. It also holds the main page of
 *  the manual and the \c Core group.
 */

/*!
 *  \namespace Beagle
 *  \brief     Namespace of Open BEAGLE: the Core classes and global functions, and one
 *    nested namespace per library (Beagle::EC, Beagle::GP...).
 *  \ingroup   Core
 */

/*!
 *  \mainpage Open BEAGLE Reference Manual
 *
 *  Open BEAGLE is a C++17 framework for evolutionary computation. This manual is
 *  generated from the comments of the sources. The class list and the member index
 *  give the reference of each class; the topics (groups) collect the classes by role
 *  and are the best entry points for a first reading.
 *
 *  \par Libraries
 *  Each library is a CMake target `Beagle::<Module>` and a nested namespace:
 *  Core (namespace Beagle: objects, smart pointers, containers, the system and the
 *  evolver), EC (Beagle::EC: representation-independent operators and algorithms),
 *  BitStr, IntVec and FltVec (bit-string, integer-vector and real-vector
 *  representations), ES, SAES and CMA (evolution strategies), EMO (multi-objective
 *  algorithms), GP, STGP and LinGP (tree-based, strongly typed and linear genetic
 *  programming), Coev (co-evolution), Island (island models) and IslandMPI (the
 *  MPI transport of the island model, built with `BEAGLE_MPI`). Each library has
 *  an umbrella header, such as `Beagle/GP.hpp`, that includes its headers and those
 *  of the libraries it depends on.
 *
 *  \par Main objects of a run
 *  A program builds a Beagle::System, the set of components shared by a run (the
 *  Beagle::Register of parameters, the Beagle::Factory of allocators, the
 *  Beagle::Logger, the Beagle::Randomizer, and any component a program adds), adds
 *  the packages of the libraries it uses (Beagle::Package and its library
 *  counterparts, which fill the factory), then initializes a Beagle::Evolver with
 *  the system and the command line. The evolver holds two sets of operators: the
 *  bootstrap set, applied to each deme at generation 0, and the main-loop set,
 *  applied to each deme at every later generation. It evolves a Beagle::Vivarium,
 *  a container of Beagle::Deme, each a container of Beagle::Individual, each a
 *  container of Beagle::Genotype. The operators receive a Beagle::Context that
 *  locates the current deme, individual and generation.
 *
 *  \par Configuration
 *  Parameters are register entries (`ec.pop.size`, `ec.term.maxgen`...). They are
 *  set in a configuration file read with `-OBconf=<file>` (and `beagle.conf` in
 *  the current directory, if any), or on the command line as
 *  `-OB<key>=<value>[,<key>=<value>...]`; `-OBusage` lists the keys and `-OBhelp`
 *  describes them. The same configuration file can replace the operators of the
 *  evolver. A run writes milestones, XML files from which `-OBrestart=<file>`
 *  continues the run.
 */

/*!
 *  \defgroup Core Core library
 *  \brief The Core library: base objects, memory management, containers, the system,
 *    the evolver and the population structures.
 *
 *  The Core library (CMake target `Beagle::Core`, namespace Beagle) holds what every
 *  other library builds on:
 *  - the object model: Beagle::Object, the reference-counted smart pointers
 *    Beagle::Pointer and Beagle::PointerT, the allocators (\ref Allocs) and the
 *    containers (\ref DataStruct);
 *  - the wrappers that make C++ values Beagle objects (Beagle::WrapperT,
 *    Beagle::ArrayT, and the typedefs Beagle::Int, Beagle::Double, Beagle::UIntArray...);
 *  - the exceptions (\ref Except);
 *  - the evolutionary system and its components (Beagle::System, Beagle::Register,
 *    Beagle::Factory, Beagle::Logger, Beagle::Randomizer);
 *  - the evolver and the operator interfaces (Beagle::Evolver, Beagle::Operator,
 *    Beagle::BreederOp, Beagle::BreederNode, Beagle::EvaluationOp,
 *    Beagle::ReplacementStrategyOp, Beagle::Algorithm);
 *  - the population (Beagle::Vivarium, Beagle::Deme, Beagle::Individual,
 *    Beagle::Genotype, Beagle::Fitness, Beagle::Stats, Beagle::HallOfFame) and the
 *    evolutionary context (Beagle::Context);
 *  - utilities (\ref Utils): conversions between numbers and strings, NaN-aware
 *    minimum and maximum, text wrapping.
 *
 *  The Core library defines no evolutionary algorithm itself: the representation-
 *  independent operators and algorithms are in the EC library (Beagle::EC).
 */

#ifndef Beagle_Core_hpp
#define Beagle_Core_hpp

#include "Beagle/Core/XML.hpp"

// Configuration and macros
#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"

// Headers of Open BEAGLE core classes and functions
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/UncountedPointerT.hpp"
#include "Beagle/Core/castObjectT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AbstractAllocT.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/NamedObject.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/HashString.hpp"
#include "Beagle/Core/Map.hpp"
#include "Beagle/Core/Matrix.hpp"
#include "Beagle/Core/Vector.hpp"
#include "Beagle/Core/IsEqualMapPairPredicate.hpp"
#include "Beagle/Core/IsEqualPointerPredicate.hpp"
#include "Beagle/Core/IsLessMapPairPredicate.hpp"
#include "Beagle/Core/IsLessPointerPredicate.hpp"
#include "Beagle/Core/IsMorePointerPredicate.hpp"
#include "Beagle/Core/Exception.hpp"
#include "Beagle/Core/AssertException.hpp"
#include "Beagle/Core/BadCastException.hpp"
#include "Beagle/Core/InternalException.hpp"
#include "Beagle/Core/IOException.hpp"
#include "Beagle/Core/ObjectException.hpp"
#include "Beagle/Core/RunTimeException.hpp"
#include "Beagle/Core/TargetedException.hpp"
#include "Beagle/Core/ValidationException.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/ArrayT.hpp"
#include "Beagle/Core/Bool.hpp"
#include "Beagle/Core/Char.hpp"
#include "Beagle/Core/Double.hpp"
#include "Beagle/Core/Float.hpp"
#include "Beagle/Core/Int.hpp"
#include "Beagle/Core/Long.hpp"
#include "Beagle/Core/Short.hpp"
#include "Beagle/Core/String.hpp"
#include "Beagle/Core/UChar.hpp"
#include "Beagle/Core/UInt.hpp"
#include "Beagle/Core/ULong.hpp"
#include "Beagle/Core/UShort.hpp"
#include "Beagle/Core/Member.hpp"
#include "Beagle/Core/MemberMap.hpp"
#include "Beagle/Core/Genotype.hpp"
#include "Beagle/Core/Fitness.hpp"
#include "Beagle/Core/Individual.hpp"
#include "Beagle/Core/IndividualBag.hpp"
#include "Beagle/Core/HallOfFame.hpp"
#include "Beagle/Core/Stats.hpp"
#include "Beagle/Core/Deme.hpp"
#include "Beagle/Core/Context.hpp"
#include "Beagle/Core/Vivarium.hpp"
#include "Beagle/Core/Component.hpp"
#include "Beagle/Core/ComponentMap.hpp"
#include "Beagle/Core/Factory.hpp"
#include "Beagle/Core/System.hpp"
#include "Beagle/Core/ConcurrentSystemsHint.hpp"
#include "Beagle/Core/QuasiRandom.hpp"
#include "Beagle/Core/Randomizer.hpp"
#include "Beagle/Core/Timer.hpp"
#include "Beagle/Core/Register.hpp"
#include "Beagle/Core/Logger.hpp"
#include "Beagle/Core/LoggerXML.hpp"
#include "Beagle/Core/DataSetClassification.hpp"
#include "Beagle/Core/DataSetRegression.hpp"
#include "Beagle/Core/RouletteT.hpp"
#include "Beagle/Core/PerThreadT.hpp"
#include "Beagle/Core/ParallelLoop.hpp"
#include "Beagle/Core/History.hpp"
#include "Beagle/Core/HistoryEntry.hpp"
#include "Beagle/Core/HistoryID.hpp"
#include "Beagle/Core/HistoryTrace.hpp"
#include "Beagle/Core/Operator.hpp"
#include "Beagle/Core/OperatorMap.hpp"
#include "Beagle/Core/BreederNode.hpp"
#include "Beagle/Core/BreederOp.hpp"
#include "Beagle/Core/ReplacementStrategyOp.hpp"
#include "Beagle/Core/EvaluationOp.hpp"
#include "Beagle/Core/Evolver.hpp"
#include "Beagle/Core/Algorithm.hpp"
#include "Beagle/Core/PackageAbstract.hpp"
#include "Beagle/Core/Package.hpp"

// Open MP helper functions
#if defined(BEAGLE_USE_OMP_R) || defined(BEAGLE_USE_OMP_NR)
#include "Beagle/Core/OpenMP.hpp"
#endif

#ifdef BEAGLE_HAVE_OPENMP
#include "Beagle/Core/OpenMP.hpp"
#include "Beagle/Core/RandomizerMulti.hpp"
#include <omp.h>
#endif //BEAGLE_HAVE_OPENMP

#endif //Beagle_Core_hpp
