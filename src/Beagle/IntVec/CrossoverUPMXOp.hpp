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
 *  \file   Beagle/IntVec/CrossoverUPMXOp.hpp
 *  \brief  Definition of the class IntVec::CrossoverUPMXOp.
 *  \author Francois-Michel De Rainville
 *
 *  Declares Beagle::IntVec::CrossoverUPMXOp, the uniform partially matched
 *  crossover (UPMX) of permutations of indices.
 */

#ifndef Beagle_IntVec_CrossoverUPMXOp_hpp
#define Beagle_IntVec_CrossoverUPMXOp_hpp

#include <string>

#include <Beagle/Core.hpp>
#include <Beagle/EC.hpp>


namespace Beagle
{
namespace IntVec
{

/*!
 *  \class CrossoverUPMXOp Beagle/IntVec/CrossoverUPMXOp.hpp "Beagle/IntVec/CrossoverUPMXOp.hpp"
 *  \brief Uniform partially matched crossover (UPMX) of permutations of indices.
 *  \ingroup IntVecF
 *  \ingroup Op
 *
 *  The permutation counterpart of uniform crossover: at randomly chosen
 *  positions the two offspring exchange their values, and each offspring
 *  repairs itself by swapping two of its own values, so that it stays a
 *  permutation. Pairing, fitness invalidation and History come from
 *  Beagle::EC::CrossoverOp; this class implements mate() and adds a second
 *  probability.
 *
 *  \par Algorithm
 *  For each genotype present in both individuals, the offspring start as copies
 *  of the parents, of size \e n. For each position \e j from 0 to \e n - 1, a
 *  number is drawn uniformly in [0, 1); if it is at most the distribution
 *  probability \e q (`intvec.cxupm.distribprob`), with \f$x = O_1[j]\f$ and
 *  \f$y = O_2[j]\f$ the current values:
 *  - in offspring 1, the values \e x and \e y swap places, so that
 *    \f$O_1[j] = y\f$;
 *  - in offspring 2, the values \e y and \e x swap places, so that
 *    \f$O_2[j] = x\f$.
 *
 *  \par
 *  The operator keeps, for each offspring, a table from value to position, so
 *  each exchange takes constant time. On average \f$q\,n\f$ positions are
 *  matched; each match changes up to two positions of each offspring. Example
 *  with only \e j = 0 matched (\e x = 0, \e y = 3):
 *  \verbatim
    P1   0 1 2 3 4      O1   3 1 2 0 4      (values 0 and 3 swapped)
    P2   3 4 0 1 2      O2   0 4 3 1 2      (values 3 and 0 swapped)
    \endverbatim
 *  mate() returns true whenever both individuals have a genotype, even if no
 *  position was matched. This is the UPMX of Cicirello and Smith (2000),
 *  "Modeling GA performance for control parameter optimization".
 *
 *  The two genotypes must have the same size \e n and be permutations of 0 to
 *  \e n - 1, since the values index the position tables: mate() checks both
 *  and throws a Beagle::RunTimeException otherwise (since 4.0; the size was
 *  checked in Debug builds only, and other vectors gave out-of-bounds
 *  accesses).
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `intvec.cxupm.prob` | Double | 0.3 | Mating probability (see Beagle::EC::CrossoverOp). |
 *  | `intvec.cxupm.distribprob` | Double | 0.25 | Distribution probability \e q: probability of matching each position. |
 *  Both keys are constructor arguments; the mating probability is registered
 *  before Beagle::EC::CrossoverOp registers it, so the default 0.3 prevails.
 *
 *  \par XML
 *  The operator's name with two optional attributes: `matingpb`, the key of the
 *  mating probability, and `distrpb`, the key of the distribution probability
 *  (defaults: the constructor arguments). The attribute `mutdistribpb`, from old
 *  versions, is still read as `distrpb` and wins if both are present. Only
 *  `matingpb` and `distrpb` are written.
 *  \code{.xml}
 *  <IntVec-CrossoverUPMXOp matingpb="intvec.cxupm.prob" distrpb="intvec.cxupm.distribprob"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  As for Beagle::EC::CrossoverOp. mate() draws from the first context's
 *  randomizer only.
 *
 *  \sa Beagle::IntVec::CrossoverPMXOp, Beagle::IntVec::CrossoverUniformOp
 */
class CrossoverUPMXOp : public EC::CrossoverOp
{

public:
	//! IntVec::CrossoverUPMXOp allocator type.
	typedef AllocatorT<CrossoverUPMXOp, EC::CrossoverOp::Alloc> Alloc;
	//! IntVec::CrossoverUPMXOp handle type.
	typedef PointerT<CrossoverUPMXOp, EC::CrossoverOp::Handle> Handle;
	//! IntVec::CrossoverUPMXOp bag type.
	typedef ContainerT<CrossoverUPMXOp, EC::CrossoverOp::Bag> Bag;

	explicit CrossoverUPMXOp(std::string inMatingPbName = "intvec.cxupm.prob",
	                         std::string inDistribPbName = "intvec.cxupm.distribprob",
	                         std::string inName = "IntVec-CrossoverUPMXOp");
	//! Destructor.
	virtual ~CrossoverUPMXOp()
	{ }

	virtual bool mate(Individual& ioIndiv1, Context& ioContext1,
	                  Individual& ioIndiv2, Context& ioContext2);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void registerParams(System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:
	Double::Handle mDistribProba;  //!< Distribution probability: probability of matching each position.
	std::string    mDistribProbaName; //!< Register key of the distribution probability.
};

}
}

#endif //Beagle_IntVec_CrossoverUPMXOp_hpp
