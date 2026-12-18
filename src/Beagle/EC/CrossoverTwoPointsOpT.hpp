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
 *  \file   Beagle/EC/CrossoverTwoPointsOpT.hpp
 *  \brief  Definition of the template class CrossoverTwoPointsOpT.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares and defines Beagle::EC::CrossoverTwoPointsOpT, the two-point
 *  crossover for vector-like genotypes.
 */

#ifndef Beagle_EC_CrossoverTwoPointsOpT_hpp
#define Beagle_EC_CrossoverTwoPointsOpT_hpp

#include <string>

#include "Beagle/Core.hpp"
#include "Beagle/EC/CrossoverOp.hpp"


namespace Beagle
{

namespace EC
{

/*!
 *  \class CrossoverTwoPointsOpT Beagle/EC/CrossoverTwoPointsOpT.hpp "Beagle/EC/CrossoverTwoPointsOpT.hpp"
 *  \brief Two-point crossover of vector-like genotypes: the two parents exchange a segment.
 *  \tparam T Genotype type: a Beagle::Genotype subclass with the interface of a
 *    `std::vector` (`size()`, `operator[]`, `value_type`) and a `Handle` type.
 *  \ingroup EC
 *  \ingroup Op
 *
 *  The representation libraries derive their two-point crossovers from this
 *  template (BitStr, IntVec, FltVec, LinGP), giving their own key and name.
 *  Pairing, fitness invalidation and History come from Beagle::EC::CrossoverOp;
 *  this class implements mate().
 *
 *  \par Algorithm
 *  Only positions that exist in both parents count: for a genotype of each
 *  parent, the usable length \e n is the shorter of the two lengths.
 *  - **One genotype** (\e n >= 2). Two cut points are drawn, \f$c_1\f$
 *    uniformly in [1, \e n] and \f$c_2\f$ uniformly in [1, \e n - 1]; if
 *    \f$c_2 \ge c_1\f$, \f$c_2\f$ is incremented, otherwise the two are swapped.
 *    The result is a pair \f$1 \le c_1 < c_2 \le n\f$, every such pair having
 *    the same probability \f$2 / (n(n-1))\f$. The elements \f$c_1\f$ to
 *    \f$c_2 - 1\f$ are exchanged:
 *    \verbatim
      c1 = 2, c2 = 5
      parent 1   a a | a a a | a a        offspring 1   a a | b b b | a a
      parent 2   b b | b b b | b b   ->   offspring 2   b b | a a a | b b
      \endverbatim
 *    The segment is never empty and may run to the end of the usable length; the
 *    first element is never exchanged. With \e n < 2 nothing is done and mate()
 *    returns false.
 *  - **Several genotypes** (the shorter of the two genotype counts is used). The
 *    genotypes are seen as one sequence, the concatenation of their usable
 *    lengths, of total length \e N, and the two cut points are drawn on it as
 *    above, with \e N for \e n: every segment \f$1 \le c_1 < c_2 \le N\f$ has
 *    the same probability. Every genotype that lies inside the segment is
 *    exchanged whole (the two individuals swap their genotype handles), and a
 *    genotype that a cut falls in exchanges its elements inside the segment. A
 *    genotype with no usable position is exchanged when \f$c_1\f$ is at or
 *    before its place and \f$c_2\f$ after it. With \e N < 2, mate() returns
 *    false.
 *
 *  \par
 *  For example, with three genotypes of usable lengths 2, 3 and 2 (\e N = 7),
 *  the segment \f$c_1 = 1\f$, \f$c_2 = 6\f$ exchanges the second element of
 *  the first genotype, the second genotype whole and the first element of the
 *  third one. With one genotype this is the crossover above, with the same
 *  draws. Since 4.0 the segment is drawn over the concatenation, symmetric with
 *  Beagle::EC::CrossoverOnePointOpT; before, both cut points fell in one
 *  genotype chosen by length, and no genotype was exchanged whole.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `ec.cx2p.prob` | Double | 0.3 | Mating probability (see Beagle::EC::CrossoverOp). |
 *  The key is the constructor argument; the representation subclasses use
 *  their own (for example `bitstr.cx2p.prob`).
 *
 *  \par XML
 *  As for Beagle::EC::CrossoverOp: the operator's name with an optional
 *  `matingpb` attribute, and two child breeders in a breeder tree.
 *
 *  \par Threading and life cycle
 *  As for Beagle::EC::CrossoverOp. mate() draws from the first context's
 *  randomizer only.
 *
 *  \sa Beagle::EC::CrossoverOnePointOpT, Beagle::EC::CrossoverUniformOpT
 */
template <class T>
class CrossoverTwoPointsOpT : public Beagle::EC::CrossoverOp
{

public:

	//! CrossoverTwoPointsOpT allocator type.
	typedef Beagle::AllocatorT<CrossoverTwoPointsOpT<T>, Beagle::EC::CrossoverOp::Alloc>
		Alloc;
	//! CrossoverTwoPointsOpT handle type.
	typedef Beagle::PointerT<CrossoverTwoPointsOpT<T>, Beagle::EC::CrossoverOp::Handle>
		Handle;
	//! CrossoverTwoPointsOpT bag type.
	typedef Beagle::ContainerT<CrossoverTwoPointsOpT<T>, Beagle::EC::CrossoverOp::Bag>
		Bag;

