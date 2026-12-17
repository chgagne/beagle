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
 *  \file   Beagle/Core/Genotype.hpp
 *  \brief  Definition of the type Genotype.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Genotype, the abstract base class of the genotypes held by
 *  an individual.
 */

#ifndef Beagle_Core_Genotype_hpp
#define Beagle_Core_Genotype_hpp

#include "Beagle/Core/XML.hpp"

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/Allocator.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/Pointer.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/Container.hpp"
#include "Beagle/Core/Member.hpp"


namespace Beagle
{

// Forward declaration
class Context;


/*!
 *  \class Genotype Beagle/Core/Genotype.hpp "Beagle/Core/Genotype.hpp"
 *  \brief Abstract base class of genotypes, the encoded solutions that individuals hold.
 *  \ingroup Core
 *  \ingroup Pop
 *
 *  A Beagle::Individual is a container of genotypes plus a fitness. Each
 *  representation library derives its own genotype from this class, usually
 *  together with a standard container of its genes: Beagle::BitStr::BitString,
 *  Beagle::IntVec::IntegerVector, Beagle::FltVec::FloatVector,
 *  Beagle::SAES::PairVector, Beagle::GP::Tree and Beagle::LinGP::Program.
 *  Genotype only fixes the interface that the generic code uses: the size, a
 *  swap of two genes, and the XML layout. The class is abstract (copy() and
 *  getType() come from Beagle::Member and are left to the derived classes), and
 *  its allocator type is an abstract allocator; individuals allocate their
 *  genotypes through the factory, by type name or through the `Genotype`
 *  concept that each library's package sets to its genotype.
 *
 *  \par XML
 *  write() opens a `Genotype` element with the attribute `type`, the factory
 *  name of the derived class (getType()), and lets writeContent() fill it:
 *  \code{.xml}
 *  <Genotype type="BitStr-BitString" size="4">0110</Genotype>
 *  \endcode
 *  readWithContext() here only checks the tag and the type; the derived classes
 *  replace it with a reader of their content.
 *
 *  \sa Beagle::Individual, Beagle::Member
 */
class Genotype : public Member
{

public:

	//! Genotype allocator type.
	typedef AbstractAllocT<Genotype, Member::Alloc> Alloc;
	//! Genotype handle type.
	typedef PointerT<Genotype, Member::Handle> Handle;
	//! Genotype bag type.
	typedef ContainerT<Genotype, Member::Bag> Bag;

	//! Default constructor.
	Genotype()
	{ }
	//! Destructor.
	virtual ~Genotype()
	{ }

	virtual const std::string& getName() const;
	virtual unsigned int       getSize() const;
	virtual void               swap(unsigned int inI, unsigned int inJ);
	virtual void               readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext);
	virtual void               write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
	virtual void               writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
};

}

#endif // Beagle_Core_Genotype_hpp
