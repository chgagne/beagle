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
 *  \file   Beagle/EC/MigrationMapOp.hpp
 *  \brief  Definition of the class MigrationMapOp.
 *  \author Matthew Walker
 *  \author Christian Gagne
 *
 *  Declares Beagle::EC::MigrationMapOp, the migration operator driven by a
 *  matrix of migrant counts between demes.
 */

#ifndef Beagle_EC_MigrationMapOp_hpp
#define Beagle_EC_MigrationMapOp_hpp

#include "Beagle/Core.hpp"
#include "Beagle/EC/MigrationOp.hpp"
#include "Beagle/EC/SelectionOp.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class MigrationMapOp Beagle/EC/MigrationMapOp.hpp "Beagle/EC/MigrationMapOp.hpp"
 *  \brief Migration driven by a matrix of migrant counts between demes.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  The topology of the migration is a square matrix, the migration map: entry
 *  \f$M_{ij}\f$ is the number of individuals deme \e i sends to deme \e j at
 *  each migration. MigrationMapOp performs the migration for any such map;
 *  its subclasses build the map in their init(): Beagle::EC::MigrationRingOp
 *  (a ring) and Beagle::EC::MigrationGridOp (a grid or a torus). Nothing reads
 *  a map from the register or the configuration file, so MigrationMapOp used
 *  directly keeps an empty map and its init() throws (see validateMap()); a
 *  program can subclass it and fill #mMigrationMap in init() before calling
 *  MigrationMapOp::init().
 *
 *  Two selection operators choose the individuals: the selection operator
 *  chooses the emigrants (Beagle::EC::SelectRandomOp by default), and the
 *  optional replacement operator chooses the individuals the immigrants
 *  replace. Without a replacement operator the immigrants replace the
 *  emigrants themselves, so with the default random selection a migration
 *  exchanges random individuals between demes.
 *
 *  \par Algorithm
 *  When Beagle::EC::MigrationOp::operate() decides that deme \e i migrates,
 *  migrate():
 *  -# computes \f$n_i = \sum_j M_{ij}\f$, the number of emigrants, and throws
 *     if the deme holds fewer individuals;
 *  -# selects \f$n_i\f$ indices with the selection operator
 *     (selectManyIndividuals(); with the default implementation of
 *     Beagle::EC::SelectionOp, used by SelectRandomOp and SelectTournamentOp,
 *     the draws are independent, so an individual can be chosen more than once,
 *     while SelectBestOp, SelectWorstOp, SelectFirstOp and SelectRouletteOp
 *     override it) and shuffles them with the system's randomizer;
 *  -# takes the same list as the indices to replace, or selects and shuffles
 *     \f$n_i\f$ other indices with the replacement operator;
 *  -# hands both lists to the deme's Beagle::EC::MigrationBuffer (created if
 *     absent), then sends the first \f$M_{i0}\f$ emigrants of the shuffled list
 *     to deme 0, the next \f$M_{i1}\f$ to deme 1, and so on.
 *
 *  The emigrants are copies; the receiving deme places them in its own slots
 *  as soon as both are available. The class description of MigrationBuffer
 *  explains this protocol with an example. During the selections, the
 *  context's selection index is set to 0, then restored.
 *
 *  \par Validation
 *  init() checks the map against `ec.pop.size`: it must be square, with one
 *  row per deme, and balanced: each deme must send as many individuals as it
 *  receives, \f$\sum_j M_{ij} = \sum_j M_{ji}\f$, so that deme sizes do not
 *  change. A map that fails throws a Beagle::ValidationException.
 *
 *  \par Register parameters
 *  The operator registers the parameters of Beagle::EC::MigrationOp
 *  (`ec.mig.interval`, `ec.pop.size`) and those of its selection and
 *  replacement operators (for example `ec.repro.prob`, registered by every
 *  Beagle::EC::SelectionOp).
 *
 *  \par XML
 *  The optional attributes `select` and `replace` name the selection and the
 *  replacement operators, created by the factory:
 *  \code{.xml}
 *  <MigrationRingOp select="SelectTournamentOp"/>
 *  <MigrationRingOp select="SelectTournamentOp" replace="SelectRandomOp"/>
 *  \endcode
 *  The first sends copies of tournament winners and replaces them in their own
 *  deme by the immigrants (the winners' originals are overwritten); the second
 *  sends tournament winners and replaces random individuals. write() writes
 *  the attributes of the operators installed.
 *
 *  \sa Beagle::EC::MigrationBuffer, Beagle::EC::MigrationOp
 */
class MigrationMapOp : public Beagle::EC::MigrationOp
{

public:

	//! MigrationMapOp allocator type.
	typedef Beagle::AllocatorT<MigrationMapOp, Beagle::EC::MigrationOp::Alloc>
		Alloc;
	//! MigrationMapOp handle type.
	typedef Beagle::PointerT<MigrationMapOp, Beagle::EC::MigrationOp::Handle>
		Handle;
	//! MigrationMapOp bag type.
	typedef Beagle::ContainerT<MigrationMapOp, Beagle::EC::MigrationOp::Bag>
		Bag;

	explicit MigrationMapOp(std::string inName = "MigrationMapOp");
	explicit MigrationMapOp(Beagle::EC::SelectionOp::Handle inSelectionOp,
	                        Beagle::EC::SelectionOp::Handle inReplacementOp,
	                        std::string                     inName = "MigrationMapOp");
	//! Destructor.
	virtual ~MigrationMapOp()
	{ }

	virtual void migrate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);
	virtual void init(Beagle::System& ioSystem);
	virtual void registerParams(Beagle::System& ioSystem);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	void logMap(const std::vector<std::vector<unsigned int>>& inMigrationMap,
	            Beagle::System&                               ioSystem) const;
	void validateMap(const std::vector<std::vector<unsigned int>>& inMigrationMap,
	                 Beagle::System&                               ioSystem) const;

	Beagle::EC::SelectionOp::Handle mSelectionOp;   //!< Operator that selects the emigrants.
	Beagle::EC::SelectionOp::Handle mReplacementOp; //!< Operator that selects the individuals replaced by immigrants; NULL to replace the emigrants.

	//! Migration map: entry [i][j] is the number of individuals deme i sends to deme j.
	std::vector<std::vector<unsigned int>> mMigrationMap;
};

}

}

#endif // Beagle_EC_MigrationMapOp_hpp