	explicit CrossoverTwoPointsOpT(std::string inMatingPbName = "ec.cx2p.prob",
	                               std::string inName = "CrossoverTwoPointsOpT");
	//! Destructor.
	virtual ~CrossoverTwoPointsOpT()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual bool mate(Beagle::Individual& ioIndiv1, Beagle::Context& ioContext1,
	                  Beagle::Individual& ioIndiv2, Beagle::Context& ioContext2);
};

}

}


/*!
 *  \brief Constructs a two-point crossover operator.
 *  \param inMatingPbName Register key of the mating probability.
 *  \param inName Name of the operator, used as its XML tag.
 */
template <class T>
Beagle::EC::CrossoverTwoPointsOpT<T>::CrossoverTwoPointsOpT(std::string inMatingPbName,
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
void Beagle::EC::CrossoverTwoPointsOpT<T>::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	{
		Register::Description lDescription(
			"Individual 2-points crossover pb.",
			"Double",
			"0.3",
			"GA two-points crossover probability of a single individual.");
		mMatingProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMatingProbaName, new Double(0.3), lDescription));
	}
	Beagle::EC::CrossoverOp::registerParams(ioSystem);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Exchanges a random segment between two individuals.
 *  \param ioIndiv1   First individual, modified; its genotypes must be of type T.
 *  \param ioContext1 Context of the first individual; its randomizer draws the points.
 *  \param ioIndiv2   Second individual, modified; its genotypes must be of type T.
 *  \param ioContext2 Context of the second individual (unused).
 *  \return False if there is no genotype or the genotypes have fewer than 2
 *    usable positions in all, true otherwise.
 *
 *  See the class description for the cut points. They and the genotypes before
 *  and after are logged at the verbose and debug levels.
 */
template <class T>
bool Beagle::EC::CrossoverTwoPointsOpT<T>::mate(Beagle::Individual& ioIndiv1,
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
		unsigned int lMatingPoint1 = ioContext1.getSystem().getRandomizer().rollInteger(1, lSize);
		unsigned int lMatingPoint2 = ioContext1.getSystem().getRandomizer().rollInteger(1, (lSize - 1));
		if(lMatingPoint2 >= lMatingPoint1)
			++lMatingPoint2;
		else {
			unsigned int lTemp = lMatingPoint1;
			lMatingPoint1 = lMatingPoint2;
			lMatingPoint2 = lTemp;
		}

		Beagle_LogDebugM(ioContext1.getSystem().getLogger(), *lGenotype1);
		Beagle_LogDebugM(ioContext1.getSystem().getLogger(), *lGenotype2);
		Beagle_LogVerboseM(
			ioContext1.getSystem().getLogger(),
			"Mating individuals after the " << uint2ordinal(lMatingPoint1) << " element and before the " << uint2ordinal(lMatingPoint2 + 1) << " element");

		for(unsigned int i = lMatingPoint1; i < lMatingPoint2; ++i) {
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
		// The cut points are drawn on the concatenation, as for one genotype.
		unsigned int lMatingPoint1 = ioContext1.getSystem().getRandomizer().rollInteger(1, lTotalSize);
		unsigned int lMatingPoint2 = ioContext1.getSystem().getRandomizer().rollInteger(1, (lTotalSize - 1));
		if(lMatingPoint2 >= lMatingPoint1)
			++lMatingPoint2;
		else {
			unsigned int lTemp = lMatingPoint1;
			lMatingPoint1 = lMatingPoint2;
			lMatingPoint2 = lTemp;
		}

		Beagle_LogVerboseM(
			ioContext1.getSystem().getLogger(),
			"Mating individuals after the " << uint2ordinal(lMatingPoint1) << " element and before the " << uint2ordinal(lMatingPoint2 + 1) << " element of the concatenated genotypes");

		unsigned int lStart = 0;
		for(unsigned int g = 0; g < lNbGenotypes; ++g) {
			const unsigned int lEnd = lStart + lSizes[g];
			if((lStart >= lMatingPoint1) && (lEnd <= lMatingPoint2) && (lStart < lMatingPoint2)) {
				// Inside the segment: the genotype is exchanged whole.
				Genotype::Handle lTemp = ioIndiv1[g];
				ioIndiv1[g] = ioIndiv2[g];
				ioIndiv2[g] = lTemp;
			} else if((lEnd > lMatingPoint1) && (lStart < lMatingPoint2)) {
				// A cut falls in the genotype: its elements inside the segment are exchanged.
				typename T::Handle lGenotype1 = castHandleT<T>(ioIndiv1[g]);
				typename T::Handle lGenotype2 = castHandleT<T>(ioIndiv2[g]);
				const unsigned int lFirst = maxOf<unsigned int>(lMatingPoint1, lStart) - lStart;
				const unsigned int lLast = minOf<unsigned int>(lMatingPoint2, lEnd) - lStart;
				Beagle_LogDebugM(ioContext1.getSystem().getLogger(), *lGenotype1);
				Beagle_LogDebugM(ioContext1.getSystem().getLogger(), *lGenotype2);
				for(unsigned int i = lFirst; i < lLast; ++i) {
					typename T::value_type lTemp = (*lGenotype1)[i];
					(*lGenotype1)[i] = (*lGenotype2)[i];
					(*lGenotype2)[i] = lTemp;
				}
				Beagle_LogDebugM(ioContext1.getSystem().getLogger(), *lGenotype1);
				Beagle_LogDebugM(ioContext1.getSystem().getLogger(), *lGenotype2);
			}
			lStart = lEnd;
		}
	}

	return true;
	Beagle_StackTraceEndM();
}


#endif // Beagle_EC_CrossoverTwoPointsOpT_hpp
