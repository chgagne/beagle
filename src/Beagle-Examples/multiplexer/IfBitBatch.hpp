/*
 *  Boolean 11-multiplexer (multiplexer)
 *  Copyright (C) 2006-2026 by Christian Gagne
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
 *  \file   Beagle-Examples/multiplexer/IfBitBatch.hpp
 *  \brief  Definition of the class IfBitBatch.
 *  \author Christian Gagne
 *
 *  Declares IfBitBatch, the if-then-else primitive of the multiplexer-batch example.
 */

#ifndef IfBitBatch_hpp
#define IfBitBatch_hpp

#include "Beagle/GP.hpp"
#include <string>

#ifdef BEAGLE_HAVE_RTTI
#include <typeinfo>
#endif // BEAGLE_HAVE_RTTI


/*!
 *  \class IfBitBatch IfBitBatch.hpp "IfBitBatch.hpp"
 *  \brief Batch form of IfBoolean: `IF` on Beagle::GP::BitBatch values, lane by
 *    lane, its 2nd argument where its 1st is true, its 3rd elsewhere.
 *  \ingroup MultiplexerBatch
 *
 *  What a user primitive changes for batch evaluation (see the group BatchGP):
 *  the datum is a batch of 2048 cases, and different cases take different
 *  branches, so execute() evaluates the condition and **both** branches, then
 *  selects each lane with word operations, 64 cases at a time. The value of each
 *  lane is the one IfBoolean computes for that case, since no primitive of the
 *  example has side effects; but every node of both branches is executed and
 *  counted (see Beagle::GP::Context, Execution limits). The name and arity are
 *  those of IfBoolean, so that both programs draw the same trees. Unlike
 *  IfBoolean, it declares its types (Beagle::GP::BitBatch for the three
 *  arguments and the value), which the plain GP operators of the example do not
 *  use but Beagle::GP::PrimitiveSuperSet::checkBatchPrimitives() does.
 *
 *  \par Threading and life cycle
 *  The primitive has no state, so it may run in several OpenMP threads at once.
 */
class IfBitBatch : public Beagle::GP::Primitive
{

public:

	//! IfBitBatch allocator type.
	typedef Beagle::AllocatorT<IfBitBatch, Beagle::GP::Primitive::Alloc>
		Alloc;
	//! IfBitBatch handle type.
	typedef Beagle::PointerT<IfBitBatch, Beagle::GP::Primitive::Handle>
		Handle;
	//! IfBitBatch bag type.
	typedef Beagle::ContainerT<IfBitBatch, Beagle::GP::Primitive::Bag>
		Bag;

	explicit IfBitBatch();
	//! Destructs the primitive.
	virtual ~IfBitBatch()
	{ }

#ifdef BEAGLE_HAVE_RTTI
	virtual const std::type_info* getArgType(unsigned int inN, Beagle::GP::Context& ioContext) const;
	virtual const std::type_info* getReturnType(Beagle::GP::Context& ioContext) const;
#endif // BEAGLE_HAVE_RTTI

	virtual void execute(Beagle::GP::Datum& outDatum, Beagle::GP::Context& ioContext);
};


#endif // IfBitBatch_hpp
