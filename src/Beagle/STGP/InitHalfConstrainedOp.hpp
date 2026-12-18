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
 *  \file   Beagle/STGP/InitHalfConstrainedOp.hpp
 *  \brief  Definition of the class STGP::InitHalfConstrainedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::STGP::InitHalfConstrainedOp, the ramped half-and-half
 *  initialization that builds valid, typed trees.
 */

#ifndef Beagle_STGP_InitHalfConstrainedOp_hpp
#define Beagle_STGP_InitHalfConstrainedOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/EC/InitializationOp.hpp"
#include "Beagle/STGP/InitFullConstrainedOp.hpp"
#include "Beagle/STGP/InitGrowConstrainedOp.hpp"


namespace Beagle
{
namespace STGP
{

/*!
 *  \class InitHalfConstrainedOp Beagle/STGP/InitHalfConstrainedOp.hpp "Beagle/STGP/InitHalfConstrainedOp.hpp"
 *  \brief Ramped half-and-half initialization of valid, typed trees.
 *  \ingroup STGPF
 *  \ingroup GPOp
 *  \ingroup GPPop
 *
 *  The constrained version of Beagle::GP::InitHalfOp, and the default
 *  `InitializationOp` concept once Beagle::STGP::PackageConstrained is installed.
 *  It holds a Beagle::STGP::InitFullConstrainedOp and a
 *  Beagle::STGP::InitGrowConstrainedOp, and initTree() hands each tree to one of
 *  them, with probability 1/2 each.
 *
 *  \par Algorithm
 *  Beagle::GP::InitializationOp::initIndividual() draws the depth of each tree
 *  uniformly between `gp.init.mindepth` and `gp.init.maxdepth`; initTree() then
 *  builds a full tree of that depth or a grown tree with leaves between
 *  `gp.init.mindepth` and that depth. Over a population this gives Koza's (1992)
 *  ramped half-and-half: trees of every depth in the range, half of them full.
 *  The typed search, its backtracking and its limits are described in
 *  Beagle::STGP::InitFullConstrainedOp and Beagle::STGP::InitGrowConstrainedOp.
 *
 *  \par Register parameters
 *  No parameter of its own. registerParams() registers those of the two
 *  operators it holds: `gp.try` (UInt, 2), `gp.init.kozagrow` (Bool, false), and
 *  the parameters of Beagle::GP::InitializationOp and
 *  Beagle::EC::InitializationOp (`gp.init.mindepth`, `gp.init.maxdepth`,
 *  `gp.init.mintree`, `gp.init.maxtree`, `gp.tree.minargs`, `gp.tree.maxargs`,
 *  `ec.repro.prob` by default, `ec.pop.size`, `ec.init.seedsfile`). The
 *  reproduction probability key given to the constructor is passed to both.
 *
 *  \par XML
 *  The element has the operator's name and an optional attribute `repropb`, the
 *  register key of the reproduction probability of this operator (the two
 *  operators it holds keep the key given to the constructor):
 *  \code{.xml}
 *  <GP-InitHalfConstrainedOp/>
 *  \endcode
 *
 *  \sa Beagle::GP::InitHalfOp, Beagle::STGP::InitFullConstrainedOp,
 *      Beagle::STGP::InitGrowConstrainedOp
 */
class InitHalfConstrainedOp : public GP::InitializationOp
{

public:

	//! STGP::InitHalfConstrainedOp allocator type.
	typedef AllocatorT<InitHalfConstrainedOp, Beagle::GP::InitializationOp::Alloc>
		Alloc;
	//! STGP::InitHalfConstrainedOp handle type.
	typedef PointerT<InitHalfConstrainedOp, Beagle::GP::InitializationOp::Handle>
		Handle;
	//! STGP::InitHalfConstrainedOp bag type.
	typedef ContainerT<InitHalfConstrainedOp, Beagle::GP::InitializationOp::Bag>
		Bag;

	explicit InitHalfConstrainedOp(std::string inReproProbaName = "ec.repro.prob",
	                               std::string inName = "GP-InitHalfConstrainedOp");
	//! Destructor.
	virtual ~InitHalfConstrainedOp()
	{ }

	virtual void         registerParams(Beagle::System& ioSystem);
	virtual unsigned int initTree(GP::Tree&    outTree,
	                              unsigned int inMinDepth,
	                              unsigned int inMaxDepth,
	                              GP::Context& ioContext) const;

protected:

	InitFullConstrainedOp mInitFullOp;  //!< Builds the full trees.
	InitGrowConstrainedOp mInitGrowOp;  //!< Builds the grown trees.
};

}
}

#endif // Beagle_STGP_InitHalfConstrainedOp_hpp
