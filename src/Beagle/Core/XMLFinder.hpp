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
 *
 *  Declares Beagle::XML::ConstFinder, which finds the nodes of a parsed XML
 *  tree that match a path.
 */

#ifndef Beagle_Core_XMLFinder_hpp
#define Beagle_Core_XMLFinder_hpp

#include <queue>
#include <set>
#include <string>
#include <vector>

#include "Beagle/Core/XMLIterator.hpp"


namespace Beagle
{
namespace XML
{

/*!
 *  \class ConstFinder Beagle/Core/XMLFinder.hpp "Beagle/Core/XMLFinder.hpp"
 *  \brief Finds the nodes of a sub-tree that match a path, a small subset of XPath.
 *  \ingroup Core
 *
 *  A finder is built on the root node of the sub-tree searched. find() takes a
 *  path, collects every match and returns the first one; findNext() returns the
 *  following ones, then an iterator that points to no node. Configuration and
 *  milestone readers use it to reach the elements they read, for example
 *  \code
 *  Beagle::XML::ConstFinder   lFinder(lDocument.getFirstDataTag());
 *  Beagle::XML::ConstIterator lPos = lFinder.find("/Beagle/Vivarium");
 *  while(lPos) { ...; lPos = lFinder.findNext(); }
 *  \endcode
 *
 *  \par Path syntax
 *  - Path ::= AbsolutePath | RelativePath
 *  - AbsolutePath ::= '/' Steps
 *  - RelativePath ::= Name | Name '/' Steps | Name '//' Steps
 *  - Steps ::= Step | Steps '/' Step | Steps '//' Step
 *  - Step ::= '..' | '*' | Name
 *
 *  A path has no spaces, and a '//' may also start an absolute path.
 *  | Step | Matches |
 *  |---|---|
 *  | Name | a node whose getValue() is Name |
 *  | `*` | any node |
 *  | `..` | the parent of the node matched by the previous step |
 *  | `//` (between two steps) | any number of levels, zero included |
 *
 *  An absolute path starts at the finder's root node itself: "/Beagle/System"
 *  matches the `System` children of the root if the root is named `Beagle`. A
 *  relative path starts at the root's children: "System" matches the `System`
 *  children of the root, whatever the root's name. "/Beagle//Register" matches
 *  every `Register` at any depth below a root named `Beagle`, and
 *  "//Register" every `Register` of the sub-tree, the root included.
 *
 *  \par Algorithm
 *  find() splits the path into steps: a relative path gets a leading `*` step
 *  (the root, whatever its name), and each '//' becomes an empty step. search()
 *  then walks the tree from the root, depth first, with the index of the step
 *  to match:
 *  - a Name or `*` step that matches the node passes the next step to each child
 *    of the node (or to the node itself when the next step is `..`); at the
 *    last step, the node is a match;
 *  - a `..` step goes to the parent of the node, except at the finder's root,
 *    where it matches nothing;
 *  - an empty step (from '//') visits the node and all its descendants,
 *    breadth first, and tries the next step on each of them.
 *
 *  Matches are queued in the order they are found. Some points to know:
 *  - Name and `*` steps compare node values whatever the node type, so `*`
 *    also matches text and comment nodes, and a text node whose content equals
 *    Name matches Name.
 *  - A node reachable along several routes (nested elements of the same name
 *    with two '//' in a path) is returned once, at its first match.
 *  - The empty path and "/" match nothing.
 *
 *  \sa Beagle::XML::Document, Beagle::XML::ConstIterator
 */
class ConstFinder
{
public:

	/*!
	 *  \brief Constructs a finder on a sub-tree.
	 *  \param inRoot Iterator on the root node of the sub-tree searched; it must stay
	 *    valid while the finder is used.
	 */
	ConstFinder(const ConstIterator& inRoot) :
		mRoot(inRoot)
	{ }

	ConstIterator find(const std::string& inPath);
	ConstIterator findNext();

private:

	ConstIterator             mRoot;    //!< Root of the searched sub-tree.
	std::vector<std::string>  mSteps;   //!< Steps of the last path; "" stands for '//'.
	std::queue<ConstIterator> mMatches; //!< Matches of the last path not returned yet, in the order found.
	std::set<const Node*>     mFound;   //!< Nodes queued by the search in progress, so that each is queued once.

	void addMatch(ConstIterator inPos);
	void search(ConstIterator inPos, unsigned int inStep);
};

} // namespace XML
} // namespace Beagle


#endif // Beagle_Core_XMLFinder_hpp
