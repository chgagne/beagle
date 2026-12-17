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
 *  \file   Beagle/EC/CrossoverOnePointOpT.hpp
 *  \brief  Definition of the template class CrossoverOnePointOpT.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares and defines Beagle::EC::CrossoverOnePointOpT, the one-point
 *  crossover for vector-like genotypes.
 */

#ifndef Beagle_EC_CrossoverOnePointOpT_hpp
#define Beagle_EC_CrossoverOnePointOpT_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC/CrossoverOp.hpp"

namespace Beagle
{

namespace EC
{

/*!
 *  \class CrossoverOnePointOpT Beagle/EC/CrossoverOnePointOpT.hpp "Beagle/EC/CrossoverOnePointOpT.hpp"
 *  \brief One-point crossover of vector-like genotypes: the two parents exchange their prefixes.
 *  \tparam T Genotype type: a Beagle::Genotype subclass with the interface of a
 *    `std::vector` (`size()`, `operator[]`, `value_type`) and a `Handle` type.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  The representation libraries derive their one-point crossovers from this
 *  template (Beagle::BitStr::CrossoverOnePointOp, Beagle::IntVec::CrossoverOnePointOp,
 *  Beagle::FltVec::CrossoverOnePointOp, Beagle::LinGP::CrossoverOnePointOp), giving
 *  their own key and name. Pairing,
 *  fitness invalidation and History come from Beagle::EC::CrossoverOp; this class
 *  implements mate().
 *
 *  \par Algorithm
 *  Both parents are cut at the same point and exchange everything before it.
 *  Only positions that exist in both parents count: for a genotype of each
 *  parent, the usable length \e n is the shorter of the two lengths.
 *  - **One genotype.** A cut point \e c is drawn uniformly in [1, \e n - 1] and
 *    the elements 0 to \e c - 1 are exchanged. With \e n < 2 nothing is done and
 *    mate() returns false. For example, with \e c = 3:
 *    \verbatim
      parent 1   a a a | a a a a        offspring 1   b b b | a a a a
      parent 2   b b b | b b b b   ->   offspring 2   a a a | b b b b
      \endverbatim
 *    Elements past the end of the shorter genotype stay in place.
 *  - **Several genotypes** (the shorter of the two genotype counts is used). The
 *    genotypes are seen as one sequence, the concatenation of their usable
 *    lengths, of total length \e N. The cut \e c is drawn uniformly in
 *    [1, \e N - 1]: every genotype that ends at or before the cut is exchanged
 *    whole (the two individuals swap their genotype handles), and the genotype
 *    the cut falls in exchanges its elements before the cut. A cut on the
 *    boundary between two genotypes exchanges the genotypes before it and
 *    nothing of the next one. With \e N < 2, mate() returns false.
 *
 *  \par
 *  For example, with two genotypes of usable lengths 4 and 3 (\e N = 7), the
 *  cut \e c = 5 exchanges the first genotype whole and the first element of the
 *  second one; \e c = 4 exchanges the first genotype only. Since 4.0 this is a
 *  true one-point crossover over the concatenation; before, only the genotype
 *  holding the cut was crossed.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.cx1p.prob` | Double | 0.3 | Mating probability (see Beagle::EC::CrossoverOp). |
 *  The key is the constructor argument; the representation subclasses use
 *  their own (`bitstr.cx1p.prob`, `intvec.cx1p.prob`, `fltvec.cx1p.prob`,
 *  `lingp.cx1p.prob`).
 *
 *  \par XML
 *  As for Beagle::EC::CrossoverOp: the operator's name with an optional
 *  `matingpb` attribute, and two child breeders in a breeder tree.
 *
 *  \par Threading and life cycle
 *  As for Beagle::EC::CrossoverOp. mate() draws from the first context's
 *  randomizer only.
 *
 *  \sa Beagle::EC::CrossoverTwoPointsOpT, Beagle::EC::CrossoverUniformOpT
 */
template <class T>
class CrossoverOnePointOpT : public Beagle::EC::CrossoverOp
{

public:

	//! CrossoverOnePointOpT allocator type.
	typedef Beagle::AllocatorT<CrossoverOnePointOpT<T>, Beagle::EC::CrossoverOp::Alloc>
		Alloc;
	//! CrossoverOnePointOpT handle type.
	typedef Beagle::PointerT<CrossoverOnePointOpT<T>, Beagle::EC::CrossoverOp::Handle>
		Handle;
	//! CrossoverOnePointOpT bag type.
	typedef Beagle::ContainerT<CrossoverOnePointOpT<T>, Beagle::EC::CrossoverOp::Bag>
		Bag;

	explicit CrossoverOnePointOpT(std::string inMatingPbName = "ec.cx1p.prob",
	                              std::string inName = "CrossoverOnePointOpT");
	//! Destructor.
	virtual ~CrossoverOnePointOpT()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual bool mate(Beagle::Individual& ioIndiv1, Beagle::Context& ioContext1,
	                  Beagle::Individual& ioIndiv2, Beagle::Context& ioContext2);
};

}

}


/*!
 *  \brief Constructs a one-point crossover operator.
 *  \param inMatingPbName Register key of the mating probability.
 *  \param inName Name of the operator, used as its XML tag.
 */
template <class T>
Beagle::EC::CrossoverOnePointOpT<T>::CrossoverOnePointOpT(std::string inMatingPbName,
                                                          std::string inName) :
	Beagle::EC::CrossoverOp(inMatingPbName, inName)
{ }


