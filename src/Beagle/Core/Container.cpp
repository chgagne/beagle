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
 *  \file   Beagle/Core/Container.cpp
 *  \brief  Source code of class Container.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <algorithm>

using namespace Beagle;


/*!
 *  \brief Constructs a container of \p inN copies of a handle.
 *  \param inN Initial number of elements.
 *  \param inModel Handle copied into every element: all the elements point to the
 *    same object (NULL by default).
 */
Container::Container(unsigned int inN, Object::Handle inModel) :
	std::vector<Object::Handle>(inN, inModel)
{ }


/*!
 *  \brief Tests whether two containers have the same size and equal elements.
 *  \param inRightObj Container compared with this one.
 *  \return True if the sizes are equal and each pair of elements is equal: both NULL,
 *    or both non-NULL with Object::isEqual() true.
 *  \throw Beagle::BadCastException In a Debug build, if \p inRightObj is not a
 *    Container.
 */
bool Container::isEqual(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const Container& lRightContainer = castObjectT<const Container&>(inRightObj);
	if(size() != lRightContainer.size()) return false;
	Container::const_iterator lFirstIter1 = begin();
	Container::const_iterator lLastIter1 = begin() + size();
	Container::const_iterator lFirstIter2 = lRightContainer.begin();
	return std::equal(lFirstIter1, lLastIter1, lFirstIter2, IsEqualPointerPredicate());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this container comes before another, comparing their common
 *    prefix.
 *  \param inRightObj Container compared with this one.
 *  \return True if, over the first \f$\min(n_1, n_2)\f$ elements, this container is
 *    lexicographically less than \p inRightObj, the elements being compared with
 *    Object::isLess() (a NULL handle is never less, nor greater).
 *  \throw Beagle::BadCastException In a Debug build, if \p inRightObj is not a
 *    Container.
 *
 *  The sizes are not compared: when one container is a prefix of the other, neither
 *  is less than the other.
 */
bool Container::isLess(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const Container&          lRightContainer = castObjectT<const Container&>(inRightObj);
	unsigned int              lSizeCompared = minOf<unsigned int>(size(), lRightContainer.size());
	Container::const_iterator lFirstIter1 = begin();
	Container::const_iterator lLastIter1 = begin() + lSizeCompared;
	Container::const_iterator lFirstIter2 = lRightContainer.begin();
	Container::const_iterator lLastIter2 = lRightContainer.begin() + lSizeCompared;
	return std::lexicographical_compare(lFirstIter1,
	                                    lLastIter1,
	                                    lFirstIter2,
	                                    lLastIter2,
	                                    IsLessPointerPredicate());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the elements of the container in place from a `Bag` element.
 *  \param inIter The `Bag` element.
 *  \throw Beagle::IOException If \p inIter is not a `Bag` element, or if its number
 *    of child nodes differs from size().
 *  \throw Beagle::AssertException In a Debug build, if an element to read is NULL.
 *
 *  The container is not resized and no object is allocated: the i-th child is read
 *  by the i-th object, and a `<NullHandle/>` child sets the i-th handle to NULL.
 *  All child nodes are counted, text and comments included.
 */
void Container::read(Beagle::XML::ConstIterator inIter)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Bag"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Bag> expected!");
	Beagle::XML::ConstIterator lChild = inIter->getFirstChild();
	unsigned int               lSize;
	for(lSize = 0; lChild; ++lSize) ++lChild;
	if(lSize != size()) {
		std::ostringstream lOSS;
		lOSS << "number of elements found in XML (" << lSize;
		lOSS << ") mismatch real size of container (" << size() << ")!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	lChild = inIter->getFirstChild();
	for(unsigned int j = 0; lChild; ++j) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "NullHandle")) {
			(*this)[j] = NULL;
		} else {
			Beagle_NonNullPointerAssertM((*this)[j]);
			(*this)[j]->read(lChild);
		}
		++lChild;
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the container as a `Bag` element, one child per element.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 *
 *  Each object writes itself; a NULL handle is written `<NullHandle/>`.
 */
void Container::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("Bag", inIndent);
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
