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
 *  \file   Beagle/EC/MigrationRingOp.hpp
 *  \brief  Definition of the class MigrationRingOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  \author Matthew Walker
 *
 *  Declares Beagle::EC::MigrationRingOp, migration between demes arranged in
 *  a ring.
 */

#ifndef Beagle_EC_MigrationRingOp_hpp
#define Beagle_EC_MigrationRingOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class MigrationRingOp Beagle/EC/MigrationRingOp.hpp "Beagle/EC/MigrationRingOp.hpp"
 *  \brief Migration between demes arranged in a ring: deme \e i sends to deme \e i + 1.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  MigrationRingOp builds the migration map of a one-way ring (see
 *  Beagle::EC::MigrationMapOp): with \e N demes, deme \e i sends
 *  `ec.mig.size` individuals to deme \f$(i + 1) \bmod N\f$, and receives as
 *  many from deme \f$(i - 1) \bmod N\f$. The migration itself, the selection
 *  of emigrants and of replaced individuals and the XML attributes are those of
 *  MigrationMapOp; by default the emigrants are chosen at random and the
 *  immigrants replace them. It is the factory's default for the `MigrationOp`
 *  concept. The map is built once, in init(), from the register values at that
 *  time.
 *
 *  Within a generation the demes are processed in order, so the immigrants of
 *  deme \e i + 1 wait in its buffer until that deme migrates, and those of deme
 *  0 arrive when the last deme migrates (see Beagle::EC::MigrationBuffer for
 *  the details).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.mig.size` | UInt | 5 | Individuals sent to the next deme at each migration. |
 *  It also uses `ec.mig.interval` and `ec.pop.size`, registered by
 *  Beagle::EC::MigrationOp, and the parameters of its selection operators.
 *
 *  \par XML
 *  As for MigrationMapOp, with optional `select` and `replace` attributes:
 *  \code{.xml}
 *  <MigrationRingOp/>
 *  <MigrationRingOp select="SelectTournamentOp" replace="SelectRandomOp"/>
 *  \endcode
 *
 *  \sa Beagle::EC::MigrationGridOp, Beagle::EC::MigrationMapOp
 */
class MigrationRingOp : public Beagle::EC::MigrationMapOp
{

public:

	//! MigrationRingOp allocator type.
	typedef Beagle::AllocatorT<MigrationRingOp, Beagle::EC::MigrationMapOp::Alloc>
		Alloc;
	//! MigrationRingOp handle type.
	typedef Beagle::PointerT<MigrationRingOp, Beagle::EC::MigrationMapOp::Handle>
		Handle;
	//! MigrationRingOp bag type.
	typedef Beagle::ContainerT<MigrationRingOp, Beagle::EC::MigrationMapOp::Bag>
		Bag;

	explicit MigrationRingOp(std::string inName = "MigrationRingOp");
	explicit MigrationRingOp(Beagle::EC::SelectionOp::Handle inSelectionOp,
	                         Beagle::EC::SelectionOp::Handle inReplacementOp,
	                         std::string                     inName = "MigrationRingOp");
	//! Destructor.
	virtual ~MigrationRingOp()
	{ }

	virtual void init(Beagle::System& ioSystem);
	virtual void registerParams(Beagle::System& ioSystem);

protected:

	Beagle::UInt::Handle mNumberMigrants;     //!< Individuals sent to the next deme (`ec.mig.size`).
};

}

}

#endif // Beagle_EC_MigrationRingOp_hpp
