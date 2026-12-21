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
 *  \file   Beagle/EMO/ParetoFrontHOF.hpp
 *  \brief  Definition of the class ParetoFrontHOF.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EMO::ParetoFrontHOF, a hall-of-fame that keeps the Pareto
 *  front of the individuals it has seen.
 */

#ifndef Beagle_EMO_ParetoFrontHOF_hpp
#define Beagle_EMO_ParetoFrontHOF_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Individual.hpp"
#include "Beagle/Core/Logger.hpp"
#include "Beagle/Core/HallOfFame.hpp"
#include "Beagle/Core/Deme.hpp"
#include "Beagle/EMO/FitnessMultiObj.hpp"

#include <cstddef>
#include <vector>

namespace Beagle
{
namespace EMO
{


/*!
 *  \class ParetoFrontHOF Beagle/EMO/ParetoFrontHOF.hpp "Beagle/EMO/ParetoFrontHOF.hpp"
 *  \brief Hall-of-fame holding the non-dominated individuals seen so far.
 *  \ingroup MultiObj
 *  \ingroup Pop
 *
 *  A plain Beagle::HallOfFame keeps the \e n best individuals by
 *  Beagle::Individual::isLess(), which multi-objective fitnesses cannot rank
 *  meaningfully. ParetoFrontHOF keeps instead copies of all the individuals
 *  offered to it that no other offered individual dominates (by
 *  Beagle::Fitness::isDominated()), whatever their number. It is the
 *  `HallOfFame` concept of the EMO library (Beagle::EMO::PackageMultiObj), so
 *  Beagle::EvaluationOp uses it for the deme and vivarium halls-of-fame when
 *  `ec.hof.demesize` or `ec.hof.vivasize` is greater than 0; the knapsack
 *  configurations set `ec.hof.vivasize` to 1 to keep the Pareto front of the
 *  whole run. Beagle::EMO::ParetoFrontCalculateOp builds one from the current
 *  demes instead.
 *
 *  \par Algorithm
 *  For each individual \e x offered (updateWithDeme(), updateWithIndividual()):
 *  -# Compare \e x with each entry. If an entry dominates \e x, stop: \e x is not
 *     added. Each entry that \e x dominates is removed.
 *  -# If no entry dominated \e x and no entry is identical to it (same fitness
 *     and same genotypes, Beagle::Individual::isIdentical()), add a copy of \e x,
 *     with the context's generation and deme index.
 *
 *  \par
 *  The entries are therefore mutually non-dominated, and distinct. Individuals
 *  with equal fitnesses but different genotypes are all kept. The size argument
 *  of the update methods only switches the hall-of-fame on or off: 0 empties it,
 *  any other value is ignored. Each update costs one dominance test per entry,
 *  so a large front makes updates during the evolution slow; computing the
 *  front once with Beagle::EMO::ParetoFrontCalculateOp can be cheaper. The
 *  offered individuals must have valid fitnesses: an invalid fitness neither
 *  dominates nor is dominated, and would be added.
 *
 *  \par Implementation
 *  When the offered individual's fitness and every entry's fitness are valid,
 *  all of the exact type Beagle::EMO::FitnessMultiObj, or all of the exact type
 *  Beagle::EMO::FitnessMultiObjMin, with the same number of objectives (the
 *  case of every shipped EMO example), the dominance tests run inline on a
 *  contiguous copy of the entries' objectives (the mirror), with the
 *  comparisons of FitnessMultiObj::isDominated() or
 *  FitnessMultiObjMin::isDominated() in the same order, so NaN objectives give
 *  the same answers, and without virtual calls or handle copies. Any other case
 *  (a subclass of these fitnesses, mixed types, an invalid fitness, different
 *  sizes) takes the virtual Beagle::Fitness::isDominated() path; the results
 *  are the same either way. For an offered individual of the exact type
 *  Beagle::Individual, Beagle::Individual::isIdentical() is called only for the
 *  entries whose objectives all compare equal to the offered ones, the only ones
 *  it can accept (it starts with the fitnesses' isEqual()); a subclass of
 *  Beagle::Individual may override isIdentical() or isEqual(), so it is compared
 *  with every entry.
 *
 *  \par Rule for code that changes the entries
 *  The mirror is checked at each update against the entries' individuals
 *  (their addresses, in order) and rebuilt when they differ, so every change
 *  that gives an entry another individual is seen: clear(), reading a
 *  milestone, copying, sorting the entries, assigning a new individual to an
 *  entry's `mIndividual`, adding or removing entries. An individual must not be
 *  modified in place while it is an entry (its fitness values changed, or its
 *  fitness replaced): the mirror would keep the old objectives. To change an
 *  entry, give it a new individual. Debug builds check the mirror against the
 *  entries' fitnesses at each update and throw Beagle::RunTimeException if this
 *  rule was broken. (Checking it in every build would read each entry's
 *  fitness at each update, which costs most of the gain on large fronts.)
 *
 *  \par XML
 *  Read and written by Beagle::HallOfFame, with `type="ParetoFrontHOF"`. The
 *  entries are kept in insertion order and written sorted from best to worst by
 *  Beagle::Individual::isLess() (lexicographic order of the objectives for
 *  Beagle::EMO::FitnessMultiObj):
 *  \code{.xml}
 *  <HallOfFame type="ParetoFrontHOF" size="2">
 *    <Member generation="3" deme="0"><Individual ...>...</Individual></Member>
 *    <Member generation="1" deme="0"><Individual ...>...</Individual></Member>
 *  </HallOfFame>
 *  \endcode
 *
 *  \sa Beagle::HallOfFame, Beagle::EMO::ParetoFrontCalculateOp
 */
class ParetoFrontHOF : public HallOfFame
{

public:

	//! ParetoFrontHOF allocator type.
	typedef AllocatorT<ParetoFrontHOF, HallOfFame::Alloc> Alloc;
	//! ParetoFrontHOF handle type.
	typedef PointerT<ParetoFrontHOF, HallOfFame::Handle> Handle;
	//! ParetoFrontHOF bag type.
	typedef ContainerT<ParetoFrontHOF, HallOfFame::Bag> Bag;

	explicit ParetoFrontHOF(unsigned int inN = 0, const HallOfFame::Entry& inModel = HallOfFame::Entry());
	//! Destructor.
	virtual ~ParetoFrontHOF()
	{ }

	virtual const std::string& getType() const;
	virtual bool               updateWithDeme(unsigned int inSizeHOF, const Deme& inDeme, Context& ioContext);
	virtual bool               updateWithIndividual(unsigned int inSizeHOF, const Individual& inIndividual, Context& ioContext);

private:

	bool syncMirror(int inKind, unsigned int inSize);
	void releaseMirror();
	bool offerInline(const Individual& inIndividual, Context& ioContext, unsigned int& ioAdded, unsigned int& ioRemoved);

	std::vector<double>             mMirrorObjectives;  //!< Objectives of the entries, entry after entry, in entry order (the mirror; see Implementation).
	std::vector<Individual::Handle> mMirrorKeys;        //!< Individuals the mirror was built for, in entry order; the handles keep their addresses from being reused. Released by an update with a size of 0, or rebuilt at the next update after HallOfFame::clear(), a read or a copy.
	unsigned int                    mMirrorSize = 0;    //!< Number of objectives per entry in #mMirrorObjectives.
	int                             mMirrorKind = 0;    //!< Kind of the mirror: 1 FitnessMultiObj, 2 FitnessMultiObjMin, 0 none.
};

}
}

#endif // Beagle_EMO_ParetoFrontHOF_hpp
