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
 *  \file   Beagle/GP/LogicalBatchT.hpp
 *  \brief  Definition and implementation of the class template GP::LogicalBatchT
 *    and of the word operations it applies.
 *  \author Christian Gagne
 *
 *  Declares the Boolean primitives on bit-packed batches: Beagle::GP::LogicalBatchT,
 *  its word operations (Beagle::GP::AndWord and the others) and its forms
 *  Beagle::GP::AndBatchT, Beagle::GP::OrBatchT, Beagle::GP::NotBatchT,
 *  Beagle::GP::NandBatchT, Beagle::GP::NorBatchT and Beagle::GP::XorBatchT.
 *  Since 4.1.0.
 */

#ifndef Beagle_GP_LogicalBatchT_hpp
#define Beagle_GP_LogicalBatchT_hpp

#include <cstdint>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/GP/Primitive.hpp"
#include "Beagle/GP/PrimitiveInline.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Datum.hpp"
#include "Beagle/GP/BitBatchT.hpp"

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI


namespace Beagle
{
namespace GP
{

/*!
 *  \brief Logical AND on 64 lanes, the operation of Beagle::GP::AndBatchT
 *    (Beagle::GP::And on each lane).
 *  \ingroup BoolPrimit
 *  \ingroup BatchGP
 */
struct AndWord
{
	static constexpr unsigned int Arity = 2;  //!< Number of arguments.

	/*!
	 *  \brief Returns the default name of the primitive.
	 *  \return `AND`.
	 */
	static const char* getDefaultName()
	{
		return "AND";
	}

	/*!
	 *  \brief Computes the operation on 64 lanes.
	 *  \param inA Lanes of the first argument.
	 *  \param inB Lanes of the second argument.
	 *  \return \p inA AND \p inB, bit by bit.
	 */
	static inline std::uint64_t apply(std::uint64_t inA, std::uint64_t inB)
	{
		return inA & inB;
	}
};


/*!
 *  \brief Logical OR on 64 lanes, the operation of Beagle::GP::OrBatchT
 *    (Beagle::GP::Or on each lane).
 *  \ingroup BoolPrimit
 *  \ingroup BatchGP
 */
struct OrWord
{
	static constexpr unsigned int Arity = 2;  //!< Number of arguments.

	/*!
	 *  \brief Returns the default name of the primitive.
	 *  \return `OR`.
	 */
	static const char* getDefaultName()
	{
		return "OR";
	}

	/*!
	 *  \brief Computes the operation on 64 lanes.
	 *  \param inA Lanes of the first argument.
	 *  \param inB Lanes of the second argument.
	 *  \return \p inA OR \p inB, bit by bit.
	 */
	static inline std::uint64_t apply(std::uint64_t inA, std::uint64_t inB)
	{
		return inA | inB;
	}
};


/*!
 *  \brief Logical NOT on 64 lanes, the operation of Beagle::GP::NotBatchT
 *    (Beagle::GP::Not on each lane).
 *  \ingroup BoolPrimit
 *  \ingroup BatchGP
 */
struct NotWord
{
	static constexpr unsigned int Arity = 1;  //!< Number of arguments.

	/*!
	 *  \brief Returns the default name of the primitive.
	 *  \return `NOT`.
	 */
	static const char* getDefaultName()
	{
		return "NOT";
	}

	/*!
	 *  \brief Computes the operation on 64 lanes.
	 *  \param inA Lanes of the argument.
	 *  \param inB Unused (a NOT has one argument).
	 *  \return NOT \p inA, bit by bit.
	 */
	static inline std::uint64_t apply(std::uint64_t inA, [[maybe_unused]] std::uint64_t inB)
	{
		return ~inA;
	}
};


/*!
 *  \brief Logical NAND on 64 lanes, the operation of Beagle::GP::NandBatchT
 *    (Beagle::GP::Nand on each lane).
 *  \ingroup BoolPrimit
 *  \ingroup BatchGP
 */
struct NandWord
{
	static constexpr unsigned int Arity = 2;  //!< Number of arguments.

	/*!
	 *  \brief Returns the default name of the primitive.
	 *  \return `NAND`.
	 */
	static const char* getDefaultName()
	{
		return "NAND";
	}

