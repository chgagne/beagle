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
 *  \file   Beagle/Core/DataSetClassification.hpp
 *  \brief  Definition of the class DataSetClassification.
 *  \author Christian Gagne <cgagne@gmail.com>
 *
 *  Declares Beagle::DataSetClassification, a system component holding labelled
 *  samples for classification problems.
 */

#ifndef Beagle_Core_DataSetClassification_hpp
#define Beagle_Core_DataSetClassification_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Component.hpp"
#include "Beagle/Core/Vector.hpp"
#include <vector>


namespace Beagle
{

/*!
 *  \class DataSetClassification Beagle/Core/DataSetClassification.hpp "Beagle/Core/DataSetClassification.hpp"
 *  \brief System component holding a classification data set: a list of (class label,
 *    feature vector) pairs.
 *  \ingroup Core
 *
 *  The data set is a std::vector of `std::pair<int, Beagle::Vector>`: `first` is
 *  the class label and `second` the feature values of one sample. A program
 *  creates it under a name of its choice, fills it, usually with readCSV(), and
 *  adds it to the system, where its evaluation operator finds it by name. The
 *  spambase example does:
 *  \code
 *  DataSetClassification::Handle lDataSet = new DataSetClassification("DataSet");
 *  std::ifstream lIFS("spambase.data");
 *  lDataSet->readCSV(lIFS);
 *  lSystem->addComponent(lDataSet);
 *  // in SpambaseEvalOp:
 *  // castHandleT<DataSetClassification>(ioContext.getSystem().getComponent("DataSet"));
 *  \endcode
 *  Feature vectors need not all have the same length; the class does not check it.
 *
 *  \par XML
 *  As a component, the data set is written in the `<System>` element of
 *  milestones and configuration dumps, and read back from them: an element named
 *  after the component, with the number of samples and one `Data` element per
 *  sample, holding its label and its values separated by ';' (Beagle::Vector
 *  format, 17 significant digits):
 *  \code{.xml}
 *  <DataSet size="2">
 *    <Data id="1">0.5;0;3.25</Data>
 *    <Data id="0">0;1.75;2</Data>
 *  </DataSet>
 *  \endcode
 *  The `size` attribute is optional when reading; when present it must equal the
 *  number of `Data` elements. A sample with no values is written as an empty
 *  `Data` element.
 *
 *  \sa Beagle::DataSetRegression, for real-valued targets.
 */
class DataSetClassification : public Component, public std::vector<std::pair<int, Beagle::Vector>>
{

public:

	//! DataSetClassification allocator type.
	typedef AllocatorT<DataSetClassification, Component::Alloc> Alloc;
	//! DataSetClassification handle type.
	typedef PointerT<DataSetClassification, Component::Handle> Handle;
	//! DataSetClassification bag type.
	typedef ContainerT<DataSetClassification, Component::Bag> Bag;

	explicit DataSetClassification(const std::string& inName = std::string("DataSetClassification"));
	//! Destroys the data set.
	virtual ~DataSetClassification()
	{ }

	void         readCSV(std::istream& ioIS);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
};

}

#endif // Beagle_Core_DataSetClassification_hpp
