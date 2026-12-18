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
 *  \file   Beagle/EC/HierarchicalFairCompetitionOp.hpp
 *  \brief  Definition of the class Beagle::EC::HierarchicalFairCompetitionOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::HierarchicalFairCompetitionOp, the hierarchical fair
 *  competition migration and replacement operator.
 */


#ifndef Beagle_EC_HierarchicalFairCompetitionOp_hpp
#define Beagle_EC_HierarchicalFairCompetitionOp_hpp

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class HierarchicalFairCompetitionOp Beagle/EC/HierarchicalFairCompetitionOp.hpp "Beagle/EC/HierarchicalFairCompetitionOp.hpp"
 *  \brief Hierarchical fair competition (HFC): demes ranked by fitness level, good individuals move up.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  In the hierarchical fair competition model of Hu and Goodman (2002), the
 *  demes form a ladder of fitness levels. Deme 0 is the bottom, where new random
 *  individuals keep entering; each deme sends the individuals that reach the
 *  level of the next deme up the ladder, so that individuals compete only with
 *  others of similar fitness and new material is not crushed by the best ones.
 *
 *  This operator implements the model as a migration operator that is also a
 *  replacement strategy (Beagle::ReplacementStrategyOp). It is placed in the
 *  main-loop set after the evaluation operator, and its breeder tree is used only
 *  to create the individuals that refill a deme that has become too small:
 *  typically an initialization operator under an evaluation operator, so that
 *  the newcomers are random and evaluated. The number of demes and their sizes
 *  come from `ec.pop.size`.
 *
 *  \par Algorithm
 *  The evolver applies the main loop deme by deme, so in one generation the
 *  operator runs on deme 0, then 1, and so on. Let \e D be the number of demes and
 *  \f$T_d\f$ the admission threshold of deme \e d (a fitness, for
 *  \e d = 1 to \e D - 1). On deme \e d, if the generation is a multiple of
 *  `ec.hfc.interval`:
 *  -# **Threshold** (\e d > 0). The individuals of deme \e d are ranked, and
 *     the fitness of the one of rank \f$k + 1\f$ from the best, with
 *     \f$k = \lceil (1 - P)(n - 1) \rceil\f$, \e P the percentile
 *     `ec.hfc.percentile` and \e n the deme size, becomes \f$T_d\f$. With
 *     \e P = 0.85 and \e n = 100, \e k = 15: the threshold is the fitness of the
 *     16th best individual, better than about 85% of the deme.
 *  -# **Immigration** (\e d > 0). The individuals that deme \e d - 1 sent
 *     earlier in this generation, waiting in deme \e d's migration buffer
 *     (Beagle::EC::MigrationBuffer), are appended to deme \e d.
 *  -# **Emigration** (\e d < \e D - 1). If \f$T_{d+1}\f$ is known, every
 *     individual of deme \e d whose fitness is not less than \f$T_{d+1}\f$,
 *     immigrants included, is copied into the migration buffer of deme \e d + 1
 *     and removed from deme \e d. All of them move: `ec.hfc.size` is not used.
 *  -# **Refill.** If deme \e d now has fewer individuals than its size in
 *     `ec.pop.size`, the missing ones are bred by the breeder tree (branches
 *     chosen by a roulette on their breeding probabilities, deme \e d as the
 *     breeding pool) and appended.
 *  -# **Trim.** If it has more, its worst individuals are removed until it has
 *     the right size.
 *  -# If anything changed, the statistics of the deme and of the vivarium are
 *     invalidated.
 *
 *  \par
 *  The threshold \f$T_{d+1}\f$ that deme \e d uses was computed by deme \e d + 1
 *  at the previous HFC generation, since deme \e d + 1 runs after deme \e d. At
 *  the first HFC generation no threshold is known yet, so nothing emigrates. The
 *  thresholds are kept in the operator, not in the register or the demes; the
 *  operator writes them in its XML element (see below), so that a milestone
 *  holds them and a restart applies the same thresholds as the uninterrupted
 *  run. Nothing happens if there is a single deme, if the
 *  deme is empty, or if `ec.hfc.interval` is 0.
 *
 *  \par
 *  The operator is inspired by the adaptive HFC model (Hu, Goodman, Seo and
 *  Pei, 2002), whose admission thresholds follow the fitness of the demes during
 *  the run; here each threshold is a percentile of its deme's fitness,
 *  recomputed at every HFC step. It departs from the model in one more way: in
 *  the model only the bottom level receives new random individuals, while here
 *  every deme that falls below its size is refilled by the breeder tree.
 *  References: J. Hu and E. D. Goodman, "The Hierarchical Fair Competition (HFC)
 *  Model for Parallel Evolutionary Algorithms", CEC 2002; J. Hu, E. D. Goodman,
 *  K. Seo and M. Pei, "Adaptive Hierarchical Fair Competition (AHFC) Model for
 *  Parallel Evolutionary Algorithms", GECCO 2002.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.hfc.percentile` | Float | 0.85 | Percentile \e P that sets each deme's admission threshold; must be at least 0 and less than 1 (checked). |
 *  | `ec.hfc.interval` | UInt | 1 | HFC runs at the generations that are multiples of it; 0 disables it. |
 *  | `ec.hfc.size` | UInt | 5 | Unused (deprecated since 4.0): every individual above the threshold moves. Still registered so that configuration files that set it load. |
 *  | `ec.pop.size` | UIntArray | 100 | Size of each deme; its length is the number of demes \e D, and it must have an entry for every deme (checked). |
 *
 *  \par XML
 *  The element contains the breeder tree that creates the newcomers (from the
 *  symbreg example's symbreg-hfc.conf, with five demes of 100 individuals):
 *  \code{.xml}
 *  <HierarchicalFairCompetitionOp>
 *    <SymbRegEvalOp>
 *      <GP-InitHalfOp/>
 *    </SymbRegEvalOp>
 *  </HierarchicalFairCompetitionOp>
 *  \endcode
 *  Once thresholds exist, write() appends a `FitnessThresholds` element after the
 *  breeder tree, with one child per deme 1 to \e D - 1: the threshold's
 *  `Fitness` element, or `NullHandle` when that deme's threshold is not known
 *  yet. A milestone of a two-deme run holds for example:
 *  \code{.xml}
 *  <HierarchicalFairCompetitionOp>
 *    <SymbRegEvalOp>
 *      <GP-InitHalfOp/>
 *    </SymbRegEvalOp>
 *    <FitnessThresholds>
 *      <Fitness type="FitnessSimple" valid="yes">0.41</Fitness>
 *    </FitnessThresholds>
 *  </HierarchicalFairCompetitionOp>
 *  \endcode
 *  readWithSystem() reads the element back. A configuration file leaves it out,
 *  and the thresholds are then unknown until the first HFC generation.
 *
 *  \par Threading and life cycle
 *  operate() runs once per deme and generation, sequentially. It changes deme
 *  \e d + 1's migration buffer while processing deme \e d, which relies on the
 *  evolver processing the demes in order.
 *
 *  \sa Beagle::EC::MigrationBuffer, Beagle::EC::MigrationOp, Beagle::ReplacementStrategyOp
 */
class HierarchicalFairCompetitionOp : public Beagle::ReplacementStrategyOp
{

public:

	//! HierarchicalFairCompetitionOp allocator type.
	typedef Beagle::AllocatorT<HierarchicalFairCompetitionOp, Beagle::ReplacementStrategyOp::Alloc>
		Alloc;
	//! HierarchicalFairCompetitionOp handle type.
	typedef Beagle::PointerT<HierarchicalFairCompetitionOp, Beagle::ReplacementStrategyOp::Handle>
		Handle;
	//! HierarchicalFairCompetitionOp bag type.
	typedef Beagle::ContainerT<HierarchicalFairCompetitionOp, Beagle::ReplacementStrategyOp::Bag>
		Bag;

	HierarchicalFairCompetitionOp(std::string inName = "HierarchicalFairCompetitionOp");
	//! Destructor.
	virtual ~HierarchicalFairCompetitionOp()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	Beagle::Individual::Bag generateIndividuals(unsigned int inN, Beagle::Deme& ioDeme, Beagle::Context& ioContext) const;

	Beagle::Fitness::Bag      mFitnessThresholds;  //!< Admission threshold of demes 1 to D - 1, at index d - 1; NULL until computed.
	Beagle::Float::Handle     mHFCPercentile;      //!< Percentile that sets the thresholds (`ec.hfc.percentile`).
	Beagle::UInt::Handle      mMigrationInterval;  //!< Generations between two HFC steps (`ec.hfc.interval`).
	Beagle::UInt::Handle      mNumberMigrants;     //!< Unused (`ec.hfc.size`, deprecated).
	Beagle::UIntArray::Handle mPopSize;            //!< Size of each deme (`ec.pop.size`).
};

}

}

#endif // Beagle_EC_HierarchicalFairCompetitionOp_hpp
