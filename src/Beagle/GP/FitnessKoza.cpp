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
 *  https://christiangagne.net
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle/GP/FitnessKoza.cpp
 *  \brief  Source code of class FitnessKoza.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

#include <cmath>
#include <cfloat>
#include <algorithm>

using namespace Beagle;


/*!
 *  \brief Constructs an invalid Koza fitness.
 *
 *  The normalized fitness is the default of Beagle::EC::FitnessSimple
 *  (-DBL_MAX); the other measures and the hits are 0.
 */
GP::FitnessKoza::FitnessKoza() :
	EC::FitnessSimple(),
	mAdjustedFitness(0.),
	mStandardizedFitness(0.),
	mRawFitness(0.),
	mHits(0)
{ }


/*!
 *  \brief Constructs a valid Koza fitness from its measures.
 *  \param inNormalizedFitness Normalized fitness, the value used by selection.
 *  \param inAdjustedFitness Adjusted fitness.
 *  \param inStandardizedFitness Standardized fitness.
 *  \param inRawFitness Raw fitness.
 *  \param inHits Number of hits.
 *
 *  Same as the default constructor followed by setFitness(), which replaces
 *  non-finite values.
 */
GP::FitnessKoza::FitnessKoza(float        inNormalizedFitness,
                             float        inAdjustedFitness,
                             float        inStandardizedFitness,
                             float        inRawFitness,
                             unsigned int inHits)
{
	Beagle_StackTraceBeginM();
	setFitness(inNormalizedFitness,
	           inAdjustedFitness,
	           inStandardizedFitness,
	           inRawFitness,
	           inHits);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Copies another Koza fitness into this one.
 *  \param inOriginal Fitness to copy; it must be a Beagle::GP::FitnessKoza.
 *  \param ioSystem Evolutionary system; not used.
 *
 *  Copies the five measures and the validity (before 4.0 the copy went through
 *  Beagle::EC::FitnessSimple and lost all but the normalized fitness).
 */
void GP::FitnessKoza::copy(const Beagle::Member& inOriginal, Beagle::System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	const GP::FitnessKoza& lOriginal = castObjectT<const GP::FitnessKoza&>(inOriginal);
	(*this) = lOriginal;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type name of the fitness, written in its XML `type` attribute.
 *  \return "GP-FitnessKoza".
 */
const std::string& GP::FitnessKoza::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("GP-FitnessKoza");
	return lType;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads a Koza fitness from its `Fitness` element.
 *  \param inIter The `Fitness` element.
 *  \throw Beagle::IOException If the element is not named `Fitness`, its `valid`
 *    attribute is not `yes`, `no` or absent, or, for a valid fitness, its `type`
 *    attribute is given and is not `GP-FitnessKoza` or a measure element has no
 *    text value.
 *
 *  With `valid="no"`, the fitness is made invalid and the measures are left as
 *  they were. Otherwise (`yes` or no attribute) the child elements `Normalized`,
 *  `Adjusted`, `Standardized`, `Raw` and `Hits` are read in any order; a missing
 *  one leaves its measure unchanged and unknown elements are ignored. The
 *  fitness is then valid (before 4.0 it stayed invalid). The normalized value is
 *  read as a double, without the rounding to float that setFitness() applies.
 */
void GP::FitnessKoza::read(Beagle::XML::ConstIterator inIter)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Fitness")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Fitness> expected!");
	}

	std::string lValid = inIter->getAttribute("valid");
	if(lValid.empty() || (lValid == "yes")) {

		// Check type of fitness read
		std::string lType = inIter->getAttribute("type");
		if((lType.empty() == false) && (lType != getType())) {
			std::ostringstream lOSS;
			lOSS << "type given '" << lType << "' mismatch type of the fitness '";
			lOSS << getType() << "'!";
			throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
		}

		// Read values of Koza's fitness
		for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
			if(lChild->getType() == Beagle::XML::eData) {
				if(lChild->getValue() == "Normalized") {
					Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild();
					if(!lChild2) throw Beagle_IOExceptionNodeM(*lChild, "no normalized fitness value present!");
					if(lChild2->getType() != Beagle::XML::eString)
						throw Beagle_IOExceptionNodeM(*lChild2, "no normalized fitness value present!");
					mValue = str2dbl(lChild2->getValue());
				} else if(lChild->getValue() == "Adjusted") {
					Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild();
					if(!lChild2) throw Beagle_IOExceptionNodeM(*lChild, "no adjusted fitness value present!");
					if(lChild2->getType() != Beagle::XML::eString)
						throw Beagle_IOExceptionNodeM(*lChild2, "no adjusted fitness value present!");
					mAdjustedFitness = str2dbl(lChild2->getValue());
				} else if(lChild->getValue() == "Standardized") {
					Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild();
					if(!lChild2) throw Beagle_IOExceptionNodeM(*lChild, "no standardized fitness value present!");
					if(lChild2->getType() != Beagle::XML::eString)
						throw Beagle_IOExceptionNodeM(*lChild2, "no standardized fitness value present!");
					mStandardizedFitness = str2dbl(lChild2->getValue());
				} else if(lChild->getValue() == "Raw") {
					Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild();
					if(!lChild2) throw Beagle_IOExceptionNodeM(*lChild, "no raw fitness value present!");
					if(lChild2->getType() != Beagle::XML::eString)
						throw Beagle_IOExceptionNodeM(*lChild2, "no raw fitness value present!");
					mRawFitness = str2dbl(lChild2->getValue());
				} else if(lChild->getValue() == "Hits") {
					Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild();
					if(!lChild2) throw Beagle_IOExceptionNodeM(*lChild, "no hits value present!");
					if(lChild2->getType() != Beagle::XML::eString)
						throw Beagle_IOExceptionNodeM(*lChild2, "no hits value present!");
					mHits = str2uint(lChild2->getValue());
				}
			}
		}
		setValid();

	} else if(lValid == "no") {
		setInvalid();
	} else {
		throw Beagle_IOExceptionNodeM(*inIter, "bad fitness validity value!");
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets the five measures and makes the fitness valid.
 *  \param inNormalizedFitness Normalized fitness, the value used by selection;
 *    -FLT_MAX if it is not finite.
 *  \param inAdjustedFitness Adjusted fitness; 0 if it is not finite.
 *  \param inStandardizedFitness Standardized fitness; 0 if it is not finite.
 *  \param inRawFitness Raw fitness; 0 if it is not finite.
 *  \param inHits Number of hits.
 *
 *  A NaN or infinite normalized fitness thus ranks the individual at the bottom,
 *  with the lowest finite float.
 */
void GP::FitnessKoza::setFitness(float        inNormalizedFitness,
                                 float        inAdjustedFitness,
                                 float        inStandardizedFitness,
                                 float        inRawFitness,
                                 unsigned int inHits)
{
	Beagle_StackTraceBeginM();
	if(isFinite(inNormalizedFitness))
		mValue = inNormalizedFitness;
	else
		mValue = -FLT_MAX;
	if(isFinite(inAdjustedFitness))
		mAdjustedFitness = inAdjustedFitness;
	else
		mAdjustedFitness = 0.;
	if(isFinite(inStandardizedFitness))
		mStandardizedFitness = inStandardizedFitness;
	else
		mStandardizedFitness = 0.;
	if(isFinite(inRawFitness))
		mRawFitness = inRawFitness;
	else
		mRawFitness = 0.;
	mHits = inHits;
	setValid();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the five measures as child elements of the open `Fitness` element.
 *  \param ioStreamer Streamer whose open element receives the measures.
 *  \param inIndent Whether the output is indented; not used (the measures are
 *    written unindented).
 *
 *  Writes `Normalized`, `Adjusted`, `Standardized` and `Raw`, each with
 *  `std::numeric_limits<double>::max_digits10` digits so that reading gives the
 *  same values, then `Hits`. Called by Beagle::Fitness::write() for a valid
 *  fitness only.
 */
void GP::FitnessKoza::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("Normalized", false);
	ioStreamer.insertStringContent(dbl2str(mValue, std::numeric_limits<double>::max_digits10));
	ioStreamer.closeTag();
	ioStreamer.openTag("Adjusted", false);
	ioStreamer.insertStringContent(dbl2str(mAdjustedFitness, std::numeric_limits<double>::max_digits10));
	ioStreamer.closeTag();
	ioStreamer.openTag("Standardized", false);
	ioStreamer.insertStringContent(dbl2str(mStandardizedFitness, std::numeric_limits<double>::max_digits10));
	ioStreamer.closeTag();
	ioStreamer.openTag("Raw", false);
	ioStreamer.insertStringContent(dbl2str(mRawFitness, std::numeric_limits<double>::max_digits10));
	ioStreamer.closeTag();
	ioStreamer.openTag("Hits", false);
	ioStreamer.insertStringContent(uint2str(mHits));
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