	/*!
	 *  \brief Computes the operation on 64 lanes.
	 *  \param inA Lanes of the first argument.
	 *  \param inB Lanes of the second argument.
	 *  \return NOT (\p inA AND \p inB), bit by bit.
	 */
	static inline std::uint64_t apply(std::uint64_t inA, std::uint64_t inB)
	{
		return ~(inA & inB);
	}
};


/*!
 *  \brief Logical NOR on 64 lanes, the operation of Beagle::GP::NorBatchT
 *    (Beagle::GP::Nor on each lane).
 *  \ingroup BoolPrimit
 *  \ingroup BatchGP
 */
struct NorWord
{
	static constexpr unsigned int Arity = 2;  //!< Number of arguments.

	/*!
	 *  \brief Returns the default name of the primitive.
	 *  \return `NOR`.
	 */
	static const char* getDefaultName()
	{
		return "NOR";
	}

	/*!
	 *  \brief Computes the operation on 64 lanes.
	 *  \param inA Lanes of the first argument.
	 *  \param inB Lanes of the second argument.
	 *  \return NOT (\p inA OR \p inB), bit by bit.
	 */
	static inline std::uint64_t apply(std::uint64_t inA, std::uint64_t inB)
	{
		return ~(inA | inB);
	}
};


/*!
 *  \brief Logical XOR on 64 lanes, the operation of Beagle::GP::XorBatchT
 *    (Beagle::GP::Xor on each lane).
 *  \ingroup BoolPrimit
 *  \ingroup BatchGP
 */
struct XorWord
{
	static constexpr unsigned int Arity = 2;  //!< Number of arguments.

	/*!
	 *  \brief Returns the default name of the primitive.
	 *  \return `XOR`.
	 */
	static const char* getDefaultName()
	{
		return "XOR";
	}

	/*!
	 *  \brief Computes the operation on 64 lanes.
	 *  \param inA Lanes of the first argument.
	 *  \param inB Lanes of the second argument.
	 *  \return \p inA XOR \p inB, bit by bit.
	 */
	static inline std::uint64_t apply(std::uint64_t inA, std::uint64_t inB)
	{
		return inA ^ inB;
	}
};


/*!
 *  \class LogicalBatchT Beagle/GP/LogicalBatchT.hpp "Beagle/GP/LogicalBatchT.hpp"
 *  \brief Boolean primitive on bit-packed batches: applies a word operation to the
 *    words of its arguments.
 *  \tparam B Batch type, a Beagle::GP::BitBatchT.
 *  \tparam Op Word operation: a class with `static constexpr unsigned int Arity`
 *    (1 or 2), `static const char* getDefaultName()` and `static std::uint64_t
 *    apply(std::uint64_t, std::uint64_t)` (the second word is unused by an
 *    operation of one argument), such as Beagle::GP::AndWord.
 *  \ingroup GPF
 *  \ingroup Primit
 *  \ingroup BoolPrimit
 *  \ingroup BatchGP
 *
 *  A primitive of `Op::Arity` arguments, named `Op::getDefaultName()` by
 *  default. It evaluates its children (all of them, as the scalar Boolean
 *  primitives do) and combines them 64 lanes at a time, so that each lane gets
 *  the value the scalar primitive (Beagle::GP::And, Beagle::GP::Or, ...)
 *  computes for that case. Padding lanes are combined like the others. With RTTI,
 *  the arguments and the value are of type \p B. Use the forms
 *  Beagle::GP::AndBatchT, Beagle::GP::OrBatchT, Beagle::GP::NotBatchT,
 *  Beagle::GP::NandBatchT, Beagle::GP::NorBatchT and Beagle::GP::XorBatchT.
 *
 *  \sa Beagle::GP::BitBatchT, Beagle::GP::IfThenElseT, Beagle::GP::PrimitiveSuperSet::addBatchPrimitives()
 */
template <class B, class Op>
class LogicalBatchT : public Primitive
{

	static_assert(BatchTraits<B>::IsBitBatch, "GP::LogicalBatchT works on bit batches (GP::BitBatchT)");
	static_assert((Op::Arity == 1) || (Op::Arity == 2), "A word operation has one or two arguments");

public:

	//! GP::LogicalBatchT allocator type.
	typedef AllocatorT<LogicalBatchT<B, Op>, Primitive::Alloc>
		Alloc;
	//! GP::LogicalBatchT handle type.
	typedef PointerT<LogicalBatchT<B, Op>, Primitive::Handle>
		Handle;
	//! GP::LogicalBatchT bag type.
	typedef ContainerT<LogicalBatchT<B, Op>, Primitive::Bag>
		Bag;

