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
 *  \file   Beagle/GP/PrimitiveUsageStatsOp.hpp
 *  \brief  Definition of the class PrimitiveUsageStatsOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::GP::PrimitiveUsageStatsOp, the operator that logs how often each
 *  primitive appears in the trees of a deme.
 */

#ifndef Beagle_GP_PrimitiveUsageStatsOp_hpp
#define Beagle_GP_PrimitiveUsageStatsOp_hpp

#include "Beagle/Core/Operator.hpp"
#include "Beagle/GP/Primitive.hpp"


namespace Beagle
{
namespace GP
{


/*!
 *  \class PrimitiveUsageStatsOp Beagle/GP/PrimitiveUsageStatsOp.hpp "Beagle/GP/PrimitiveUsageStatsOp.hpp"
 *  \brief Logs, for each tree position, how many nodes of the deme hold each primitive.
 *  \ingroup GPF
 *  \ingroup GPOp
 *  \ingroup Primit
 *
 *  An operator of the main loop (and usually of the bootstrap set), placed after
 *  the statistics operator. It changes nothing in the deme: it counts the nodes of
 *  every tree of every individual of the deme, separately for each tree index
 *  (tree 0 is the main tree, the others the ADFs), and writes the counts to the log
 *  at the statistics level. The ADF and EMA configurations of the symbreg and parity
 *  examples use it.
 *
 *  \par Algorithm
 *  For each individual and each of its trees \e j, every node adds 1 to the count of
 *  its primitive's key in the table of tree \e j. The key is the primitive's name,
 *  or, with `gp.usage.detail` set, the node's primitive with its attributes, as
 *  written by Beagle::GP::Primitive::serialize() and shortened by cleanSerialized()
 *  (for example `E value='0.5'` rather than `E`), so that each distinct ephemeral
 *  value or argument index is counted apart. The tables are as many as the largest
 *  number of trees in the deme. The cost is linear in the number of nodes.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.usage.detail` | Bool | 0 | Count primitive instances with their attributes rather than names alone. |
 *
 *  \par XML
 *  The operator appears in an operator set as `<GP-PrimitiveUsageStatsOp/>`, with no
 *  attribute. The log entry it writes, sorted by key, looks like this:
 *  \code{.xml}
 *  <PrimitiveUsageStats deme="0" generation="5">
 *    <Tree index="0">
 *      <Primitive name="ADD" count="412"/>
 *      <Primitive name="X" count="530"/>
 *      <Total count="942"/>
 *    </Tree>
 *  </PrimitiveUsageStats>
 *  \endcode
 *
 *  \par Threading
 *  operate() runs on the deme in one thread and only reads the trees.
 *
 *  \sa Beagle::GP::StatsCalcFitnessSimpleOp
 */
class PrimitiveUsageStatsOp : public Beagle::Operator
{

public:

	//! GP::PrimitiveUsageStatsOp allocator type.
	typedef AllocatorT<PrimitiveUsageStatsOp, Beagle::Operator::Alloc>
		Alloc;
	//! GP::PrimitiveUsageStatsOp handle type.
	typedef PointerT<PrimitiveUsageStatsOp, Beagle::Operator::Handle>
		Handle;
	//! GP::PrimitiveUsageStatsOp bag type.
	typedef ContainerT<PrimitiveUsageStatsOp, Beagle::Operator::Bag>
		Bag;

	explicit PrimitiveUsageStatsOp(std::string inName = "GP-PrimitiveUsageStatsOp");
	//! Destructor.
	virtual ~PrimitiveUsageStatsOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);

protected:
	std::string cleanSerialized(const std::string& inString);

	Bool::Handle mDetailedPrimitives; //!< Value of `gp.usage.detail`: count by serialized node rather than by name.
};

}
}

#endif // Beagle_GP_PrimitiveUsageStatsOp_hpp
