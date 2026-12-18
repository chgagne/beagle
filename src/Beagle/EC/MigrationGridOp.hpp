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
 *  \file   Beagle/EC/MigrationGridOp.hpp
 *  \brief  Definition of the class MigrationGridOp.
 *  \author Matthew Walker
 *  \author Christian Gagne
 *
 *  Declares Beagle::EC::MigrationGridOp, migration between neighbouring demes
 *  of a grid or a torus.
 */

#ifndef Beagle_EC_MigrationGridOp_hpp
#define Beagle_EC_MigrationGridOp_hpp

#include "Beagle/Core.hpp"
#include "Beagle/EC/MigrationMapOp.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class MigrationGridOp Beagle/EC/MigrationGridOp.hpp "Beagle/EC/MigrationGridOp.hpp"
 *  \brief Migration between neighbouring demes of a grid, or of a torus.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  MigrationGridOp places the demes on a grid and builds a migration map
 *  (see Beagle::EC::MigrationMapOp) in which each deme sends `ec.mig.size`
 *  individuals to each of its neighbours: west, east, north and south. The
 *  migration itself, the selection of emigrants and of replaced individuals
 *  and the XML attributes are those of MigrationMapOp.
 *
 *  \par Grid layout
 *  With \e N demes (the number of entries of `ec.pop.size`) and a width
 *  \e W (`ec.mig.gridwidth`, or \f$\lceil\sqrt{N}\rceil\f$ when it is 0), the
 *  demes fill the grid row by row: \f$H = \lfloor N/W \rfloor\f$ full rows,
 *  then an incomplete row of \f$N \bmod W\f$ demes, if any, aligned on the
 *  left. Deme \e k is in row \f$\lfloor k/W \rfloor\f$ and column
 *  \f$k \bmod W\f$. For example, with 7 demes, \e W = 3:
 *  \verbatim
    0 1 2
    3 4 5
    6
    \endverbatim
 *  Without wrapping, each deme sends to the demes next to it: here deme 3
 *  sends to 0, 4 and 6, deme 4 to 1, 3 and 5, and deme 6 to 3 only.
 *
 *  With `ec.mig.toroidal` true, the grid wraps around: the first and the last
 *  deme of each row, and the first and the last deme of each column, are also
 *  neighbours (a column of the left part has one deme more than a column of the
 *  right part when the last row is incomplete). In the example, deme 0 also
 *  sends to 2 and 6, deme 2 to 0, deme 6 to 0. Two demes that are neighbours
 *  in two directions (a column of two demes, as 1 and 4 or 2 and 5 here) get a
 *  single map entry, so they exchange `ec.mig.size` individuals, not twice that.
 *  A row or a column of one deme (deme 6 in its row) would wrap onto itself;
 *  that link is dropped, since a deme does not send migrants to itself. A torus needs at least five demes: below
 *  that, init() logs a warning and builds a grid without wrapping, without
 *  changing the register value.
 *
 *  Each deme sends to its neighbours as many individuals as it receives from
 *  them, so the map passes the balance check of MigrationMapOp::validateMap().
 *  The map is built once, in init(), from the register values at that time.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.mig.size` | UInt | 5 | Individuals sent to each neighbour at each migration. |
 *  | `ec.mig.gridwidth` | UInt | 0 | Width of the grid, in demes; 0 means \f$\lceil\sqrt{N}\rceil\f$. |
 *  | `ec.mig.toroidal` | Bool | 1 | Whether the grid wraps around (ignored with fewer than five demes). |
 *  It also uses `ec.mig.interval` and `ec.pop.size`, registered by
 *  Beagle::EC::MigrationOp, and the parameters of its selection operators.
 *
 *  \par XML
 *  As for MigrationMapOp, with optional `select` and `replace` attributes:
 *  \code{.xml}
 *  <MigrationGridOp/>
 *  <MigrationGridOp select="SelectTournamentOp"/>
 *  \endcode
 *
 *  \sa Beagle::EC::MigrationRingOp, Beagle::EC::MigrationMapOp
 */
class MigrationGridOp : public Beagle::EC::MigrationMapOp
{

public:

	//! MigrationGridOp allocator type.
	typedef Beagle::AllocatorT<MigrationGridOp, Beagle::EC::MigrationMapOp::Alloc>
		Alloc;
	//! MigrationGridOp handle type.
	typedef Beagle::PointerT<MigrationGridOp, Beagle::EC::MigrationMapOp::Handle>
		Handle;
	//! MigrationGridOp bag type.
	typedef Beagle::ContainerT<MigrationGridOp, Beagle::EC::MigrationMapOp::Bag>
		Bag;

	explicit MigrationGridOp(std::string inName = "MigrationGridOp");
	explicit MigrationGridOp(SelectionOp::Handle inSelectionOp,
	                         SelectionOp::Handle inReplacementOp,
	                         std::string         inName = "MigrationGridOp");
	//! Destructor.
	virtual ~MigrationGridOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void init(Beagle::System& ioSystem);

protected:

	Beagle::UInt::Handle mNumberMigrants; //!< Individuals sent to each neighbour (`ec.mig.size`).
	Beagle::UInt::Handle mGridWidth;      //!< Width of the grid, in demes (`ec.mig.gridwidth`); 0 for automatic.
	Beagle::Bool::Handle mToroidal;       //!< Whether the grid wraps around (`ec.mig.toroidal`).
};

}

}

#endif // Beagle_EC_MigrationGridOp_hpp
