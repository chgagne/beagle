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
 *  \file   Beagle/GP/InitHalfOp.hpp
 *  \brief  Definition of the class GP::InitHalfOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::InitHalfOp, the ramped half-and-half initialization of
 *  GP trees.
 */

#ifndef Beagle_GP_InitHalfOp_hpp
#define Beagle_GP_InitHalfOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/EC/InitializationOp.hpp"
#include "Beagle/GP/InitFullOp.hpp"
#include "Beagle/GP/InitGrowOp.hpp"


namespace Beagle
{
namespace GP
{

/*!
 *  \class InitHalfOp Beagle/GP/InitHalfOp.hpp "Beagle/GP/InitHalfOp.hpp"
 *  \brief Ramped half-and-half initialization: each tree is built by the full or
 *    the grow method, with equal probability.
 *  \ingroup GPF
 *  \ingroup GPOp
 *  \ingroup GPPop
 *
 *  Koza's (1992) ramped half-and-half, the default GP initialization
 *  (`InitializationOp` concept of the factory) and the one most shipped GP
 *  configurations use. Beagle::GP::InitializationOp draws the depth of each tree uniformly
 *  in [`gp.init.mindepth`, `gp.init.maxdepth`] (the ramp); for each tree,
 *  initTree() then draws a uniform number in [0, 1) and calls the full method
 *  (Beagle::GP::InitFullOp) if it is below 0.5, the grow method
 *  (Beagle::GP::InitGrowOp) otherwise. The choice is made per tree, not per
 *  individual. The population thus holds, at each depth, about as many full
 *  (bushy) trees as grown (irregular) ones, which gives a diverse start.
 *
 *  \par Register parameters
 *  None of its own. It registers, through its two inner operators, the
 *  parameters of Beagle::GP::InitializationOp and `gp.init.kozagrow` of
 *  Beagle::GP::InitGrowOp, which applies to the trees built by the grow method.
 *  All share the same register entries.
 *
 *  \par XML
 *  `<GP-InitHalfOp/>`, with the optional `repropb` attribute of
 *  Beagle::GP::InitializationOp.
 *
 *  \sa Beagle::GP::InitializationOp, Beagle::GP::InitFullOp,
 *      Beagle::GP::InitGrowOp, Beagle::STGP::InitHalfConstrainedOp
 */
class InitHalfOp : public GP::InitializationOp
{

public:

	//! GP::InitHalfOp allocator type.
	typedef AllocatorT<InitHalfOp, Beagle::GP::InitializationOp::Alloc>
		Alloc;
	//! GP::InitHalfOp handle type.
	typedef PointerT<InitHalfOp, Beagle::GP::InitializationOp::Handle>
		Handle;
	//! GP::InitGrowOp bag type.
	typedef ContainerT<InitHalfOp, Beagle::GP::InitializationOp::Bag>
		Bag;

	explicit InitHalfOp(std::string inReproProbaName = "ec.repro.prob",
	                    std::string inName = "GP-InitHalfOp");
	//! Destructor.
	virtual ~InitHalfOp()
	{ }

	virtual void         registerParams(Beagle::System& ioSystem);
	virtual unsigned int initTree(GP::Tree&    outTree,
	                              unsigned int inMinDepth,
	                              unsigned int inMaxDepth,
	                              GP::Context& ioContext) const;

protected:

	GP::InitFullOp mInitFullOp;  //!< Inner operator for the full method; only its initTree() is used.
	GP::InitGrowOp mInitGrowOp;  //!< Inner operator for the grow method; only its initTree() is used.
};

}
}

#endif // Beagle_GP_InitHalfOp_hpp
