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
 *  \file   Beagle/Core/XMLFinder.hpp
 *  \brief  Definition of the class Beagle::XML::ConstFinder.
 */

#ifndef Beagle_Core_XMLFinder_hpp
#define Beagle_Core_XMLFinder_hpp

#include <queue>
#include <string>
#include <vector>

#include "Beagle/Core/XMLIterator.hpp"


namespace Beagle
{
namespace XML
{

/*!
 *  \class ConstFinder Beagle/Core/XMLFinder.hpp "Beagle/Core/XMLFinder.hpp"
 *  \brief Finds nodes of a sub-tree with a path (as Beagle::XML::ConstFinder).
 *  \ingroup Core
 *
 *  Path syntax (a subset of XPath, without spaces):
 *  - Path ::= AbsolutePath | RelativePath
 *  - AbsolutePath ::= '/' RelativePath | '//' RelativePath
 *  - RelativePath ::= Step | RelativePath '/' Step | RelativePath '//' Step
 *  - Step ::= '..' | '*' | TagName
 *
 *  An absolute path starts at the finder's root node: "/Beagle/System" finds
 *  the System children of a root named Beagle. A relative path starts at the
 *  root's children: "System" finds the System children of the root. "//" goes
 *  through any number of levels: "/Beagle//Register" finds every Register
 *  under the root. find() returns the first match, findNext() the next ones.
 */
class ConstFinder
{
public:

	//! Construct a finder for the sub-tree rooted at \c inRoot.
	ConstFinder(const ConstIterator& inRoot) :
		mRoot(inRoot)
	{ }

	//! Return the first node that matches path \c inPath, or an invalid iterator.
	ConstIterator find(const std::string& inPath);
	//! Return the next node that matches the last path, or an invalid iterator.
	ConstIterator findNext();

private:

	ConstIterator             mRoot;    //!< Root of the searched sub-tree.
	std::vector<std::string>  mSteps;   //!< Steps of the search path.
	std::queue<ConstIterator> mMatches; //!< Matches not returned yet.

	void search(ConstIterator inPos, unsigned int inStep);
};

} // namespace XML
} // namespace Beagle


#endif // Beagle_Core_XMLFinder_hpp
