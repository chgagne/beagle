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
 *  \file   Beagle/FltVec/FloatVector.hpp
 *  \brief  Definition of the type FltVec::FloatVector.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::FltVec::FloatVector, the real-valued vector genotype.
 */

#ifndef Beagle_GA_FloatVector_hpp
#define Beagle_GA_FloatVector_hpp

#include <vector>

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"


namespace Beagle
{

namespace FltVec
{

/*!
 *  \class FloatVector Beagle/FltVec/FloatVector.hpp "Beagle/FltVec/FloatVector.hpp"
 *  \brief Real-valued genotype: a `std::vector<double>`.
 *  \ingroup FltVecF
 *  \ingroup Pop
 *
 *  FloatVector is a Beagle::Genotype and a `std::vector<double>` at once:
 *  operators and evaluation code read and write the values with the vector
 *  interface. An individual made by the library's initialization operators
 *  holds one vector of `fltvec.init.vectorsize` values; the crossover and
 *  mutation operators accept individuals with several. No operator of the
 *  library changes the length. The class stores the values only: their bounds
 *  and increments are register parameters of the operators (see \ref FltVecF).
 *
 *  \par Comparisons
 *  isEqual() is true for vectors of the same length with equal values (compared
 *  with `==`, so a NaN is never equal). isLess() compares vectors of the same
 *  length lexicographically, and is false for vectors of different lengths.
 *
 *  \par XML
 *  The genotype is written as a `Genotype` element (see Beagle::Genotype) whose
 *  text is the values separated by semicolons, with a `size` attribute:
 *  \code{.xml}
 *  <Genotype type="FltVec-FloatVector" size="3">0.5;-1.25;3.0000000000000004</Genotype>
 *  \endcode
 *  The values are written with 17 significant digits
 *  (`std::numeric_limits<double>::max_digits10`), so that they read back
 *  exactly and a run restarted from a milestone continues as the uninterrupted
 *  one. On reading, `type` is optional (if present it must be
 *  `FltVec-FloatVector` or the name written up to 4.0.0-alpha2,
 *  `GA-FloatVector`; writing always uses `FltVec-FloatVector`), `size`
 *  is ignored, and an empty element gives an empty vector. The values may be
 *  separated by whitespace or by one character that cannot be part of a number,
 *  with optional whitespace around it. Malformed text throws a
 *  Beagle::IOException (since 4.0; before, a separator at the end added a
 *  spurious `DBL_MAX`, and text that is not a number added 0 and stopped the
 *  reading).
 *
 *  \sa Beagle::FltVec::Package, Beagle::FltVec::InitUniformOp,
 *      Beagle::FltVec::MutationGaussianOp
 */
class FloatVector : public Genotype, public std::vector<double>
{

public:

	//! FltVec::FloatVector allocator type.
	typedef AllocatorT<FloatVector, Genotype::Alloc> Alloc;
	//! FltVec::FloatVector handle type.
	typedef PointerT<FloatVector, Genotype::Handle> Handle;
	//! FltVec::FloatVector bag type.
	typedef ContainerT<FloatVector, Genotype::Bag> Bag;

	explicit FloatVector(unsigned int inSize = 0, double inModel = 0.0);

	virtual void               copy(const Member& inOriginal, System& ioSystem);
	virtual unsigned int       getSize() const;
	virtual const std::string& getType() const;
	virtual void               swap(unsigned int inI, unsigned inJ);
	virtual bool               isEqual(const Object& inRightObj) const;
	virtual bool               isLess(const Object& inRightObj) const;
	virtual void               readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext);
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
};

}
}

#endif // Beagle_FltVec_FloatVector_hpp
