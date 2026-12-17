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
 *  \file   Beagle/Core/IndividualBag.cpp
 *  \brief  Implementation of the class IndividualBag.
 *  \author Matthew Walker
 *  \author Christian Gagne
 */

#include "Beagle/Core.hpp"

#include <fstream>

using namespace Beagle;


/*!
 *  \brief Constructs a bag of \p inN handles.
 *  \param inN Initial number of handles.
 *  \param inModel Handle copied into each slot (the slots share it); NULL by default.
 */
IndividualBag::IndividualBag(unsigned int inN, Individual::Handle inModel) :
	ContainerT<Individual, ContainerT<Genotype, Member::Bag>::Bag>(inN, inModel)
{ }


/*!
 *  \brief Not available: a bag is read with readWithContext().
 *  \param inIter XML iterator; not used.
 *  \throw Beagle::InternalException Always.
 */
void IndividualBag::read(Beagle::XML::ConstIterator)
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("read", "IndividualBag", getName());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the individuals held by the first element of a given tag in an XML file.
 *  \param inFileName Name of the file read.
 *  \param ioSystem System used to read: its factory allocates a context of the
 *    `Context` concept and the individuals; its logger reports the read.
 *  \param inBagTag Tag of the element whose children are read, searched anywhere
 *    under the document's first element (path `//` followed by the tag).
 *  \return True if an element of that tag was found (even with no individual in
 *    it); false if there is none, including when the file is missing or empty.
 *  \throw std::runtime_error If the file holds malformed XML.
 *  \throw Beagle::IOException If an individual cannot be read.
 *
 *  The children of the element found are read as by readIndividuals(), so the bag
 *  is replaced by its `Individual` and `NullHandle` children; other children are
 *  skipped. If the element has no such child but has a `Population` child, the
 *  children of that `Population` are read instead: with the default tag `Deme`,
 *  this reads the individuals of the first deme of a milestone, where a deme
 *  keeps them inside its `Population` child.
 */
bool IndividualBag::readFromFile(std::string inFileName,
                                 System&     ioSystem,
                                 std::string inBagTag)
{
	Beagle_StackTraceBeginM();
	std::ifstream         lIFS(inFileName.c_str());
	Beagle::XML::Document lParser(lIFS, inFileName);
	lIFS.close();
	Beagle::XML::ConstFinder   lBagFinder(lParser.getFirstDataTag());
	Beagle::XML::ConstIterator lIndivTag = lBagFinder.find(std::string("//") + inBagTag);
	if(!lIndivTag) return false;

	Context::Alloc::Handle lContextAlloc =
		castHandleT<Context::Alloc>(ioSystem.getFactory().getConceptAllocator("Context"));
	Context::Handle lContext =
		castHandleT<Context>(lContextAlloc->allocate());
	lContext->setSystemHandle(&ioSystem);

	Beagle_LogInfoM(
		ioSystem.getLogger(),
		std::string("Reading an individual bag from file '") + inFileName +
			std::string("' that is in-between the XML tags '") + inBagTag + std::string("'"));

	// A milestone deme holds its individuals in its Population child.
	Beagle::XML::ConstIterator lFirst = lIndivTag->getFirstChild();
	bool                       lHasIndividual = false;
	Beagle::XML::ConstIterator lPopulation;
	for(Beagle::XML::ConstIterator lChild = lFirst; lChild; ++lChild) {
		if(lChild->getType() != Beagle::XML::eData) continue;
		if((lChild->getValue() == "Individual") || (lChild->getValue() == "NullHandle")) lHasIndividual = true;
		if((lChild->getValue() == "Population") && !lPopulation) lPopulation = lChild;
	}
	if(!lHasIndividual && lPopulation) lFirst = lPopulation->getFirstChild();

	readIndividuals(lFirst, *lContext);

	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the bag from an `IndividualBag` element.
 *  \param inIter XML iterator on the element.
 *  \param ioContext Evolutionary context used to read the individuals.
 *  \throw Beagle::IOException If the element is not `IndividualBag`, or if an
 *    individual cannot be read.
 *
 *  Passes the element's first child element to readIndividuals(), which reads it
 *  and its siblings. An element without child elements, as written for an empty
 *  bag, empties the bag.
 */
void IndividualBag::readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "IndividualBag"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <IndividualBag> expected!");
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if(lChild->getType() == Beagle::XML::eData) {
			readIndividuals(lChild, ioContext);
			return;
		}
	}
	// No child element: an empty bag.
	clear();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the bag with the individuals of a list of sibling elements.
 *  \param inIter XML iterator on the first sibling read; the following siblings are
 *    read too.
 *  \param ioContext Evolutionary context; its system's factory allocates the
 *    individuals. Its individual handle and index are set to each individual while
 *    it is read, and restored at the end.
 *  \throw Beagle::IOException If an individual's type is unknown to the factory, or
 *    if no type is given and no `Individual` concept is set.
 *
 *  Empties the bag, then appends a NULL handle for each `NullHandle` element and a
 *  new individual for each `Individual` element, allocated from its `type`
 *  attribute or the `Individual` concept and read with
 *  Beagle::Individual::readWithContext(). Other nodes are skipped.
 */
