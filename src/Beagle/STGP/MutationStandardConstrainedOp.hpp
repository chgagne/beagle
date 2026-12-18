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
 *  \file   Beagle/STGP/MutationStandardConstrainedOp.hpp
 *  \brief  Definition of the class STGP::MutationStandardConstrainedOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::STGP::MutationStandardConstrainedOp, the standard (subtree)
 *  mutation that keeps the trees valid.
 */

#ifndef Beagle_STGP_MutationStandardConstrainedOp_hpp
#define Beagle_STGP_MutationStandardConstrainedOp_hpp

#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/EC/MutationOp.hpp"
#include "Beagle/Core/UInt.hpp"
#include "Beagle/Core/Float.hpp"
#include "Beagle/Core/Bool.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Individual.hpp"
#include "Beagle/GP/MutationStandardOp.hpp"
#include "Beagle/STGP/InitGrowConstrainedOp.hpp"

namespace Beagle
{
namespace STGP
{

/*!
 *  \class MutationStandardConstrainedOp Beagle/STGP/MutationStandardConstrainedOp.hpp "Beagle/STGP/MutationStandardConstrainedOp.hpp"
 *  \brief Standard (subtree) mutation that keeps the trees valid: a subtree is
 *    replaced by a new, typed one.
 *  \ingroup STGPF
 *  \ingroup GPOp
 *
 *  The constrained version of Beagle::GP::MutationStandardOp, Koza's (1992)
 *  mutation, and the default `MutationOp` concept once
 *  Beagle::STGP::PackageConstrained is installed. A node is chosen and its subtree
 *  is replaced by a subtree grown in place by an initialization operator, by
 *  default a Beagle::STGP::InitGrowConstrainedOp. The constrained initialization
 *  operators build the subtree with the type that the node's parent expects and
 *  validate each node they add (see Beagle::STGP::InitFullConstrainedOp), so the
 *  result is valid without a later check.
 *
 *  \par Algorithm
 *  -# A node is drawn uniformly among all the nodes of the individual, which
 *     chooses the tree with a probability proportional to its size.
 *  -# With \e u the depth of the node (root at depth 1) and \e D
 *     `gp.tree.maxdepth`, the mutation fails if \f$u > D\f$ (a tree made deeper
 *     than the limit by another operator, such as `GP-ModuleExpandOp`). Otherwise
 *     the new subtree may have depth
 *     \f$\min(D - u + 1, R)\f$, where \e R is `gp.mutstd.maxdepth`, so that the
 *     tree stays within \e D.
 *  -# A new tree object (with the old tree's primitive set index and number of
 *     arguments) receives the nodes before the chosen node and replaces the old
 *     tree in the individual. The context's call stack holds the ancestors of the
 *     node, so the initialization operator knows the parent and the argument
 *     rank of the subtree it adds.
 *  -# Up to `gp.try` times, the initialization operator's initTree() is called
 *     with a minimum depth of 1 and the maximum depth above, until it returns a
 *     non-empty subtree. The constrained initialization operators never return
 *     an empty subtree (they retry without limit), so the first call decides; if
 *     every call returns 0, the old tree is put back and the mutation fails.
 *  -# The nodes after the old subtree are appended and the subtree size of every
 *     ancestor is corrected by the difference of size.
 *
 *  \par
 *  The new tree object does not keep a root type set on the old one with
 *  Beagle::GP::Tree::setRootType().
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.try` | UInt | 2 | Number of calls to the initialization operator; 0 means no mutation. Shared with the other GP operators. |
 *  The operator also uses those registered by Beagle::GP::MutationStandardOp:
 *  `gp.mutstd.indpb` (Double, 0.05; the constructor's \c inMutationPbName), the
 *  probability that an individual is mutated; `gp.tree.maxdepth` (UInt, 17); and
 *  `gp.mutstd.maxdepth` (UInt, 5; the constructor's \c inMaxRegenDepthName), the
 *  maximum depth of a new subtree. The initialization operator's parameters
 *  (for the default one, see Beagle::STGP::InitGrowConstrainedOp) are registered
 *  too; its depth parameters `gp.init.mindepth` and `gp.init.maxdepth` are not
 *  used by the mutation.
 *
 *  \par XML
 *  The element has the operator's name and two optional attributes, the
 *  register keys of the mutation probability (`mutationpb`) and of the maximum
 *  regeneration depth (`maxdepth`). The initialization operator is set by the
 *  constructor only.
 *  \code{.xml}
 *  <GP-MutationStandardConstrainedOp/>
 *  <GP-MutationStandardConstrainedOp mutationpb="gp.mutstd.indpb" maxdepth="gp.mutstd.maxdepth"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() also registers the parameters of the initialization operator,
 *  and init() initializes it (Beagle::GP::MutationStandardOp::init()). The
 *  parameters are read at each mutate(). Under OpenMP,
 *  Beagle::EC::MutationOp::operate() mutates the individuals in parallel, each
 *  thread with its own context and randomizer; the initialization operator is
 *  shared, and its initTree() is const.
 *
 *  \sa Beagle::GP::MutationStandardOp, Beagle::STGP::InitGrowConstrainedOp
 */
class MutationStandardConstrainedOp : public GP::MutationStandardOp
{

public:

	//! STGP::MutationStandardConstrainedOp allocator type.
	typedef AllocatorT<MutationStandardConstrainedOp, GP::MutationStandardOp::Alloc>
		Alloc;
	//! STGP::MutationStandardConstrainedOp handle type.
	typedef PointerT<MutationStandardConstrainedOp, GP::MutationStandardOp::Handle>
		Handle;
	//! STGP::MutationStandardConstrainedOp bag type.
	typedef ContainerT<MutationStandardConstrainedOp, GP::MutationStandardOp::Bag>
		Bag;

	explicit MutationStandardConstrainedOp(GP::InitializationOp::Handle inInitOp =
	                                           new Beagle::STGP::InitGrowConstrainedOp,
	                                       std::string inMutationPbName = "gp.mutstd.indpb",
	                                       std::string inMaxRegenDepthName = "gp.mutstd.maxdepth",
	                                       std::string inName = "GP-MutationStandardConstrainedOp");
	//! Destructor.
	virtual ~MutationStandardConstrainedOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual bool mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext);

protected:

	UInt::Handle mNumberAttempts;  //!< Number of calls to the initialization operator (`gp.try`).
};

}
}

#endif // Beagle_STGP_MutationStandardConstrainedOp_hpp