/*!
 *  \brief Registers the mating probability with a default of 0.3.
 *  \param ioSystem System whose register receives the parameter.
 *
 *  Registers the key given to the constructor (Double, default 0.3) before
 *  calling Beagle::EC::CrossoverOp::registerParams(), so that this default, and
 *  not the base class's 0.5, is the one kept.
 */
template <class T>
void Beagle::EC::CrossoverOnePointOpT<T>::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lProbaDescription(
			"Individual 1-point crossover pb.",
			"Double",
			"0.3",
			"GA one-point crossover probability of a single individual.");
		mMatingProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMatingProbaName, new Double(0.3), lProbaDescription));
	}
	EC::CrossoverOp::registerParams(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Exchanges the prefixes of two individuals before one random cut point.
 *  \param ioIndiv1   First individual, modified; its genotypes must be of type T.
 *  \param ioContext1 Context of the first individual; its randomizer draws the cut.
 *  \param ioIndiv2   Second individual, modified; its genotypes must be of type T.
 *  \param ioContext2 Context of the second individual (unused).
 *  \return False if there is no genotype or fewer than 2 usable positions, true
 *    otherwise.
 *
 *  See the class description for the cut and what is exchanged. The cut and the
 *  genotypes before and after are logged at the verbose and debug levels.
 */
template <class T>
bool Beagle::EC::CrossoverOnePointOpT<T>::mate(Beagle::Individual& ioIndiv1,
                                               Beagle::Context&    ioContext1,
                                               Beagle::Individual& ioIndiv2,
                                               Beagle::Context& /*ioContext2*/)
{
	Beagle_StackTraceBeginM();
	unsigned int lNbGenotypes = minOf<unsigned int>(ioIndiv1.size(), ioIndiv2.size());
	if(lNbGenotypes == 0) return false;
	if(lNbGenotypes == 1) {
		typename T::Handle lGenotype1 = castHandleT<T>(ioIndiv1[0]);
		typename T::Handle lGenotype2 = castHandleT<T>(ioIndiv2[0]);
		unsigned int       lSize = minOf<unsigned int>(lGenotype1->size(), lGenotype2->size());
		if(lSize < 2) return false;
		unsigned int lMatingPoint = ioContext1.getSystem().getRandomizer().rollInteger(1, (lSize - 1));

		Beagle_LogDebugM(ioContext1.getSystem().getLogger(), *lGenotype1);
		Beagle_LogDebugM(ioContext1.getSystem().getLogger(), *lGenotype2);
		Beagle_LogVerboseM(
			ioContext1.getSystem().getLogger(),
			"Mating individuals before the " << uint2ordinal(lMatingPoint + 1) << " element");

		for(unsigned int i = 0; i < lMatingPoint; ++i) {
			typename T::value_type lTemp = (*lGenotype1)[i];
			(*lGenotype1)[i] = (*lGenotype2)[i];
			(*lGenotype2)[i] = lTemp;
		}

		Beagle_LogDebugM(ioContext1.getSystem().getLogger(), *lGenotype1);
		Beagle_LogDebugM(ioContext1.getSystem().getLogger(), *lGenotype2);
	} else {
		unsigned int              lTotalSize = 0;
		std::vector<unsigned int> lSizes;
		for(unsigned int i = 0; i < lNbGenotypes; i++) {
			typename T::Handle lGenotype1 = castHandleT<T>(ioIndiv1[i]);
			typename T::Handle lGenotype2 = castHandleT<T>(ioIndiv2[i]);
			unsigned int       lSizeI = minOf<unsigned int>(lGenotype1->size(), lGenotype2->size());
			lSizes.push_back(lSizeI);
			lTotalSize += lSizeI;
		}
		if(lTotalSize < 2) return false;
		unsigned int lMatingPoint =
			ioContext1.getSystem().getRandomizer().rollInteger(1, (lTotalSize - 1));
		unsigned int lMatingGenotype = 0;
		for(; (lMatingGenotype + 1) < lNbGenotypes; lMatingGenotype++) {
			if(lMatingPoint < lSizes[lMatingGenotype])
				break;
			else
				lMatingPoint -= lSizes[lMatingGenotype];
		}

		Beagle_LogVerboseM(
			ioContext1.getSystem().getLogger(),
			"Mating the individuals before the " << uint2ordinal(lMatingPoint + 1) << " element of the " << uint2ordinal(lMatingGenotype + 1) << " genotype");

		// Every genotype before the cut is exchanged whole.
		for(unsigned int i = 0; i < lMatingGenotype; ++i) {
			Genotype::Handle lTemp = ioIndiv1[i];
			ioIndiv1[i] = ioIndiv2[i];
			ioIndiv2[i] = lTemp;
		}

		typename T::Handle lGenotype1 = castHandleT<T>(ioIndiv1[lMatingGenotype]);
		typename T::Handle lGenotype2 = castHandleT<T>(ioIndiv2[lMatingGenotype]);

		Beagle_LogDebugM(ioContext1.getSystem().getLogger(), *lGenotype1);
		Beagle_LogDebugM(ioContext1.getSystem().getLogger(), *lGenotype2);

		for(unsigned int i = 0; i < lMatingPoint; ++i) {
			typename T::value_type lTemp = (*lGenotype1)[i];
			(*lGenotype1)[i] = (*lGenotype2)[i];
			(*lGenotype2)[i] = lTemp;
		}

		Beagle_LogDebugM(ioContext1.getSystem().getLogger(), *lGenotype1);
		Beagle_LogDebugM(ioContext1.getSystem().getLogger(), *lGenotype2);
	}

	return true;
	Beagle_StackTraceEndM();
}

#endif // Beagle_EC_CrossoverOnePointOpT_hpp