void IndividualBag::readIndividuals(Beagle::XML::ConstIterator inIter, Context& ioContext)
{
	Beagle_StackTraceBeginM();

	clear();
	Individual::Handle lPrevIndivHandle = ioContext.getIndividualHandle();
	unsigned int       lPrevIndivIndex = ioContext.getIndividualIndex();

	for(Beagle::XML::ConstIterator lIter = inIter; lIter; ++lIter) {
		if(lIter->getType() != Beagle::XML::eData) continue;
		if(lIter->getValue() == "NullHandle") {
			push_back(NULL);
			continue;
		} else if(lIter->getValue() != "Individual")
			continue;

		Individual::Alloc::Handle lIndivAlloc = NULL;
		std::string               lIndivTypeName = lIter->getAttribute("type");
		const Factory&            lFactory = ioContext.getSystem().getFactory();
		if(lIndivTypeName.empty()) {
			lIndivAlloc =
				castHandleT<Individual::Alloc>(lFactory.getConceptAllocator("Individual"));
			if(lIndivAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "Individual object can't be read, ";
				lOSS << "it appears that its type is not given and that there is not ";
				lOSS << "valid concept allocator associated to it!";
				throw Beagle_IOExceptionNodeM(*lIter, lOSS.str());
			}
		} else {
			lIndivAlloc =
				castHandleT<Individual::Alloc>(lFactory.getAllocator(lIndivTypeName));
			if(lIndivAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "Type '" << lIndivTypeName << "' associated to individual object ";
				lOSS << "is not valid!";
				throw Beagle_IOExceptionNodeM(*lIter, lOSS.str());
			}
		}
		Individual::Handle lReadIndiv = castHandleT<Individual>(lIndivAlloc->allocate());
		const unsigned int lBackIndex = size();
		push_back(lReadIndiv);
		ioContext.setIndividualHandle(lReadIndiv);
		ioContext.setIndividualIndex(lBackIndex);
		lReadIndiv->readWithContext(lIter, ioContext);
	}

	ioContext.setIndividualIndex(lPrevIndivIndex);
	ioContext.setIndividualHandle(lPrevIndivHandle);

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the bag as an `IndividualBag` element (see the class description).
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the individuals are indented.
 *
 *  A NULL handle is written as an empty `NullHandle` element.
 */
void IndividualBag::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("IndividualBag", inIndent);
	for(unsigned int i = 0; i < size(); ++i) {
		if((*this)[i] == NULL) {
			ioStreamer.openTag("NullHandle");
			ioStreamer.closeTag();
		} else {
			(*this)[i]->write(ioStreamer, inIndent);
		}
	}
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
