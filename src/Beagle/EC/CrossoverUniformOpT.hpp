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
 *  \file   Beagle/EC/CrossoverUniformOpT.hpp
 *  \brief  Definition of the template class CrossoverUniformOpT.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares and defines Beagle::EC::CrossoverUniformOpT, the uniform crossover
 *  for vector-like genotypes.
 */

#ifndef Beagle_EC_CrossoverUniformOpT_hpp
#define Beagle_EC_CrossoverUniformOpT_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC/CrossoverOp.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class CrossoverUniformOpT Beagle/EC/CrossoverUniformOpT.hpp "Beagle/EC/CrossoverUniformOpT.hpp"
 *  \brief Uniform crossover of vector-like genotypes: each position is exchanged independently.
 *  \tparam T Genotype type: a Beagle::Genotype subclass with the interface of a
 *    `std::vector` (`size()`, `operator[]`, `value_type`) and a `Handle` type.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  The representation libraries derive their uniform crossovers from this
 *  template (BitStr, IntVec, FltVec, LinGP), giving their own keys and name. Pairing,
 *  fitness invalidation and History come from Beagle::EC::CrossoverOp; this
 *  class implements mate() and adds a second probability.
 *
 *  \par Algorithm
 *  For each genotype present in both individuals, and each position \e j that
 *  exists in both (up to the shorter length), a number is drawn uniformly in
 *  [0, 1); if it is at most the distribution probability \e q
 *  (`ec.cxunif.distribprob`), the two elements at \e j are exchanged. Each
 *  offspring thus takes on average a fraction \e q of the usable positions from
 *  the other parent, and \e q = 0.5 mixes the parents evenly. In a breeder tree,
 *  which keeps the first offspring only, that offspring takes on average a
 *  fraction \e q of its usable positions from the second parent. Elements past the
 *  shorter length stay in place. mate() returns true whenever both individuals
 *  have at least one genotype, even if no position was exchanged.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.cxunif.prob` | Double | 0.3 | Mating probability (see Beagle::EC::CrossoverOp). |
 *  | `ec.cxunif.distribprob` | Double | 0.5 | Distribution probability \e q: probability of exchanging each position. |
 *  Both keys are constructor arguments; the representation subclasses use their
 *  own (for example `bitstr.cxunif.prob` and `bitstr.cxunif.distribprob`).
 *
 *  \par XML
 *  The operator's name with two optional attributes: `matingpb`, the key of the
 *  mating probability, and `distrpb`, the key of the distribution probability
 *  (defaults: the constructor arguments). The attribute `mutdistribpb`, from old
 *  versions, is still read as `distrpb` and wins if both are present. Only
 *  `matingpb` and `distrpb` are written.
 *  \code{.xml}
 *  <BitStr-CrossoverUniformOp matingpb="bitstr.cxunif.prob" distrpb="bitstr.cxunif.distribprob">
 *    <SelectTournamentOp/>
 *    <SelectTournamentOp/>
 *  </BitStr-CrossoverUniformOp>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  As for Beagle::EC::CrossoverOp. mate() draws from the first context's
 *  randomizer only.
 *
 *  \sa Beagle::EC::CrossoverOnePointOpT, Beagle::EC::CrossoverTwoPointsOpT
 */
template <class T>
class CrossoverUniformOpT : public Beagle::EC::CrossoverOp
{

public:

	//! CrossoverUniformOpT allocator type.
	typedef Beagle::AllocatorT<CrossoverUniformOpT<T>, Beagle::EC::CrossoverOp::Alloc>
		Alloc;
	//! CrossoverUniformOpT handle type.
	typedef Beagle::PointerT<CrossoverUniformOpT<T>, Beagle::EC::CrossoverOp::Handle>
		Handle;
	//! CrossoverUniformOpT bag type.
	typedef Beagle::ContainerT<CrossoverUniformOpT<T>, Beagle::EC::CrossoverOp::Bag>
		Bag;

	explicit CrossoverUniformOpT(std::string inMatingPbName = "ec.cxunif.prob",
	                             std::string inDistribPbName = "ec.cxunif.distribprob",
	                             std::string inName = "CrossoverUniformOpT");
	//! Destructor.
	virtual ~CrossoverUniformOpT()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual bool mate(Beagle::Individual& ioIndiv1, Beagle::Context& ioContext1,
	                  Beagle::Individual& ioIndiv2, Beagle::Context& ioContext2);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	Beagle::Double::Handle mDistribProba;      //!< Probability of exchanging each position, from the register.
	std::string            mDistribProbaName;  //!< Register key of the distribution probability.
};

}

}


/*!
 *  \brief Constructs a uniform crossover operator.
 *  \param inMatingPbName Register key of the mating probability.
 *  \param inDistribPbName Register key of the distribution probability.
 *  \param inName Name of the operator, used as its XML tag.
 */
template <class T>
Beagle::EC::CrossoverUniformOpT<T>::CrossoverUniformOpT(std::string inMatingPbName,
                                                        std::string inDistribPbName,
                                                        std::string inName) :
	Beagle::EC::CrossoverOp(inMatingPbName, inName),
	mDistribProbaName(inDistribPbName)
{ }


/*!
 *  \brief Registers the mating probability (default 0.3) and the distribution probability.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers the mating probability key (Double, default 0.3) before calling
 *  Beagle::EC::CrossoverOp::registerParams(), so that this default, and not the
 *  base class's 0.5, is the one kept; then registers the distribution
 *  probability key (Double, default 0.5).
 */
template <class T>
void Beagle::EC::CrossoverUniformOpT<T>::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Individual uniform crossover pb.",
			"Double",
			"0.3",
			"GA uniform crossover probability of a single individual.");
		mMatingProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMatingProbaName, new Double(0.3), lDescription));
	}
	CrossoverOp::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Uniform GA crossover distribution probability of a single individual. ";
		lOSS << "Value of 0.5 means equal distribution of individuals elements during ";
		lOSS << "crossover. Value of 0.25 means that individuals are composed by 25% ";
		lOSS << "of elements of one individual, and 75% of the elements of the other mated ";
		lOSS << "individuals.";
		Register::Description lDescription(
			"Uniform crossover distribution prob.",
			"Double",
			"0.5",
			lOSS.str());
		mDistribProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mDistribProbaName, new Double(0.5), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Exchanges each usable position of two individuals with the distribution probability.
 *  \param ioIndiv1   First individual, modified; its genotypes must be of type T.
 *  \param ioContext1 Context of the first individual; its randomizer makes the draws.
 *  \param ioIndiv2   Second individual, modified; its genotypes must be of type T.
 *  \param ioContext2 Context of the second individual (unused).
 *  \return False if one individual has no genotype, true otherwise.
 *
 *  See the class description. One draw is made per usable position, so the
 *  number of draws does not depend on the outcome.
 */
template <class T>
bool Beagle::EC::CrossoverUniformOpT<T>::mate(Beagle::Individual& ioIndiv1,
                                              Beagle::Context&    ioContext1,
                                              Beagle::Individual& ioIndiv2,
                                              Beagle::Context& /*ioContext2*/)
{
	Beagle_StackTraceBeginM();
	unsigned int lNbGenotypes = minOf<unsigned int>(ioIndiv1.size(), ioIndiv2.size());
	if(lNbGenotypes == 0) return false;

	Beagle_LogDebugM(ioContext1.getSystem().getLogger(), ioIndiv1);
	Beagle_LogDebugM(ioContext1.getSystem().getLogger(), ioIndiv2);

	Randomizer&  lRandom = ioContext1.getSystem().getRandomizer();
	const double lDistribProba = mDistribProba->getWrappedValue();
	for(unsigned int i = 0; i < lNbGenotypes; ++i) {
		T*           lGenotype1 = &castObjectT<T&>(*ioIndiv1[i]);
		T*           lGenotype2 = &castObjectT<T&>(*ioIndiv2[i]);
		unsigned int lSize = minOf<unsigned int>(lGenotype1->size(), lGenotype2->size());
		for(unsigned int j = 0; j < lSize; ++j) {
			double lRolledPb = lRandom.rollUniform();
			if(lRolledPb <= lDistribProba) {
				typename T::value_type lTemp = (*lGenotype1)[j];
				(*lGenotype1)[j] = (*lGenotype2)[j];
				(*lGenotype2)[j] = lTemp;
			}
		}
	}

	Beagle_LogDebugM(ioContext1.getSystem().getLogger(), ioIndiv1);
	Beagle_LogDebugM(ioContext1.getSystem().getLogger(), ioIndiv2);

	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's element and its optional key attributes.
 *  \param inIter XML iterator on the operator's element.
 *  \param ioSystem Evolutionary system (unused).
 *  \throw Beagle::IOException If the element is not named after the operator.
 *
 *  A non-empty `matingpb` replaces the mating probability key, a non-empty
 *  `distrpb` the distribution probability key, and a non-empty legacy
 *  `mutdistribpb` replaces it again.
 */
template <class T>
void Beagle::EC::CrossoverUniformOpT<T>::readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string lMatingProbaReadName = inIter->getAttribute("matingpb");
	if(lMatingProbaReadName.empty() == false) mMatingProbaName = lMatingProbaReadName;
	std::string lDistribProbaReadName = inIter->getAttribute("distrpb");
	if(lDistribProbaReadName.empty() == false) mDistribProbaName = lDistribProbaReadName;
	// For backward compatibility, accept ancient name "mutdistribpb"
	std::string lDistribProbaReadNameLegacy = inIter->getAttribute("mutdistribpb");
	if(lDistribProbaReadNameLegacy.empty() == false) mDistribProbaName = lDistribProbaReadNameLegacy;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the `matingpb` and `distrpb` attributes.
 *  \param ioStreamer XML streamer, positioned inside the operator's element.
 *  \param inIndent Whether output is indented.
 */
template <class T>
void Beagle::EC::CrossoverUniformOpT<T>::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	CrossoverOp::writeContent(ioStreamer, inIndent);
	ioStreamer.insertAttribute("distrpb", mDistribProbaName);
	Beagle_StackTraceEndM();
}


#endif // Beagle_EC_CrossoverUniformOpT_hpp
