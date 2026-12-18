/*
 *  Traveling Salesman Problem (tsp):
 *  Indices integer vector GA example
 *
 *  Copyright (C) 2005-2026 by Christian Gagne
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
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
 *  \file   Beagle-Examples/tsp/TSPDistanceMap.hpp
 *  \brief  Definition of the class TSPDistanceMap.
 *  \author Christian Gagne <cgagne@gmail.com>
 *
 *  Declares TSPDistanceMap, the system component that holds the distances between
 *  the towns of the tsp example.
 */


#ifndef TSPDistanceMap_hpp
#define TSPDistanceMap_hpp

#include "Beagle/EC.hpp"
#include <vector>


/*!
 *  \class TSPDistanceMap TSPDistanceMap.hpp "TSPDistanceMap.hpp"
 *  \brief System component holding the distances between the towns of the TSP: a
 *    random map, drawn once and kept in the milestones.
 *  \ingroup TSP
 *
 *  A problem-specific component: data that the evaluation operator needs, that
 *  belong to the System rather than to an operator, and that must survive a
 *  restart. The program adds it with Beagle::System::addComponent(); the system
 *  calls registerParams() and init() during Beagle::Evolver::initialize(), writes
 *  it into the `<System>` element of each milestone (writeContent()), and reads it
 *  back on a restart (readWithSystem()). TSPEvalOp finds it by its name,
 *  `TSPDistanceMap`.
 *
 *  \par Algorithm
 *  init() draws a map only if the matrix is empty. With \e n towns
 *  (`tsp.map.size`), it draws the position of each town uniformly in the square
 *  \f$[0,10) \times [0,10)\f$, then, for each pair \f$i < j\f$, sets
 *  \f[ d(i,j) = d(j,i) = \max\left(0, \lVert P_j - P_i \rVert + \varepsilon_{ij}\right),
 *      \qquad \varepsilon_{ij} \sim \mathcal{N}(0, 0.5^2), \f]
 *  the Euclidean distance plus Gaussian noise of standard deviation 0.5,
 *  clamped at 0, and \f$d(i,i) = 0\f$. The noise keeps the matrix symmetric but
 *  not Euclidean. Before 4.0.0 a distance was not clamped and could be negative
 *  for two close towns; the clamp draws nothing, so the random sequence is
 *  unchanged. All the draws use the
 *  system's randomizer, already seeded from `ec.rand.seed` when components are
 *  initialized: the map depends on the seed.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `tsp.map.size` | UInt | the constructor's argument (25 by default, and in TSPMain.cpp) | Number of towns of a drawn map. |
 *
 *  \par XML
 *  The element has the component's name and holds the matrix in a
 *  `TSPDistanceMatrix` element (Beagle::Matrix format: rows separated by `;`,
 *  values by `,`, 17 significant digits):
 *  \code{.xml}
 *  <TSPDistanceMap>
 *    <TSPDistanceMatrix rows="3" cols="3">0,4.2,7.1;4.2,0,3.3;7.1,3.3,0</TSPDistanceMatrix>
 *  </TSPDistanceMap>
 *  \endcode
 *  A matrix read from a configuration file or a milestone, which the evolver reads
 *  before it initializes the components, prevents the draw. It must be square
 *  and of `tsp.map.size` towns: init() throws otherwise (since 4.0; the size
 *  was not checked, and a smaller matrix was read out of bounds).
 *
 *  \par Threading and life cycle
 *  registerParams() and init() run once, during the system's initialization;
 *  afterwards the map is only read, by getDistance(), from any thread.
 */
class TSPDistanceMap : public Beagle::Component
{

public:

	//! TSPDistanceMap allocator type.
	typedef Beagle::AllocatorT<TSPDistanceMap, Beagle::Component::Alloc>
		Alloc;
	//! TSPDistanceMap handle type.
	typedef Beagle::PointerT<TSPDistanceMap, Beagle::Component::Handle>
		Handle;
	//! TSPDistanceMap bag type.
	typedef Beagle::ContainerT<TSPDistanceMap, Beagle::Component::Bag>
		Bag;

	explicit TSPDistanceMap(unsigned int inNumberOfTowns = 25);

	virtual void init(Beagle::System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	virtual void registerParams(Beagle::System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the distance between two towns.
	 *  \param inIndexFirstTown Index of the first town, less than the number of towns.
	 *  \param inIndexSecondTown Index of the second town, less than the number of towns.
	 *  \return The distance \f$d(i,j)\f$ of the class description; 0 for a town and itself.
	 *
	 *  The matrix being drawn and the indices being in range are checked by
	 *  assertions, which only Debug builds compile.
	 */
	inline double getDistance(unsigned int inIndexFirstTown, unsigned int inIndexSecondTown) const
	{
		Beagle_StackTraceBeginM();
		Beagle_AssertM(mDistancesMatrix.eigen().cols() != 0);
		Beagle_AssertM(mDistancesMatrix.eigen().rows() != 0);
		Beagle_AssertM(inIndexFirstTown < mNumberOfTowns->getWrappedValue());
		Beagle_AssertM(inIndexSecondTown < mNumberOfTowns->getWrappedValue());
		return mDistancesMatrix.eigen()(inIndexFirstTown, inIndexSecondTown);
		Beagle_StackTraceEndM();
	}

	/*!
	 *  \brief Returns the number of towns, the value of `tsp.map.size`.
	 *  \return Number of towns.
	 */
	inline unsigned int getNumberOfTowns() const
	{
		Beagle_StackTraceBeginM();
		return mNumberOfTowns->getWrappedValue();
		Beagle_StackTraceEndM();
	}

protected:

	Beagle::Matrix       mDistancesMatrix;  //!< Distances between towns, \e n by \e n; empty until init() or a read.
	Beagle::UInt::Handle mNumberOfTowns;    //!< Number of towns: the constructor's value, then the register value `tsp.map.size`.
};

#endif // TSPDistanceMap_hpp
