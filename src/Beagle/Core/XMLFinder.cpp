/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2010 by Christian Gagne and Marc Parizeau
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
 *  \brief  Implementation of the class Beagle::XML::ConstFinder (search as in Beagle::XML::ConstFinder).
 */

#include "Beagle/Core/XMLFinder.hpp"

#include <stdexcept>

using namespace Beagle::XML;


/*!
 *  \brief Return the first node of the sub-tree that matches path \c inPath.
 *  \throw std::runtime_error If the path is invalid.
 */
ConstIterator ConstFinder::find(const std::string& inPath)
{
	mSteps.clear();
	mMatches = std::queue<ConstIterator>();
	// Split the path into steps: a leading name makes the path relative ("*"
	// first), a "//" adds an empty step (any number of levels).
	std::string::size_type lPos = 0;
	while(lPos < inPath.size()) {
		if(inPath[lPos] != '/') {
			if(!mSteps.empty()) throw std::runtime_error(std::string("ConstFinder::find() invalid search path: ") + inPath);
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
	return findNext();
}


/*!
 *  \brief Return the next node that matches the path of the last find().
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
				mMatches.push(inPos->getParent());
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
				mMatches.push(lPos);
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
			mMatches.push(inPos);
	}
}
