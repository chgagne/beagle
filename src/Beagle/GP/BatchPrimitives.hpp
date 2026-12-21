/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2026 by Christian Gagne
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
 *  \file   Beagle/GP/BatchPrimitives.hpp
 *  \brief  Definition of the function template GP::addBatchPrimitives().
 *  \author Christian Gagne
 *
 *  Declares Beagle::GP::addBatchPrimitives(), which puts the batch versions of
 *  the predefined primitives in a primitive super set. Since 4.1.0.
 */

#ifndef Beagle_GP_BatchPrimitives_hpp
#define Beagle_GP_BatchPrimitives_hpp

#include <type_traits>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/GP/PrimitiveSuperSet.hpp"
#include "Beagle/GP/Argument.hpp"
#include "Beagle/GP/ArgumentT.hpp"
#include "Beagle/GP/AddT.hpp"
#include "Beagle/GP/SubtractT.hpp"
#include "Beagle/GP/MultiplyT.hpp"
#include "Beagle/GP/DivideT.hpp"
#include "Beagle/GP/AbsT.hpp"
#include "Beagle/GP/IfThenElseT.hpp"
#include "Beagle/GP/UnaryMathT.hpp"
#include "Beagle/GP/EphemeralBatchT.hpp"
#include "Beagle/GP/LogicalBatchT.hpp"
#include "Beagle/GP/BatchT.hpp"
#include "Beagle/GP/BitBatchT.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \brief Replaces the predefined primitives of a super set by their versions on a
 *    batch type, under the same names.
 *  \tparam B Batch type: a Beagle::GP::BatchT of a floating-point type, or a
 *    Beagle::GP::BitBatchT.
 *  \param ioSuperSet Super set whose map of primitives is changed; call before
 *    the configuration file is read (before Beagle::Evolver::initialize()).
 *  \ingroup BatchGP
 *
 *  The super set predefines primitives on Beagle::Double, Beagle::Int and
 *  Beagle::Bool under names such as `ADD` and `ARG` (see
 *  Beagle::GP::PrimitiveSuperSet), and a primitive set inserted in code does not
 *  replace them (Beagle::GP::PrimitiveSuperSet::insert() keeps the names
 *  already in the map). A configuration file or milestone that lists a
 *  primitive set (the `GP-PrimitiveSuperSet` element of `symbreg-adfs.conf`)
 *  takes its primitives from that map, so a batch program would get scalar
 *  primitives, and its generic ADF and module arguments (`ARG`) would return
 *  Beagle::Double: strongly typed initialization cannot build a tree, and an
 *  unconstrained one would run scalar primitives on batch data. This function
 *  puts batch primitives in the map instead (Beagle::GP::PrimitiveSuperSet::addPrimitive()
 *  with replacement):
 *
 *  | \p B | Names | Primitives |
 *  |---|---|---|
 *  | Beagle::GP::BatchT | `ADD`, `SUB`, `MUL`, `DIV`, `ABS` | Beagle::GP::AddT, Beagle::GP::SubtractT, Beagle::GP::MultiplyT, Beagle::GP::DivideT, Beagle::GP::AbsT on \p B |
 *  | | `SIN`, `COS`, `EXP`, `LOG` | Beagle::GP::SinT, Beagle::GP::CosT, Beagle::GP::ExpT, Beagle::GP::LogT on \p B |
 *  | | `IFTE` | Beagle::GP::IfThenElseT on \p B |
 *  | | `E` | Beagle::GP::EphemeralBatchT on \p B (draws as Beagle::GP::EphemeralDouble) |
 *  | | `ARG` | Beagle::GP::ArgumentT on \p B (eCaching): the arguments of `ADF` and `MODULE` |
 *  | Beagle::GP::BitBatchT | `AND`, `OR`, `NOT`, `NAND`, `NOR`, `XOR` | Beagle::GP::LogicalBatchT on \p B |
 *  | | `IFTEB` | Beagle::GP::IfThenElseT on \p B |
 *  | | `ARGB` | Beagle::GP::ArgumentT on \p B (eCaching): the arguments of `ADFB` and `MODULEB` |
 *
 *  The invokers `ADF` and `MODULE` (and their `B` forms) take the type of their
 *  arguments from the argument primitive and their value from the called tree,
 *  so they work on batches as they are. The primitives on Beagle::Int (`ADDI`,
 *  `IFTEI`, `ARGI`, ...) are left as they are. The names a primitive set inserted
 *  in code holds are its own primitives in that set; the map only matters for
 *  primitive sets read from a file. To use batches of both kinds, call the
 *  function once for each.
 */
template <class B>
void addBatchPrimitives(GP::PrimitiveSuperSet& ioSuperSet)
{
	static_assert(BatchTraits<B>::IsBatch, "GP::addBatchPrimitives needs a batch type (GP::BatchT or GP::BitBatchT)");
	if constexpr(BatchTraits<B>::IsBitBatch) {
		ioSuperSet.addPrimitive(new GP::AndBatchT<B>, true);
		ioSuperSet.addPrimitive(new GP::OrBatchT<B>, true);
		ioSuperSet.addPrimitive(new GP::NotBatchT<B>, true);
		ioSuperSet.addPrimitive(new GP::NandBatchT<B>, true);
		ioSuperSet.addPrimitive(new GP::NorBatchT<B>, true);
		ioSuperSet.addPrimitive(new GP::XorBatchT<B>, true);
		ioSuperSet.addPrimitive(new GP::IfThenElseT<B>("IFTEB"), true);
		ioSuperSet.addPrimitive(new GP::ArgumentT<B>(GP::Argument::eCaching, GP::Argument::eGenerator, "ARGB"), true);
	} else {
		static_assert(std::is_floating_point<typename BatchTraits<B>::Value>::value,
		              "GP::addBatchPrimitives needs a batch of a floating-point type or a bit batch");
		ioSuperSet.addPrimitive(new GP::AddT<B>, true);
		ioSuperSet.addPrimitive(new GP::SubtractT<B>, true);
		ioSuperSet.addPrimitive(new GP::MultiplyT<B>, true);
		ioSuperSet.addPrimitive(new GP::DivideT<B>, true);
		ioSuperSet.addPrimitive(new GP::AbsT<B>, true);
		ioSuperSet.addPrimitive(new GP::SinT<B>, true);
		ioSuperSet.addPrimitive(new GP::CosT<B>, true);
		ioSuperSet.addPrimitive(new GP::ExpT<B>, true);
		ioSuperSet.addPrimitive(new GP::LogT<B>, true);
		ioSuperSet.addPrimitive(new GP::IfThenElseT<B>("IFTE"), true);
		ioSuperSet.addPrimitive(new GP::EphemeralBatchT<B>, true);
		ioSuperSet.addPrimitive(new GP::ArgumentT<B>, true);
	}
}

}
}

#endif // Beagle_GP_BatchPrimitives_hpp
