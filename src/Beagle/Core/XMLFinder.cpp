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
 *  \file   Beagle/Core/XMLFinder.cpp
 *  \brief  Implementation of the class Beagle::XML::ConstFinder.
 */

#include "Beagle/Core/XMLFinder.hpp"


using namespace Beagle::XML;


/*!
 *  \brief Finds all the nodes that match a path and returns the first one.
 *  \param inPath Path searched (see the class description for the syntax).
 *  \return Iterator on the first match, or an iterator that points to no node if
 *    nothing matches. The other matches are returned by findNext().
 *
 *  The matches of a previous path not yet returned are discarded. The path is
 *  split into steps, then search() collects every match at once, each node once.
 */
ConstIterator ConstFinder::find(const std::string& inPath)
{
	mSteps.clear();
	mMatches = std::queue<ConstIterator>();
	mFound.clear();
	// Split the path into steps: a leading name makes the path relative ("*"
	// first), a "//" adds an empty step (any number of levels).
	std::string::size_type lPos = 0;
	while(lPos < inPath.size()) {
		if(inPath[lPos] != '/') {
			// Only at the start of the path: a name after a '/' is consumed below.
			const std::string::size_type lEnd = inPath.find('/', lPos);
			mSteps.push_back("*");
			mSteps.push_back(inPath.substr(lPos, lEnd - lPos));
			if(lEnd == std::string::npos) break;
			lPos = lEnd;
			continue;
		}
		++lPos;  // skip the '/'
		if(lPos >= inPath.size()) break;
		if(inPath[lPos] == '/') {
			if(mSteps.empty() || (mSteps.back() != "")) mSteps.push_back("");
		} else {
			const std::string::size_type lEnd = inPath.find('/', lPos);
			mSteps.push_back(inPath.substr(lPos, lEnd - lPos));
			if(lEnd == std::string::npos) break;
			lPos = lEnd;
		}
	}
	search(mRoot, 0);
	mFound.clear();
	return findNext();
}


/*!
 *  \brief Returns the next match of the path given to the last find().
 *  \return Iterator on the next match, or an iterator that points to no node when
 *    all the matches have been returned.
 */
ConstIterator ConstFinder::findNext()
{
	ConstIterator lPos;
	if(!mMatches.empty()) {
		lPos = mMatches.front();
		mMatches.pop();
	}
	return lPos;
}


/*!
 *  \brief Queues a match, unless the node is already queued for the current path.
 *  \param inPos Node matched.
 */
void ConstFinder::addMatch(ConstIterator inPos)
{
	if(mFound.insert(&*inPos).second) mMatches.push(inPos);
}


/*!
 *  \brief Queues the matches of the steps from \p inStep on, starting at a node.
 *  \param inPos Node that step \p inStep is tried on; nothing happens if it
 *    points to no node.
 *  \param inStep Index of the step in mSteps.
 *
 *  See the Algorithm section of the class description.
 */
void ConstFinder::search(ConstIterator inPos, unsigned int inStep)
{
	if(!inPos || (inStep >= mSteps.size())) return;
	if(mSteps[inStep] == "..") {
		if(inPos != mRoot) {
			if(inStep + 1 < mSteps.size()) {
				if(mSteps[inStep + 1] == "..")
					search(inPos->getParent(), inStep + 1);
				else {
					for(ConstIterator lPos = inPos->getParent()->getFirstChild(); lPos; ++lPos)
						search(lPos, inStep + 1);
				}
			} else
				addMatch(inPos->getParent());
		}
	} else if(mSteps[inStep] == "") {
		std::queue<ConstIterator> lSearchQueue;
		lSearchQueue.push(inPos);
		while(!lSearchQueue.empty()) {
			ConstIterator lPos = lSearchQueue.front();
			lSearchQueue.pop();
			for(ConstIterator lChild = lPos->getFirstChild(); lChild; ++lChild) lSearchQueue.push(lChild);
			if(inStep + 1 < mSteps.size())
				search(lPos, inStep + 1);
			else
				addMatch(lPos);
		}
	} else if((mSteps[inStep] == "*") || (inPos->getValue() == mSteps[inStep])) {
		if(inStep + 1 < mSteps.size()) {
			if(mSteps[inStep + 1] == "..")
				search(inPos, inStep + 1);
			else {
				for(ConstIterator lPos = inPos->getFirstChild(); lPos; ++lPos)
					search(lPos, inStep + 1);
			}
		} else
			addMatch(inPos);
	}
}
