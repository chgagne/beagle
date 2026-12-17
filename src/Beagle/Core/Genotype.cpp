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
 *  \file   Beagle/Core/Genotype.cpp
 *  \brief  Source code of class Genotype.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

using namespace Beagle;

// Each method below is documented with \fn, and its definition is hidden from
// Doxygen between \cond and \endcond: Doxygen takes the base class
// Genotype::Bag of Beagle::Individual for a namespace Genotype, and would
// otherwise attach these definitions to that namespace instead of the class.


/*!
 *  \fn const std::string& Beagle::Genotype::getName() const
 *  \brief Returns the name of the member concept: "Genotype".
 *  \return The string "Genotype", for every derived class.
 */
//! \cond
const std::string& Genotype::getName() const
{
	Beagle_StackTraceBeginM();
	const static std::string lName("Genotype");
	return lName;
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn unsigned int Beagle::Genotype::getSize() const
 *  \brief Returns the size of the genotype, in genes.
 *  \return Number of genes, as defined by the derived class.
 *  \throw Beagle::InternalException Always, in this base class: the derived classes
 *    define it.
 *
 *  Beagle::Individual::getSize() sums it over the individual's genotypes.
 */
//! \cond
unsigned int Genotype::getSize() const
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("getSize", "Genotype", getType());
	return 0;
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::Genotype::swap(unsigned int inI, unsigned int inJ)
 *  \brief Exchanges two genes of the genotype.
 *  \param inI Index of the first gene.
 *  \param inJ Index of the second gene.
 *  \throw Beagle::InternalException Always, in this base class: a derived class that
 *    supports gene exchanges defines it.
 *
 *  Used by the permutation mutations of the IntVec library.
 */
//! \cond
void Genotype::swap(unsigned int /*inI*/, unsigned int /*inJ*/)
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("swap", "Genotype", getType());
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::Genotype::readWithContext(Beagle::XML::ConstIterator inIter, Beagle::Context& ioContext)
 *  \brief Checks that an XML element is a genotype of this type.
 *  \param inIter XML iterator on the element.
 *  \param ioContext Evolutionary context; not used here.
 *  \throw Beagle::IOException If the element is not `Genotype`, or if its `type`
 *    attribute is present and differs from getType().
 *
 *  Reads no content; the derived classes replace this method with a reader of
 *  their content.
 */
//! \cond
void Genotype::readWithContext(Beagle::XML::ConstIterator inIter, Context& /*ioContext*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Genotype")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Genotype> expected!");
	}
	std::string lGenotypeType = inIter->getAttribute("type");
	if((lGenotypeType.empty() == false) && (lGenotypeType != getType())) {
		std::ostringstream lOSS;
		lOSS << "type given '" << lGenotypeType << "' mismatch type of the genotype '";
		lOSS << getType() << "'!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::Genotype::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
 *  \brief Writes the genotype as a `Genotype` element.
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the output is indented; passed to writeContent().
 *
 *  Opens `<Genotype type="...">` with getType(), calls writeContent() and closes
 *  the element. The derived classes keep this method and define writeContent().
 */
//! \cond
void Genotype::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("Genotype", inIndent);
	ioStreamer.insertAttribute("type", getType());
	writeContent(ioStreamer, inIndent);
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::Genotype::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
 *  \brief Writes the content of the genotype; writes nothing in this base class.
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the output is indented.
 */
//! \cond
void Genotype::writeContent(Beagle::XML::Streamer& /*ioStreamer*/, bool /*inIndent*/) const
{ }
//! \endcond
