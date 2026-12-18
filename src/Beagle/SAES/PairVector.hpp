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
 *  \file   Beagle/SAES/PairVector.hpp
 *  \brief  Definition of the type SAES::PairVector.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::SAES::Pair, a (value, strategy) pair, and
 *  Beagle::SAES::PairVector, the SA-ES genotype made of such pairs.
 */


#ifndef Beagle_SAES_PairVector_hpp
#define Beagle_SAES_PairVector_hpp

#include <vector>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace SAES
{

/*!
 *  \struct Pair Beagle/SAES/PairVector.hpp "Beagle/SAES/PairVector.hpp"
 *  \brief One element of an SA-ES genotype: a value and the standard deviation
 *    of its mutation.
 *  \ingroup SAESF
 *
 *  A plain struct with public members. A default pair is (0, 1).
 */
struct Pair
{
	double mValue;      //!< Value \f$x_i\f$ of the variable.
	double mStrategy;   //!< Strategy parameter \f$\sigma_i\f$: standard deviation of the mutation of \c mValue.

	Pair(double inValue = 0.0, double inStrategy = 1.0);
	bool operator==(const Pair& inRightPair) const;
};


/*!
 *  \class PairVector Beagle/SAES/PairVector.hpp "Beagle/SAES/PairVector.hpp"
 *  \brief SA-ES genotype: a vector of (value, strategy) pairs.
 *  \ingroup SAESF
 *  \ingroup Pop
 *
 *  PairVector is both a Beagle::Genotype and a std::vector of Beagle::SAES::Pair,
 *  so the operators index it directly: `(*lVector)[i].mValue` is the value
 *  \f$x_i\f$ and `(*lVector)[i].mStrategy` its standard deviation
 *  \f$\sigma_i\f$. The strategies evolve with the values (see
 *  Beagle::SAES::MutationOp); the vector itself places no constraint on them.
 *  Nothing in the class forces all the individuals of a population to have the
 *  same length, and the recombination operators accept vectors of different
 *  lengths, but Beagle::SAES::MutationQROp assumes at most
 *  `saes.init.vectorsize` pairs.
 *
 *  \par XML
 *  A PairVector is written as a `Genotype` element whose type is
 *  `SAES-PairVector`, with a `size` attribute and, as content, the pairs as
 *  `(value,strategy)` separated by `/`:
 *  \code{.xml}
 *  <Genotype type="SAES-PairVector" size="3">(0.5,1)/(-1.25,0.75)/(3,0.01)</Genotype>
 *  \endcode
 *  Numbers are written with 17 significant digits, so a milestone restores the
 *  vector exactly. On reading, `size` is ignored (the content gives the
 *  length), the `type` attribute may be absent but otherwise must be
 *  `SAES-PairVector`, white space is allowed around the numbers, the
 *  parentheses and the `/`, anything else throws a Beagle::IOException (since
 *  4.0; reading stopped silently at a white space before a `/` or at any other
 *  character, ignoring the rest of the content), and an element without
 *  content is an empty vector.
 *
 *  \sa Beagle::SAES::Pair, Beagle::FltVec::FloatVector
 */
class PairVector : public Genotype, public std::vector<Pair>
{

public:

	//! PairVector allocator type.
	typedef AllocatorT<PairVector, Genotype::Alloc> Alloc;
	//! PairVector handle type.
	typedef PointerT<PairVector, Genotype::Handle> Handle;
	//! PairVector bag type.
	typedef ContainerT<PairVector, Genotype::Bag> Bag;

	explicit PairVector(unsigned int inSize = 0, Pair inModel = Pair(0.f, 1.f));

	virtual void               copy(const Member& inOriginal, System& ioSystem);
	virtual unsigned int       getSize() const;
	virtual const std::string& getType() const;
	virtual void               swap(unsigned int inI, unsigned inJ);
	virtual bool               isEqual(const Object& inRightObj) const;
	virtual void               readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext);
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
};

}
}

#endif // Beagle_SAES_PairVector_hpp
