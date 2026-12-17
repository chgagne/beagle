/*
 *  Open BEAGLE
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
 *
 *  This library is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU Lesser General Public
 *  License as published by the Free Software Foundation; either
 *  version 2.1 of the License, or (at your option) any later version.
 *
 *  This library is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *  Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public
 *  License along with this library; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Contact:
 *  Laboratoire de Vision et Systemes Numeriques
 *  Departement de genie electrique et de genie informatique
 *  Universite Laval, Quebec, Canada, G1K 7P4
 *  http://vision.gel.ulaval.ca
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
 *  separated by any single character. The text is not validated: a separator
 *  at the end, or text with only whitespace, adds a spurious last value
 *  (`DBL_MAX`, the value the element is preset to before each read, with both
 *  libc++ and libstdc++),
 *  and text that is not a number adds a value (0) and stops the reading.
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
