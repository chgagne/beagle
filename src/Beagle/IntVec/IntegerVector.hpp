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
 *  \file   Beagle/IntVec/IntegerVector.hpp
 *  \brief  Definition of the type IntVec::IntegerVector.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::IntVec::IntegerVector, the genotype of the IntVec library.
 */

#ifndef Beagle_IntVec_IntegerVector_hpp
#define Beagle_IntVec_IntegerVector_hpp

#include "Beagle/IntVec.hpp"

#include <vector>


namespace Beagle
{
namespace IntVec
{

/*!
 *  \class IntegerVector Beagle/IntVec/IntegerVector.hpp "Beagle/IntVec/IntegerVector.hpp"
 *  \brief Integer vector genotype: a `std::vector<int>` that is also a Beagle::Genotype.
 *  \ingroup IntVecF
 *
 *  The class adds to `std::vector<int>` what a genotype needs: copy, comparison,
 *  XML input and output, and swap() of two positions, which the sequence
 *  mutations use. It puts no constraint on the values: the operators that fill it
 *  decide whether it holds integers in ranges or a permutation of indices (see
 *  the \ref IntVecF "library description"). Operators access the values with the
 *  vector interface.
 *
 *  An individual may hold several integer vectors; the IntVec initialization
 *  operators create one.
 *
 *  \par Comparison
 *  isEqual() is true when both vectors have the same size and the same values.
 *  isLess() compares vectors of the same size lexicographically and is false for
 *  vectors of different sizes, in both directions.
 *
 *  \par XML
 *  The values are written in order, separated by semicolons, with the size as an
 *  attribute:
 *  \code{.xml}
 *  <Genotype type="IntVec-IntegerVector" size="5">3;0;4;1;2</Genotype>
 *  \endcode
 *  On reading, `type` is optional (if present, it must be `IntVec-IntegerVector`
 *  or the name written up to 4.0.0-alpha2, `GA-IntegerVector`; writing always
 *  uses `IntVec-IntegerVector`)
 *  and `size` is ignored: the vector takes as many values as the content holds.
 *  Values are separated by whitespace or by one character that cannot be part
 *  of a number, with optional whitespace around it; malformed text throws a
 *  Beagle::IOException (since 4.0; see readWithContext()). An empty vector is
 *  written with no content and reads back as empty.
 *
 *  \sa Beagle::IntVec::InitializationOp, Beagle::IntVec::InitIndicesOp
 */
class IntegerVector : public Genotype, public std::vector<int>
{

public:

	//! IntegerVector allocator type.
	typedef AllocatorT<IntegerVector, Genotype::Alloc> Alloc;
	//! IntegerVector handle type.
	typedef PointerT<IntegerVector, Genotype::Handle> Handle;
	//! IntegerVector bag type.
	typedef ContainerT<IntegerVector, Genotype::Bag> Bag;

	explicit IntegerVector(unsigned int inSize = 0, int inModel = 0);

	virtual void               copy(const Member& inOriginal, System& ioSystem);
	virtual unsigned int       getSize() const;
	virtual const std::string& getType() const;
	virtual bool               isEqual(const Object& inRightObj) const;
	virtual bool               isLess(const Object& inRightObj) const;
	virtual void               readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext);
	virtual void               swap(unsigned int inI, unsigned inJ);
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
};

}
}

#endif // Beagle_IntVec_IntegerVector_hpp
