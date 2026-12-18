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
 *  \file   Beagle/STGP.hpp
 *  \brief  Umbrella header of the STGP library.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Includes the Core and GP headers and every header of the STGP library (link
 *  with `Beagle::STGP`). It also defines the namespace Beagle::STGP and the
 *  documentation group of the library.
 */

/*!
 *  \namespace Beagle::STGP
 *  \brief     Constrained GP: GP operators that validate every tree they build or
 *    change, for strongly typed GP, ADFs and modules.
 *  \ingroup STGPF
 */

/*!
 *  \defgroup STGPF STGP Framework
 *  \ingroup GPF
 *  \brief Constrained and strongly typed genetic programming, the `Beagle::STGP`
 *    library.
 *
 *  The plain operators of the GP library build and exchange subtrees without
 *  asking the primitives whether they accept their new position. That is enough
 *  when every primitive takes and returns the same type and the trees do not call
 *  each other, but not otherwise. The STGP library holds operators, derived from
 *  the GP ones, that keep every tree **valid**, in the sense of
 *  Beagle::GP::Primitive::validate():
 *  - **Strongly typed GP** (Montana, 1995): each primitive declares the type it
 *    returns (Beagle::GP::Primitive::getReturnType()) and the type of each argument
 *    (Beagle::GP::Primitive::getArgType()), as `std::type_info` pointers; NULL
 *    means "any type". Below the root, a node is valid when its return type
 *    equals the type its parent expects at that argument, or when either type is
 *    NULL. At the root, it must return the tree's root type
 *    (Beagle::GP::Tree::getRootType()); a tree without a root type (NULL)
 *    accepts any root, but a root returning NULL is refused when the tree has
 *    one.
 *  - **Automatically defined functions** (Beagle::GP::ADF): an ADF node of tree
 *    \e i may only call a tree \e j > \e i of the individual that has as many
 *    arguments as the call; an argument node (Beagle::GP::Argument) may only appear
 *    in a tree other than the first, with an index below the tree's number of
 *    arguments.
 *  - **Modules** (Beagle::GP::Module): a module call may not be nested in a call
 *    to the same module, and must have the module's number of arguments.
 *
 *  Validation reads the node's position from the call stack of the
 *  Beagle::GP::Context (Beagle::GP::Tree::setContextToNode() puts the path from the
 *  root on it), and the trees of the context's individual for the ADF checks.
 *  Beagle::GP::Tree::validateSubTree() checks a whole subtree, node by node.
 *
 *  The operators use validation in two ways:
 *  - **generate and test**: the crossover and the insert, shrink, swap and
 *    swap-subtree mutations make a change, validate the changed subtrees, and
 *    undo the change and try again (up to `gp.try` attempts) when it is refused;
 *  - **typed construction**: the initialization operators (and the standard
 *    mutation, which uses one of them) draw each node among the primitives of the
 *    type that its parent expects (Beagle::GP::PrimitiveSet::selectWithType()),
 *    validate it, and backtrack when no subtree can be completed below it.
 *
 *  A program installs the library with Beagle::STGP::PackageConstrained, after or
 *  instead of Beagle::GP::PackageBase; the package makes the constrained
 *  initialization, crossover and standard mutation the defaults of their concepts.
 *  The configuration file then names the operators, for example
 *  `GP-InitHalfConstrainedOp`, `GP-CrossoverConstrainedOp` and
 *  `GP-MutationStandardConstrainedOp`. Beagle::STGP::ValidateOp checks a whole
 *  deme, for debugging. The spambase example uses the library for its strongly
 *  typed primitives, and the parity and symbreg examples for their ADF and module
 *  configurations.
 */

#ifndef Beagle_STGP_hpp
#define Beagle_STGP_hpp


// Beagle generic components

#include "Beagle/Core.hpp"
#include "Beagle/GP.hpp"

// STGP framework

#include "Beagle/STGP/CrossoverConstrainedOp.hpp"
#include "Beagle/STGP/InitFullConstrainedOp.hpp"
#include "Beagle/STGP/InitGrowConstrainedOp.hpp"
#include "Beagle/STGP/InitHalfConstrainedOp.hpp"
#include "Beagle/STGP/MutationInsertConstrainedOp.hpp"
#include "Beagle/STGP/MutationShrinkConstrainedOp.hpp"
#include "Beagle/STGP/MutationStandardConstrainedOp.hpp"
#include "Beagle/STGP/MutationSwapConstrainedOp.hpp"
#include "Beagle/STGP/MutationSwapSubtreeConstrainedOp.hpp"
#include "Beagle/STGP/PackageConstrained.hpp"
#include "Beagle/STGP/ValidateOp.hpp"


#endif // Beagle_STGP_hpp
