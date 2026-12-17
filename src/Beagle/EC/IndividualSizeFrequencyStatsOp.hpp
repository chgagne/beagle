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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/EC/IndividualSizeFrequencyStatsOp.hpp
 *  \brief  Definition of the class IndividualSizeFrequencyStatsOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::IndividualSizeFrequencyStatsOp, which logs how many
 *  individuals of a deme have each number of genotypes.
 */

#ifndef Beagle_EC_IndividualSizeFrequencyStatsOp_hpp
#define Beagle_EC_IndividualSizeFrequencyStatsOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class IndividualSizeFrequencyStatsOp Beagle/EC/IndividualSizeFrequencyStatsOp.hpp "Beagle/EC/IndividualSizeFrequencyStatsOp.hpp"
 *  \brief Logs the histogram of individual sizes (number of genotypes) in a deme.
 *  \ingroup EC
 *  \ingroup Op
 *  \ingroup FitStats
 *
 *  The size of an individual is Beagle::Individual::size(), its number of
 *  genotypes: for example the number of trees of a GP individual, not the number
 *  of nodes or of genes. For each size present in the deme, operate() counts
 *  the individuals of that size and writes the counts in the log, at the
 *  statistics level (`lg.console.level` or `lg.file.level` 2 or more). The
 *  operator changes nothing in the deme, registers no parameter, and keeps no
 *  state between calls; the counts are neither stored in the deme's statistics
 *  nor written in milestones.
 *
 *  \par Log output
 *  One element per call, the sizes in increasing order:
 *  \code{.xml}
 *  <IndividualSizeFrequencyUsageStats deme="0" generation="5">
 *    <IndividualSize size="1" count="92"/>
 *    <IndividualSize size="2" count="8"/>
 *  </IndividualSizeFrequencyUsageStats>
 *  \endcode
 *  `deme` is the index of the deme, counted from 0.
 *
 *  \par XML
 *  The element has no attribute: <tt>\<IndividualSizeFrequencyStatsOp/\></tt>.
 */
class IndividualSizeFrequencyStatsOp : public Beagle::Operator
{

public:

	//! IndividualSizeFrequencyStatsOp allocator type.
	typedef Beagle::AllocatorT<IndividualSizeFrequencyStatsOp, Beagle::Operator::Alloc>
		Alloc;
	//! IndividualSizeFrequencyStatsOp handle type.
	typedef Beagle::PointerT<IndividualSizeFrequencyStatsOp, Beagle::Operator::Handle>
		Handle;
	//! IndividualSizeFrequencyStatsOp bag type.
	typedef Beagle::ContainerT<IndividualSizeFrequencyStatsOp, Beagle::Operator::Bag>
		Bag;

	explicit IndividualSizeFrequencyStatsOp(std::string inName = "IndividualSizeFrequencyStatsOp");
	//! Destructor.
	virtual ~IndividualSizeFrequencyStatsOp()
	{ }

	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);
};

}

}

#endif // Beagle_EC_IndividualSizeFrequencyStatsOp_hpp
