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
 *  \file   Beagle/GP.hpp
 *  \brief  Umbrella header of the GP library.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Includes the Core and EC headers and every header of the GP library (link with
 *  `Beagle::GP`). It also defines the namespace Beagle::GP and the documentation
 *  groups of the library.
 */

/*!
 *  \namespace Beagle::GP
 *  \brief     Tree-based genetic programming: trees, primitives, GP operators and
 *    the GP context.
 *  \ingroup GPF
 */

/*!
 *  \defgroup GPF GP Framework
 *  \brief Tree-based genetic programming (Koza style), the `Beagle::GP` library.
 *
 *  In genetic programming the individuals are programs. The GP library
 *  represents a program as one or more trees (Beagle::GP::Tree) of primitives
 *  (Beagle::GP::Primitive): functions with arguments at the branches, terminals
 *  (variables, constants) at the leaves. An individual is evaluated by
 *  interpreting its first tree, from the root, with a Beagle::GP::Context that
 *  holds the call stack of the interpretation; each primitive computes its value
 *  from the values of its children, which it asks for with
 *  Beagle::GP::Primitive::getArgument() and related methods.
 *
 *  A GP program sets up the library in three steps: it builds the primitive sets
 *  (Beagle::GP::PrimitiveSet, one per kind of tree, gathered in a
 *  Beagle::GP::PrimitiveSuperSet), adds a Beagle::GP::PackageBase built with them to
 *  the Beagle::System (the package registers the GP classes in the factory, makes
 *  `GP-Context`, `GP-Tree`, `GP-Individual`, `GP-InitHalfOp`, `GP-CrossoverOp`,
 *  `GP-MutationStandardOp` and `GP-StatsCalcFitnessSimpleOp` the defaults of their
 *  concepts, and adds the primitive
 *  super set and the module vector to the system), and provides an evaluation
 *  operator derived from Beagle::GP::EvaluationOp. The configuration file then
 *  chooses the operators of the evolver.
 *
 *  The library has the plain GP operators (initialization, crossover, mutations),
 *  automatically defined functions (Beagle::GP::ADF with Beagle::GP::Argument),
 *  evolutionary module acquisition (Beagle::GP::Module), and a library of ready
 *  primitives (arithmetic, Boolean, bitwise). Strongly typed GP, and the
 *  operators that keep ADF and module calls valid, are in the STGP library.
 */

/*!
 *  \defgroup GPPop GP Population
 *  \ingroup GPF
 *  \brief The GP genotype and individual: trees of primitives.
 *
 *  A GP individual (Beagle::GP::Individual) is a bag of trees (Beagle::GP::Tree);
 *  the first is the main program, the others are automatically defined functions.
 *  Each tree is a vector of nodes in prefix order (see Beagle::GP::Tree for the
 *  layout and its invariants). The initialization operators of this group build
 *  the first trees within the depth and argument limits of the register.
 */

/*!
 *  \defgroup GPOp GP Operators
 *  \ingroup GPF
 *  \brief Initialization, crossover, mutation and statistics operators for GP trees.
 *
 *  The variation operators of the GP library work on the packed tree layout of
 *  Beagle::GP::Tree: they pick nodes, check the depth limit `gp.tree.maxdepth`, and
 *  splice ranges of nodes, retrying up to `gp.try` times when a choice breaks a
 *  limit. The plain operators do not check that the primitives they move remain
 *  valid in their new place; with ADFs, modules or typed primitives, use their
 *  constrained versions of the STGP library.
 */

/*!
 *  \defgroup GPSys GP System
 *  \ingroup GPF
 *  \brief The GP evolutionary context and the system components of GP: primitive
 *    sets and module storage.
 *
 *  Beagle::GP::Context extends the evolutionary context with what interpretation
 *  needs: the call stack of node indices, and the limits on the number of nodes
 *  executed and on the execution time. The primitive super set is the system
 *  component `GP-PrimitiveSuperSet`; the modules of evolutionary module
 *  acquisition are kept in the component `GP-ModuleVector`.
 */

#ifndef Beagle_GP_hpp
#define Beagle_GP_hpp


// Beagle generic components

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"

// GP framework

