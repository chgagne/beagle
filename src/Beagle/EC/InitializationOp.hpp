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
 *  \file   Beagle/EC/InitializationOp.hpp
 *  \brief  Definition of the class InitializationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::EC::InitializationOp, the base class of the operators that
 *  fill a deme with new individuals.
 */

#ifndef Beagle_EC_InitializationOp_hpp
#define Beagle_EC_InitializationOp_hpp

#include <string>

#include "Beagle/Core.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class InitializationOp Beagle/EC/InitializationOp.hpp "Beagle/EC/InitializationOp.hpp"
 *  \brief Base class of the operators that create the individuals of a deme.
 *  \ingroup EC
 *  \ingroup Op
 *  \ingroup Pop
 *
 *  InitializationOp does the work common to every initialization operator:
 *  sizing the deme, allocating the individuals, reading seeds from a file,
 *  invalidating fitnesses and tracing the history. A subclass gives only
 *  initIndividual(), which fills one allocated individual with random
 *  genotypes: for example Beagle::BitStr::InitUniformOp, the GP, IntVec and
 *  SAES `InitializationOp` classes, Beagle::FltVec::InitUniformOp and
 *  Beagle::FltVec::InitGaussianOp. It is used in two ways:
 *  - as a **standard operator**, usually the first of the bootstrap set,
 *    operate() replaces the content of the deme by newly initialized
 *    individuals;
 *  - as a **breeder**, at the leaf of a breeder tree, breed() returns one new
 *    individual each time it is called, ignoring the breeding pool, which
 *    injects random individuals into a generation.
 *
 *  \par Algorithm
 *  operate() on deme \e d:
 *  -# logs a warning if the deme is not empty (its individuals are discarded);
 *  -# clears the deme and fills it with `ec.pop.size`[\e d] individuals
 *     allocated by the factory's `Individual` concept;
 *  -# if `ec.init.seedsfile` is not empty, reads up to that many individuals
 *     from the file into the first positions (see readSeeds());
 *  -# calls initIndividual() on each of the remaining individuals, with the
 *     context's individual index and handle set to it, then invalidates its
 *     fitness and, with a Beagle::History component, increments its history
 *     variation number (or gives it a history identifier) and traces the
 *     action `initialization`.
 *
 *  Seeds keep the fitness written in the file, if any: they are not
 *  invalidated and get no history trace. The context's individual index and
 *  handle are restored at the end. In a debug build, the number of entries of
 *  `ec.pop.size` is checked against the number of demes of the vivarium.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.repro.prob` | Double | 0.1 | Probability of choosing this operator as a breeder among its siblings; the key is the name given to the constructor or by the XML attribute `repropb`. |
 *  | `ec.pop.size` | UIntArray | 100 | Deme sizes; entry \e d is the size given to deme \e d. |
 *  | `ec.init.seedsfile` | String | (empty) | File of seed individuals; empty means no seeding. |
 *  These keys are shared with other operators: the first operator to register a
 *  key fixes its default.
 *
 *  \par XML
 *  The element has the subclass's name and an optional attribute `repropb`,
 *  the register key of the breeding probability (default `ec.repro.prob`):
 *  \code{.xml}
 *  <BitStr-InitUniformOp/>
 *  <BitStr-InitUniformOp repropb="my.init.prob"/>
 *  \endcode
 *
 *  \sa Beagle::EC::InvalidateFitnessOp, Beagle::BreederOp
 */
class InitializationOp : public Beagle::BreederOp
{

public:

	//! InitializationOp allocator type.
	typedef Beagle::AbstractAllocT<InitializationOp, Beagle::BreederOp::Alloc>
		Alloc;
	//! InitializationOp handle type.
	typedef Beagle::PointerT<InitializationOp, Beagle::BreederOp::Handle>
		Handle;
	//! InitializationOp bag type.
	typedef Beagle::ContainerT<InitializationOp, Beagle::BreederOp::Bag>
		Bag;

	explicit InitializationOp(std::string inReproProbaName = "ec.repro.prob",
	                          std::string inName = "InitializationOp");
	//! Destructor.
	virtual ~InitializationOp()
	{ }

	/*!
	 *  \brief Fills a newly allocated individual with random genotypes.
	 *  \param outIndividual Individual to initialize, as allocated by the
	 *    factory's `Individual` concept.
	 *  \param ioContext Evolutionary context; when called from operate(), its
	 *    individual index and handle designate \p outIndividual.
	 *
	 *  Implemented by each subclass. The caller invalidates the fitness and
	 *  traces the history afterwards; the subclass does not need to.
	 */
	virtual void initIndividual(Beagle::Individual& outIndividual, Beagle::Context& ioContext) = 0;

	virtual Beagle::Individual::Handle breed(Beagle::Individual::Bag&           inBreedingPool,
	                                         const Beagle::BreederNode::Handle& inChild,
	                                         Beagle::Context&                   ioContext) override;
	virtual double                     getBreedingProba(const Beagle::BreederNode::Handle& inChild) override;
	virtual void                       registerParams(Beagle::System& ioSystem) override;
	virtual void                       operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext) override;
	virtual unsigned int               readSeeds(std::string inFileName, Beagle::Deme& ioDeme, Beagle::Context& ioContext);
	virtual void                       readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem) override;
	virtual void                       writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const override;

protected:

	Beagle::Double::Handle    mReproductionProba;    //!< Breeding probability, the value of the key #mReproProbaName.
	std::string               mReproProbaName;       //!< Register key of the breeding probability (`ec.repro.prob` by default).
	Beagle::UIntArray::Handle mPopSize;              //!< Deme sizes (`ec.pop.size`).
	Beagle::String::Handle    mSeedsFile;            //!< Name of the seeds file (`ec.init.seedsfile`); empty for none.
};

}

}

#endif // Beagle_EC_InitializationOp_hpp