	explicit LogicalBatchT(std::string inName = Op::getDefaultName());
	//! Destructor.
	virtual ~LogicalBatchT()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual void execute(GP::Datum& outResult, GP::Context& ioContext);
};


/*!
 *  \brief Logical AND of two bit batches, named `AND`.
 *  \tparam B Batch type (Beagle::GP::BitBatch by default).
 *  \ingroup BatchGP
 */
template <class B = BitBatch>
using AndBatchT = LogicalBatchT<B, AndWord>;

/*!
 *  \brief Logical OR of two bit batches, named `OR`.
 *  \tparam B Batch type (Beagle::GP::BitBatch by default).
 *  \ingroup BatchGP
 */
template <class B = BitBatch>
using OrBatchT = LogicalBatchT<B, OrWord>;

/*!
 *  \brief Logical NOT of a bit batch, named `NOT`.
 *  \tparam B Batch type (Beagle::GP::BitBatch by default).
 *  \ingroup BatchGP
 */
template <class B = BitBatch>
using NotBatchT = LogicalBatchT<B, NotWord>;

/*!
 *  \brief Logical NAND of two bit batches, named `NAND`.
 *  \tparam B Batch type (Beagle::GP::BitBatch by default).
 *  \ingroup BatchGP
 */
template <class B = BitBatch>
using NandBatchT = LogicalBatchT<B, NandWord>;

/*!
 *  \brief Logical NOR of two bit batches, named `NOR`.
 *  \tparam B Batch type (Beagle::GP::BitBatch by default).
 *  \ingroup BatchGP
 */
template <class B = BitBatch>
using NorBatchT = LogicalBatchT<B, NorWord>;

/*!
 *  \brief Logical XOR of two bit batches, named `XOR`.
 *  \tparam B Batch type (Beagle::GP::BitBatch by default).
 *  \ingroup BatchGP
 */
template <class B = BitBatch>
using XorBatchT = LogicalBatchT<B, XorWord>;

}
}


/*!
 *  \brief Constructs a Boolean batch primitive of `Op::Arity` arguments.
 *  \param inName Name of the primitive; `Op::getDefaultName()` by default.
 */
template <class B, class Op>
Beagle::GP::LogicalBatchT<B, Op>::LogicalBatchT(std::string inName) :
	Beagle::GP::Primitive(Op::Arity, inName)
{ }


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type of an argument (strongly typed GP).
 *  \param inN Index of the argument, less than `Op::Arity` (checked in Debug builds only).
 *  \param ioContext Unused.
 *  \return The type_info of \p B.
 */
template <class B, class Op>
const std::type_info* Beagle::GP::LogicalBatchT<B, Op>::getArgType([[maybe_unused]] unsigned int inN,
                                                                   Beagle::GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	Beagle_AssertM(inN < Op::Arity);
	return &typeid(B);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type of the value (strongly typed GP).
 *  \param ioContext Unused.
 *  \return The type_info of \p B.
 */
template <class B, class Op>
const std::type_info* Beagle::GP::LogicalBatchT<B, Op>::getReturnType(Beagle::GP::Context& /*ioContext*/) const
{
	Beagle_StackTraceBeginM();
	return &typeid(B);
	Beagle_StackTraceEndM();
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Evaluates the children and combines them word by word.
 *  \param outResult Receives the value; it must be a \p B.
 *  \param ioContext Context of the interpretation, set to this node.
 */
template <class B, class Op>
void Beagle::GP::LogicalBatchT<B, Op>::execute(Beagle::GP::Datum& outResult, Beagle::GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	B& lResult = castObjectT<B&>(outResult);
	get1stArgument(lResult, ioContext);
	if constexpr(Op::Arity == 2) {
		B lArg2;
		get2ndArgument(lArg2, ioContext);
		for(unsigned int k = 0; k < B::Words; ++k) lResult.word(k) = Op::apply(lResult.word(k), lArg2.word(k));
	} else {
		for(unsigned int k = 0; k < B::Words; ++k) lResult.word(k) = Op::apply(lResult.word(k), 0);
	}
	Beagle_StackTraceEndM();
}


#endif // Beagle_GP_LogicalBatchT_hpp
