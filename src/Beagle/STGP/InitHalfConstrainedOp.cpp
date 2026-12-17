/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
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
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/STGP/InitHalfConstrainedOp.cpp
 *  \brief  Source code of class STGP::InitHalfConstrainedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/STGP.hpp"

#include <sstream>

using namespace Beagle;


/*!
 *  \brief Constructs a constrained half-and-half initialization operator.
 *  \param inReproProbaName Register key of the reproduction probability, also
 *    given to the full and grow operators held.
 *  \param inName Name of the operator, used as its XML tag.
 */
STGP::InitHalfConstrainedOp::InitHalfConstrainedOp(std::string inReproProbaName,
                                                   std::string inName) :
	Beagle::GP::InitializationOp(inReproProbaName, inName),
	mInitFullOp(inReproProbaName),
	mInitGrowOp(inReproProbaName)
{ }


/*!
 *  \brief Registers the parameters of this operator and of the two operators it
 *    holds.
 *  \param ioSystem System whose register receives the parameters.
 */
void STGP::InitHalfConstrainedOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle::GP::InitializationOp::registerParams(ioSystem);
	mInitFullOp.registerParams(ioSystem);
	mInitGrowOp.registerParams(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Builds a valid tree with the full or the grow method, with probability
 *    1/2 each.
 *  \param outTree Tree to fill (see Beagle::STGP::InitFullConstrainedOp::initTree()).
 *  \param inMinDepth Minimum depth of the leaves; used by the grow method only.
 *  \param inMaxDepth Depth of a full tree, maximum depth of a grown tree.
 *  \param ioContext Context; its randomizer makes the choice.
 *  \return Size of the tree or subtree built, as returned by the method chosen.
 */
unsigned int STGP::InitHalfConstrainedOp::initTree(GP::Tree&    outTree,
                                                   unsigned int inMinDepth,
                                                   unsigned int inMaxDepth,
                                                   GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	if(ioContext.getSystem().getRandomizer().rollUniform(0.0, 1.0) < 0.5)
		return mInitFullOp.initTree(outTree, inMinDepth, inMaxDepth, ioContext);
	return mInitGrowOp.initTree(outTree, inMinDepth, inMaxDepth, ioContext);
	Beagle_StackTraceEndM();
}