#include "Beagle/GP/ExecutionException.hpp"
#include "Beagle/GP/ResourcesExceededExecutionException.hpp"
#include "Beagle/GP/MaxNodesExecutionException.hpp"
#include "Beagle/GP/MaxTimeExecutionException.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Datum.hpp"
#include "Beagle/GP/Individual.hpp"
#include "Beagle/GP/Primitive.hpp"
#include "Beagle/GP/PrimitiveMap.hpp"
#include "Beagle/GP/PrimitiveSet.hpp"
#include "Beagle/GP/PrimitiveSuperSet.hpp"
#include "Beagle/GP/Tree.hpp"
#include "Beagle/GP/PrimitiveInline.hpp"
#include "Beagle/GP/FitnessKoza.hpp"
#include "Beagle/GP/StatsCalcFitnessSimpleOp.hpp"
#include "Beagle/GP/StatsCalcFitnessKozaOp.hpp"
#include "Beagle/GP/PrimitiveUsageStatsOp.hpp"
#include "Beagle/GP/CrossoverOp.hpp"
#include "Beagle/GP/MutationShrinkOp.hpp"
#include "Beagle/GP/MutationSwapOp.hpp"
#include "Beagle/GP/MutationInsertOp.hpp"
#include "Beagle/GP/MutationStandardOp.hpp"
#include "Beagle/GP/MutationSwapSubtreeOp.hpp"
#include "Beagle/GP/MutationEphemeralOpT.hpp"
#include "Beagle/GP/MutationEphemeralDoubleOp.hpp"
#include "Beagle/GP/InitializationOp.hpp"
#include "Beagle/GP/InitFullOp.hpp"
#include "Beagle/GP/InitGrowOp.hpp"
#include "Beagle/GP/InitHalfOp.hpp"
#include "Beagle/GP/EvaluationOp.hpp"
#include "Beagle/GP/TermMaxHitsOp.hpp"
#include "Beagle/GP/PackageBase.hpp"
#include "Beagle/GP/ModuleVectorComponent.hpp"
#include "Beagle/GP/ModuleCompressOp.hpp"
#include "Beagle/GP/ModuleExpandOp.hpp"

// GP Primitives

#include "Beagle/GP/TokenT.hpp"
#include "Beagle/GP/Invoker.hpp"
#include "Beagle/GP/Argument.hpp"
#include "Beagle/GP/ArgumentT.hpp"
#include "Beagle/GP/ADF.hpp"
#include "Beagle/GP/Module.hpp"
#include "Beagle/GP/EphemeralT.hpp"
#include "Beagle/GP/EphemeralDouble.hpp"
#include "Beagle/GP/AddT.hpp"
#include "Beagle/GP/SubtractT.hpp"
#include "Beagle/GP/MultiplyT.hpp"
#include "Beagle/GP/DivideT.hpp"
#include "Beagle/GP/Sin.hpp"
#include "Beagle/GP/Cos.hpp"
#include "Beagle/GP/Exp.hpp"
#include "Beagle/GP/Log.hpp"
#include "Beagle/GP/And.hpp"
#include "Beagle/GP/Or.hpp"
#include "Beagle/GP/Xor.hpp"
#include "Beagle/GP/Nand.hpp"
#include "Beagle/GP/Nor.hpp"
#include "Beagle/GP/Not.hpp"
#include "Beagle/GP/IfThenElseT.hpp"
#include "Beagle/GP/AbsT.hpp"
#include "Beagle/GP/BitwiseAnd.hpp"
#include "Beagle/GP/BitwiseOr.hpp"
#include "Beagle/GP/BitwiseXor.hpp"
#include "Beagle/GP/BitwiseNand.hpp"
#include "Beagle/GP/BitwiseNor.hpp"
#include "Beagle/GP/BitwiseNot.hpp"
#include "Beagle/GP/BatchT.hpp"
#include "Beagle/GP/BitBatchT.hpp"
#include "Beagle/GP/BatchDataT.hpp"
#include "Beagle/GP/UnaryMathT.hpp"
#include "Beagle/GP/LogicalBatchT.hpp"
#include "Beagle/GP/EphemeralBatchT.hpp"
#include "Beagle/GP/BatchPrimitives.hpp"

#endif // Beagle_GP_hpp
