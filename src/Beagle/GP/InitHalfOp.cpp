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
 *  \file   Beagle/GP/InitHalfOp.cpp
 *  \brief  Source code of class GP::InitHalfOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

#include <sstream>

using namespace Beagle;


/*!
 *  \brief Constructs a ramped half-and-half initialization operator.
 *  \param inReproProbaName Register key of the reproduction probability (see
 *    Beagle::GP::InitializationOp), also given to the two inner operators.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 *    The inner operators keep their default names.
 */
GP::InitHalfOp::InitHalfOp(std::string inReproProbaName, std::string inName) :
	Beagle::GP::InitializationOp(inReproProbaName, inName),
	mInitFullOp(inReproProbaName),
	mInitGrowOp(inReproProbaName)
{ }


/*!
 *  \brief Registers the parameters of this operator and of its two inner operators.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  The three operators register the same keys, so they share one entry for
 *  each; the inner grow operator adds `gp.init.kozagrow`.
 */
void GP::InitHalfOp::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	Beagle::GP::InitializationOp::registerParams(ioSystem);
	mInitFullOp.registerParams(ioSystem);
	mInitGrowOp.registerParams(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Builds a tree with the full method or the grow method, chosen at random.
 *  \param outTree Tree that receives the nodes (see
 *    Beagle::GP::InitializationOp::initTree()).
 *  \param inMinDepth Minimum depth, passed on (ignored by the full method).
 *  \param inMaxDepth Maximum depth, passed on.
 *  \param ioContext GP context; its randomizer draws the choice.
 *  \return Number of nodes added.
 *
 *  Calls Beagle::GP::InitFullOp::initTree() if a uniform draw in [0, 1) is below
 *  0.5, Beagle::GP::InitGrowOp::initTree() otherwise.
 */
unsigned int GP::InitHalfOp::initTree(GP::Tree&    outTree,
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
