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
 *  \brief  Implementation of the member templates
 *    GP::PrimitiveSuperSet::addBatchPrimitives() and
 *    GP::PrimitiveSuperSet::checkBatchPrimitives().
 *  \author Christian Gagne
 *
 *  Defines Beagle::GP::PrimitiveSuperSet::addBatchPrimitives(), which puts the
 *  batch versions of the predefined primitives in a primitive super set, and
 *  Beagle::GP::PrimitiveSuperSet::checkBatchPrimitives(), which checks that the
 *  primitive sets hold batch primitives. Included by Beagle/GP.hpp and
 *  Beagle/GP/EvaluationOp.hpp. Since 4.1.0.
 */

#ifndef Beagle_GP_BatchPrimitives_hpp
#define Beagle_GP_BatchPrimitives_hpp

#include <sstream>
#include <string>
#include <type_traits>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/InternalException.hpp"
#include "Beagle/Core/RunTimeException.hpp"
#include "Beagle/GP/PrimitiveSuperSet.hpp"
#include "Beagle/GP/Context.hpp"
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


/*!
 *  \brief Replaces the predefined primitives of the super set by their versions on
 *    a batch type, under the same names.
 *  \tparam B Batch type: a Beagle::GP::BatchT of float or double, or a
 *    Beagle::GP::BitBatchT.
 *
 *  Call it on the super set the program builds, before the configuration file
 *  is read (before Beagle::Evolver::initialize()). The super set predefines
 *  primitives on Beagle::Double, Beagle::Int and Beagle::Bool under names such
 *  as `ADD` and `ARG` (addBasicPrimitives()), and a primitive set inserted in
 *  code does not replace them (insert() keeps the names already in the map). A
 *  configuration file or milestone that lists a primitive set (the
 *  `GP-PrimitiveSuperSet` element of `symbreg-adfs.conf`) takes its primitives
 *  from that map, so a batch program would get scalar primitives, and its
 *  generic ADF and module arguments (`ARG`) would return Beagle::Double. This
 *  method puts batch primitives in the map instead (addPrimitive() with
 *  replacement):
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
 *  `IFTEI`, `ARGI`, ...) are left as they are. To use batches of both kinds,
 *  call the method once for each.
 *
 *  The replacement holds for the whole super set: a program that mixes scalar
 *  and batch trees (a scalar Double ADF called from a batch tree, for example)
 *  gets the batch `ARG` and `E` in every set read from a file; give its scalar
 *  sets their own primitive names.
 *
 *  \warning A batch tree must hold only batch primitives: a scalar primitive
 *  over batch data (a scalar `ADD` over a Beagle::GP::TokenT on \p B) writes a
 *  batch into a scalar datum, which is undefined behaviour in a Release build.
 *  Strongly typed initialization rejects such trees, plain GP does not;
 *  Beagle::GP::EvaluationOp::runChunks() therefore calls checkBatchPrimitives()
 *  before its first run.
 */
template <class B>
void Beagle::GP::PrimitiveSuperSet::addBatchPrimitives()
{
	Beagle_StackTraceBeginM();
	static_assert(BatchTraits<B>::IsBatch, "addBatchPrimitives needs a batch type (GP::BatchT or GP::BitBatchT)");
	if constexpr(BatchTraits<B>::IsBitBatch) {
		addPrimitive(new GP::AndBatchT<B>, true);
		addPrimitive(new GP::OrBatchT<B>, true);
		addPrimitive(new GP::NotBatchT<B>, true);
		addPrimitive(new GP::NandBatchT<B>, true);
		addPrimitive(new GP::NorBatchT<B>, true);
		addPrimitive(new GP::XorBatchT<B>, true);
		addPrimitive(new GP::IfThenElseT<B>("IFTEB"), true);
		addPrimitive(new GP::ArgumentT<B>(GP::Argument::eCaching, GP::Argument::eGenerator, "ARGB"), true);
	} else {
		typedef typename BatchTraits<B>::Value Value;
		static_assert(std::is_same<Value, double>::value || std::is_same<Value, float>::value,
		              "addBatchPrimitives needs a batch of float or double, or a bit batch");
		addPrimitive(new GP::AddT<B>, true);
		addPrimitive(new GP::SubtractT<B>, true);
		addPrimitive(new GP::MultiplyT<B>, true);
		addPrimitive(new GP::DivideT<B>, true);
		addPrimitive(new GP::AbsT<B>, true);
		addPrimitive(new GP::SinT<B>, true);
		addPrimitive(new GP::CosT<B>, true);
		addPrimitive(new GP::ExpT<B>, true);
		addPrimitive(new GP::LogT<B>, true);
		addPrimitive(new GP::IfThenElseT<B>("IFTE"), true);
		addPrimitive(new GP::EphemeralBatchT<B>, true);
		addPrimitive(new GP::ArgumentT<B>, true);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks that every primitive of every set returns the batch type.
 *  \tparam B Batch type of the programs.
 *  \param ioContext GP context, passed to Beagle::GP::Primitive::getReturnType().
 *  \throw Beagle::RunTimeException If a primitive of a set returns a type other
 *    than \p B; the message names the primitive, its set and both types.
 *
 *  A primitive passes if its return type is \p B, or if it has no fixed type
 *  (a NULL type: the `ADF` and `MODULE` generators), or if it declares no type
 *  at all (Beagle::GP::Primitive::getReturnType() not overridden, which throws
 *  Beagle::InternalException; such a primitive cannot be checked). The usual
 *  failure is a predefined scalar primitive (Double `ADD`, `ARG`, `E`) in a set
 *  read from a configuration file, when addBatchPrimitives() was not called, or
 *  was called after the configuration was read.
 *
 *  Beagle::GP::EvaluationOp::runChunks() calls it once per operator, at its first
 *  call. A program whose batch trees mix datum types (strongly typed GP with
 *  several batch types) fails the check and runs its chunks itself. Without
 *  RTTI (`BEAGLE_HAVE_RTTI`), the method checks nothing.
 */
template <class B>
void Beagle::GP::PrimitiveSuperSet::checkBatchPrimitives([[maybe_unused]] GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
#ifdef BEAGLE_HAVE_RTTI
	for(unsigned int i = 0; i < mPrimitSets.size(); ++i) {
		const GP::PrimitiveSet& lSet = *mPrimitSets[i];
		for(unsigned int j = 0; j < lSet.size(); ++j) {
			const std::type_info* lType = NULL;
			try {
				lType = lSet[j]->getReturnType(ioContext);
			} catch(Beagle::InternalException&) {
				continue;  // A primitive that declares no type.
			}
			if((lType == NULL) || (*lType == typeid(B))) continue;
			std::ostringstream lOSS;
			lOSS << "The primitive '" << lSet[j]->getName() << "' of the " << uint2ordinal(i + 1);
			lOSS << " primitive set returns the type '" << lType->name() << "', not the batch type '";
			lOSS << typeid(B).name() << "' of the evaluation. A scalar primitive in a batch tree ";
			lOSS << "corrupts memory. If it is a predefined primitive read from a configuration file, ";
			lOSS << "call GP::PrimitiveSuperSet::addBatchPrimitives() before the configuration is read.";
			throw Beagle_RunTimeExceptionM(lOSS.str());
		}
	}
#endif // BEAGLE_HAVE_RTTI
	Beagle_StackTraceEndM();
}


#endif // Beagle_GP_BatchPrimitives_hpp
