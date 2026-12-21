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
 *  \file   Beagle-Examples/multiplexer/IfBitBatch.cpp
 *  \brief  Implementation of the class IfBitBatch.
 *  \author Christian Gagne
 */

#include "Beagle/GP.hpp"
#include "IfBitBatch.hpp"

#include <cstdint>

using namespace Beagle;


/*!
 *  \brief Constructs the primitive, with 3 arguments and the name `IF`.
 */
IfBitBatch::IfBitBatch() :
	Beagle::GP::Primitive(3, "IF")
{ }


#ifdef BEAGLE_HAVE_RTTI

/*!
 *  \brief Returns the type of an argument (strongly typed GP).
 *  \param inN Index of the argument, 0 to 2 (checked in Debug builds only).
 *  \param ioContext Unused.
 *  \return The type_info of Beagle::GP::BitBatch.
 */
const std::type_info* IfBitBatch::getArgType([[maybe_unused]] unsigned int inN, GP::Context& /*ioContext*/) const
{
	Beagle_AssertM(inN < 3);
	return &typeid(GP::BitBatch);
}


/*!
 *  \brief Returns the type of the value (strongly typed GP).
 *  \param ioContext Unused.
 *  \return The type_info of Beagle::GP::BitBatch.
 */
const std::type_info* IfBitBatch::getReturnType(GP::Context& /*ioContext*/) const
{
	return &typeid(GP::BitBatch);
}

#endif // BEAGLE_HAVE_RTTI


/*!
 *  \brief Executes the condition and both branches, then selects lane by lane.
 *  \param outDatum Result, a Beagle::GP::BitBatch: on each lane, the 2nd argument
 *    where the condition is true, the 3rd elsewhere.
 *  \param ioContext Evolutionary context, used to execute the child subtrees.
 */
void IfBitBatch::execute(GP::Datum& outDatum, GP::Context& ioContext)
{
	GP::BitBatch& lResult = castObjectT<GP::BitBatch&>(outDatum);
	GP::BitBatch  lCondition;
	GP::BitBatch  lElse;
	get1stArgument(lCondition, ioContext);
	get2ndArgument(lResult, ioContext);
	get3rdArgument(lElse, ioContext);
	for(unsigned int k = 0; k < GP::BitBatch::Words; ++k) {
		const std::uint64_t lMask = lCondition.word(k);
		lResult.word(k) = (lMask & lResult.word(k)) | ((~lMask) & lElse.word(k));
	}
}
