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
 *  \file   Beagle/EC/MigrationOp.hpp
 *  \brief  Definition of the class MigrationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  \author Matthew Walker
 *
 *  Declares Beagle::EC::MigrationOp, the base class of the operators that move
 *  individuals between the demes of a vivarium.
 */

#ifndef Beagle_EC_MigrationOp_hpp
#define Beagle_EC_MigrationOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class MigrationOp Beagle/EC/MigrationOp.hpp "Beagle/EC/MigrationOp.hpp"
 *  \brief Base class of the operators that move individuals between demes.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  With several demes in a vivarium (island model in one process), a
 *  migration operator in the main-loop set periodically sends copies of some
 *  individuals of each deme to other demes. MigrationOp decides *when*
 *  migration happens; a subclass decides *what* moves where by implementing
 *  migrate(). The subclasses in the EC library build a migration map
 *  (Beagle::EC::MigrationMapOp): Beagle::EC::MigrationRingOp (a ring, the
 *  factory's default for the `MigrationOp` concept) and
 *  Beagle::EC::MigrationGridOp (a grid or torus). Migration between separate
 *  evolutions, in other threads or processes, is the job of the Island
 *  library instead.
 *
 *  \par Algorithm
 *  operate() is called for each deme in turn, and calls migrate() on that deme
 *  only when all of these hold:
 *  - `ec.mig.interval` is not 0, and divides the generation number;
 *  - the generation is not 0 (there is no migration in the bootstrap);
 *  - `ec.pop.size` has at least two entries (two demes).
 *
 *  With fewer than two demes, init() logs a warning and the operator never
 *  migrates.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.mig.interval` | UInt | 1 | Generations between migrations; 0 disables migration. |
 *  | `ec.pop.size` | UIntArray | 100 | Deme sizes; its number of entries is the number of demes. |
 *
 *  \sa Beagle::EC::MigrationMapOp, Beagle::EC::MigrationBuffer
 */
class MigrationOp : public Beagle::Operator
{

public:

	//! MigrationOp allocator type.
	typedef Beagle::AbstractAllocT<MigrationOp, Beagle::Operator::Alloc>
		Alloc;
	//! MigrationOp handle type.
	typedef Beagle::PointerT<MigrationOp, Beagle::Operator::Handle>
		Handle;
	//! MigrationOp bag type.
	typedef Beagle::ContainerT<MigrationOp, Beagle::Operator::Bag>
		Bag;

	explicit MigrationOp(std::string inName = "MigrationOp");
	//! Destructor.
	virtual ~MigrationOp()
	{ }

	/*!
	 *  \brief Sends emigrants from a deme to other demes.
	 *  \param ioDeme Deme the emigrants come from, the deme of index
	 *    \p ioContext.getDemeIndex() in the vivarium.
	 *  \param ioContext Evolutionary context; gives access to the vivarium and
	 *    its other demes.
	 *
	 *  Called by operate() when a migration is due (see the class description).
	 */
	virtual void migrate(Beagle::Deme& ioDeme, Beagle::Context& ioContext) = 0;

	virtual void init(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);
	virtual void registerParams(Beagle::System& ioSystem);

protected:

	Beagle::UInt::Handle      mMigrationInterval;  //!< Generations between migrations (`ec.mig.interval`); 0 disables migration.
	Beagle::UIntArray::Handle mPopSize;            //!< Deme sizes (`ec.pop.size`); its size is the number of demes.
};

}

}

#endif // Beagle_EC_MigrationOp_hpp
