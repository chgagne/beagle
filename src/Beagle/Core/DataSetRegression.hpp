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
 *  \file   Beagle/Core/DataSetRegression.hpp
 *  \brief  Definition of the class DataSetRegression.
 *  \author Christian Gagne <cgagne@gmail.com>
 *
 *  Declares Beagle::DataSetRegression, a System component holding the samples
 *  (inputs and target) of a regression problem.
 */

#ifndef Beagle_Core_DataSetRegression_hpp
#define Beagle_Core_DataSetRegression_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Vector.hpp"
#include "Beagle/Core/Component.hpp"
#include <vector>


namespace Beagle
{

/*!
 *  \class DataSetRegression Beagle/Core/DataSetRegression.hpp "Beagle/Core/DataSetRegression.hpp"
 *  \brief System component holding the samples of a regression problem.
 *  \ingroup Core
 *  \ingroup Sys
 *
 *  A DataSetRegression is a std::vector of samples, each a
 *  `std::pair<double, Beagle::Vector>`: \c first is the target value, \c second
 *  the input vector. The class adds no access method of its own: an evaluation
 *  operator fetches the component from the System by name and iterates over it
 *  as a vector. Being a Beagle::Component, it is written into the `<System>`
 *  element of each milestone and read back on restart, so a restarted run
 *  evaluates the same samples.
 *
 *  The samples are filled in one of three ways:
 *  - by the program, before or during the evolver's initialization (the symbreg
 *    example adds an empty component, and its evaluation operator draws 20
 *    samples of a quartic polynomial in init() when the set is still empty);
 *  - from a comma-separated text file, with readCSV();
 *  - from XML, with readWithSystem(), when a milestone is read.
 *
 *  The inputs of different samples are not required to have the same length;
 *  the class checks nothing about it, and the evaluation operator decides what
 *  a length mismatch means.
 *
 *  \par XML
 *  The element has the component's name (`DataSetRegression` by default), an
 *  optional `size` attribute, the number of samples, checked against the number
 *  of `<Data>` children when present, and one `<Data>` element per sample. Its
 *  required `target` attribute is the target value and its content the input
 *  vector, the values separated by `;`. A sample without inputs is an empty
 *  `<Data>` element.
 *  \code{.xml}
 *  <DataSetRegression size="2">
 *    <Data target="4.0">1.0</Data>
 *    <Data target="0.5">0.25;0.75</Data>
 *  </DataSetRegression>
 *  \endcode
 *  Values are written with 17 significant digits, enough to read back the same
 *  doubles.
 *
 *  \sa Beagle::DataSetClassification, Beagle::Vector, Beagle::Component
 */
class DataSetRegression : public Component, public std::vector<std::pair<double, Beagle::Vector>>
{

public:

	//! DataSetRegression allocator type.
	typedef AllocatorT<DataSetRegression, Component::Alloc> Alloc;
	//! DataSetRegression handle type.
	typedef PointerT<DataSetRegression, Component::Handle> Handle;
	//! DataSetRegression bag type.
	typedef ContainerT<DataSetRegression, Component::Bag> Bag;

	explicit DataSetRegression(const std::string& inName = std::string("DataSetRegression"));
	//! Destructor.
	virtual ~DataSetRegression()
	{ }

	void         readCSV(std::istream& ioIS);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;
};

}

#endif // Beagle_Core_DataSetRegression_hpp
