/*
 *  Artifical ant (ant)
 *  Copyright (C) 2006-2026 by Christian Gagne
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
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   ant/AntSimulator.cpp
 *  \brief  Implementation of class AntSimulator.
 *  \author Christian Gagne <cgagne@gmail.com>
 */

#include "AntSimulator.hpp"

#include <algorithm>

using namespace Beagle;


/*!
 *  \brief Constructs an empty simulator, named "AntSimulator".
 *  \param inMaxMoves Action budget; read() replaces it with the trail's
 *    `moves-max` attribute.
 *
 *  The grid is empty and the start is row 0, column 0, facing east, until a
 *  trail is read.
 */
AntSimulator::AntSimulator(unsigned int inMaxMoves) :
	Component("AntSimulator"),
	mMaxMoves(inMaxMoves),
	mNbPiecesAvail(0),
	mRowStart(0),
	mColStart(0),
	mDirectionStart(AntSimulator::eAntEast),
	mNbMovesAnt(0),
	mNbPiecesEaten(0),
	mRowAnt(0),
	mColAnt(0),
	mDirectionAnt(AntSimulator::eAntEast)
{ }


/*!
 *  \brief Moves the ant one cell forward, wrapping around the grid edges.
 *  \return True if the move was made, false if the action budget was already
 *    spent (nothing changes then).
 *  \throw Beagle::RunTimeException If the direction or the reached cell holds an
 *    unexpected character.
 *
 *  Counts one action. On the cell reached, an empty cell `.` becomes `x` and a
 *  food piece `#` becomes `@` and is counted as eaten; other cells are left as
 *  they are.
 */
bool AntSimulator::moveForward()
{
	if(mNbMovesAnt >= mMaxMoves) return false;
	++mNbMovesAnt;
	switch(mDirectionAnt) {
		case eAntNorth: {
			Beagle_AssertM(mExecTrail.size() > 0);
			if(mRowAnt == 0)
				mRowAnt = (mExecTrail.size() - 1);
			else
				--mRowAnt;
			break;
		}
		case eAntEast: {
			Beagle_AssertM(mExecTrail.size() > 0);
			Beagle_AssertM(mExecTrail.front().size() > 0);
			++mColAnt;
			if(mColAnt >= mExecTrail.front().size()) mColAnt = 0;
			break;
		}
		case eAntSouth: {
			Beagle_AssertM(mExecTrail.size() > 0);
			++mRowAnt;
			if(mRowAnt >= mExecTrail.size()) mRowAnt = 0;
			break;
		}
		case eAntWest: {
			Beagle_AssertM(mExecTrail.size() > 0);
			Beagle_AssertM(mExecTrail.front().size() > 0);
			if(mColAnt == 0)
				mColAnt = (mExecTrail.front().size() - 1);
			else
				--mColAnt;
			break;
		}
		default: {
			throw Beagle_RunTimeExceptionM("Invalid value of ant direction in ant simulator.");
		}
	}
	switch(mExecTrail[mRowAnt][mColAnt]) {
		case eStart:
		case ePassed:
		case eEatenPiece:
			break;
		case eEmpty: {
			mExecTrail[mRowAnt][mColAnt] = ePassed;
			break;
		}
		case eFoodPiece: {
			mExecTrail[mRowAnt][mColAnt] = eEatenPiece;
			++mNbPiecesEaten;
			break;
		}
		default: {
			throw Beagle_RunTimeExceptionM("Invalid case value in ant simulator.");
		}
	}
	return true;
}


/*!
 *  \brief Reads the simulator from an `<AntSimulator>` element.
 *  \param inIter Iterator on the element; it must not be empty.
 *  \throw Beagle::IOException If the tag is not `<AntSimulator>`, `rows` or
 *    `cols` is missing, a direction is not `north`, `east`, `south` or `west`,
 *    the text has no content, fewer than rows times cols characters or an
 *    unknown character, the `S` is not at the start cell, the pieces eaten
 *    in the text do not match a nonzero `eaten-ant`, or a non-empty trail has
 *    no `moves-max`.
 *
 *  The attributes and the text are described in the class description. The
 *  text is read character by character, ignoring white space, row after row;
 *  characters beyond rows times cols are ignored. Each character sets both
 *  grids:
 *  | Text | Original trail | Execution trail |
 *  |---|---|---|
 *  | `S` | `S` | `S` |
 *  | `.`, `#` | same | same |
 *  | `x` | `.` | `x` |
 *  | `@` | `#` | `@` (counted as eaten) |
 *  | `^`, `}`, `v`, `{` | `S` on the start cell, `.` elsewhere | `S` on the start cell, `x` elsewhere |
 *  write() covers the ant's cell with the ant, which hides whether the ant
 *  stands on a piece it ate. When `eaten-ant` is nonzero and the text shows
 *  exactly one eaten piece fewer, the ant's cell (if not the start) is taken to
 *  be that piece: `#` in the original trail and `@` in the execution trail.
 *  The other attributes are then the state of a run in progress; for a fresh
 *  trail they are absent and the ant is at the start.
 */
void AntSimulator::read(Beagle::XML::ConstIterator inIter)
{
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "AntSimulator"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <AntSimulator> expected!");

	std::string lNbRowsStr = inIter->getAttribute("rows");
	if(lNbRowsStr.empty()) {
		throw Beagle_IOExceptionNodeM(*inIter, "expected attribute 'rows'");
	} else {
		const unsigned int lNbRows = str2uint(lNbRowsStr);
		mOrigTrail.resize(lNbRows);
		mExecTrail.resize(lNbRows);
	}

	std::string lNbColsStr = inIter->getAttribute("cols");
	if(lNbColsStr.empty()) {
		throw Beagle_IOExceptionNodeM(*inIter, "expected attribute 'cols'");
	} else {
		const unsigned int lNbCols = str2uint(lNbColsStr);
		for(unsigned int i = 0; i < mOrigTrail.size(); ++i) {
			mOrigTrail[i].resize(lNbCols);
			mExecTrail[i].resize(lNbCols);
		}
	}

	std::string lRowStartStr = inIter->getAttribute("row-start");
	if(lRowStartStr.empty())
		mRowStart = 0;
	else
		mRowStart = str2uint(lRowStartStr);

	std::string lColStartStr = inIter->getAttribute("col-start");
	if(lColStartStr.empty())
		mColStart = 0;
	else
		mColStart = str2uint(lColStartStr);

	std::string lDirStartStr = inIter->getAttribute("dir-start");
	if(lDirStartStr.empty())
		mDirectionStart = eAntEast;
	else if(lDirStartStr == "north")
		mDirectionStart = eAntNorth;
	else if(lDirStartStr == "east")
		mDirectionStart = eAntEast;
	else if(lDirStartStr == "south")
		mDirectionStart = eAntSouth;
	else if(lDirStartStr == "west")
		mDirectionStart = eAntWest;
	else
		throw Beagle_IOExceptionNodeM(*inIter, "invalid value of attribute 'dir-start'");

	std::string lMaxMovesStr = inIter->getAttribute("moves-max");
	if(lMaxMovesStr.empty()) {
		// write() always gives the budget of a non-empty trail (since 4.0).
		if(!mOrigTrail.empty()) throw Beagle_IOExceptionNodeM(*inIter, "expected attribute 'moves-max'");
		mMaxMoves = 0;
	} else
		mMaxMoves = str2uint(lMaxMovesStr);

	std::string lMovesStr = inIter->getAttribute("moves-ant");
	if(lMovesStr.empty())
		mNbMovesAnt = 0;
	else
		mNbMovesAnt = str2uint(lMovesStr);

	std::string lEatenStr = inIter->getAttribute("eaten-ant");
	if(lEatenStr.empty())
		mNbPiecesEaten = 0;
	else
		mNbPiecesEaten = str2uint(lEatenStr);

	// write() omits row-ant and col-ant when they are 0. Once the ant has acted
	// (moves-ant present), an absent one is therefore 0; before, the ant is at
	// the start.
	const bool  lActed = (mNbMovesAnt != 0);
	std::string lRowAntStr = inIter->getAttribute("row-ant");
	if(lRowAntStr.empty())
		mRowAnt = lActed ? 0 : mRowStart;
	else
		mRowAnt = str2uint(lRowAntStr);

	std::string lColAntStr = inIter->getAttribute("col-ant");
	if(lColAntStr.empty())
		mColAnt = lActed ? 0 : mColStart;
	else
		mColAnt = str2uint(lColAntStr);

	std::string lDirAntStr = inIter->getAttribute("dir-ant");
	if(lDirAntStr.empty())
		mDirectionAnt = mDirectionStart;
	else if(lDirAntStr == "north")
		mDirectionAnt = eAntNorth;
	else if(lDirAntStr == "east")
		mDirectionAnt = eAntEast;
	else if(lDirAntStr == "south")
		mDirectionAnt = eAntSouth;
	else if(lDirAntStr == "west")
		mDirectionAnt = eAntWest;
	else
		throw Beagle_IOExceptionNodeM(*inIter, "invalid value of attribute 'dir-ant'");

	Beagle::XML::ConstIterator lChild = inIter->getFirstChild();
	if(!lChild || (lChild->getType() != Beagle::XML::eString))
		throw Beagle_IOExceptionNodeM(*inIter, "expected string content!");
	std::istringstream lISS(lChild->getValue());
	unsigned int       lNbEaten = 0;
	bool               lAntSeen = false;
	unsigned int       lRowAntSeen = 0;
	unsigned int       lColAntSeen = 0;
	for(unsigned int i = 0; i < mOrigTrail.size(); ++i) {
		for(unsigned int j = 0; j < mOrigTrail[i].size(); ++j) {
			char lBuffer = 0;
			lISS >> lBuffer;
			switch(lBuffer) {
				case eStart: {
					if((i != mRowStart) || (j != mColStart)) {
						std::ostringstream lOSS;
						lOSS << "start position given by trail ( " << i << "," << j;
						lOSS << ") and start position given by attributes (";
						lOSS << mRowStart << "," << mColStart << ") mismatch!";
						throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
					}
					mOrigTrail[i][j] = eStart;
					mExecTrail[i][j] = eStart;
					break;
				}
				case eEmpty:
				case eFoodPiece: {
					mOrigTrail[i][j] = lBuffer;
					mExecTrail[i][j] = lBuffer;
					break;
				}
				case ePassed: {
					mOrigTrail[i][j] = eEmpty;
					mExecTrail[i][j] = ePassed;
					break;
				}
				case eEatenPiece: {
					mOrigTrail[i][j] = eFoodPiece;
					mExecTrail[i][j] = eEatenPiece;
					++lNbEaten;
					break;
				}
				case eAntNorth:
				case eAntEast:
				case eAntSouth:
				case eAntWest: {
					// write() puts the ant over the cell it stands on: the start, a
					// passed cell or an eaten piece (resolved below with the count).
					const bool lStart = (i == mRowStart) && (j == mColStart);
					mOrigTrail[i][j] = lStart ? eStart : eEmpty;
					mExecTrail[i][j] = lStart ? eStart : ePassed;
					lAntSeen = true;
					lRowAntSeen = i;
					lColAntSeen = j;
					break;
				}
				case 0: {
					std::ostringstream lOSS;
					lOSS << "premature end of trail string reached at position (";
					lOSS << i << "," << j << "), expected some more characters!";
					throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
				}
				default: {
					std::ostringstream lOSS;
					lOSS << "invalid character \'" << lBuffer << "\' at position (";
					lOSS << i << "," << j << ") of the string trail description!";
					throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
				}
			}
		}
	}
	// The ant stands on the piece it ate last when one eaten piece is missing from
	// the string.
	if(lAntSeen && (mNbPiecesEaten != 0) && ((lNbEaten + 1) == mNbPiecesEaten) &&
	   (mOrigTrail[lRowAntSeen][lColAntSeen] == eEmpty)) {
		mOrigTrail[lRowAntSeen][lColAntSeen] = eFoodPiece;
		mExecTrail[lRowAntSeen][lColAntSeen] = eEatenPiece;
		++lNbEaten;
	}
	if((mNbPiecesEaten != 0) && (lNbEaten != mNbPiecesEaten)) {
		std::ostringstream lOSS;
		lOSS << "number of food pieces given by XML attribute (" << mNbPiecesEaten;
		lOSS << " mismatch number of food pieces computed from the string trail description (";
		lOSS << lNbEaten << ")!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	mNbPiecesAvail = 0;
	for(unsigned int i = 0; i < mOrigTrail.size(); ++i)
		mNbPiecesAvail += std::count(mOrigTrail[i].begin(), mOrigTrail[i].end(), char(eFoodPiece));
}


/*!
 *  \brief Reads the simulator from an `<AntSimulator>` element, as the System does for its components.
 *  \param inIter Iterator on the element.
 *  \param ioSystem System reading its components; not used.
 *
 *  Calls read().
 */
void AntSimulator::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	read(inIter);
}


/*!
 *  \brief Restores the original trail and puts the ant back at its start.
 *
 *  The execution trail becomes a copy of the original one, the action and food
 *  counters become 0, and the ant takes its start position and direction.
 *  Called by AntEvalOp::evaluate() before each individual.
 */
void AntSimulator::reset()
{
	mExecTrail = mOrigTrail;
	mNbMovesAnt = 0;
	mNbPiecesEaten = 0;
	mRowAnt = mRowStart;
	mColAnt = mColStart;
	mDirectionAnt = mDirectionStart;
}


/*!
 *  \brief Tells whether the cell ahead of the ant holds a food piece not yet eaten.
 *  \return True if the next cell in the ant's direction (wrapping around the
 *    grid) is `#` in the execution trail.
 *  \throw Beagle::RunTimeException If the ant's direction is invalid.
 *
 *  Sensing is not an action: it does not use the budget and works even when
 *  the budget is spent.
 */
bool AntSimulator::senseFood() const
{
	unsigned int lAheadRow = mRowAnt;
	unsigned int lAheadCol = mColAnt;
	switch(mDirectionAnt) {
		case eAntNorth: {
			Beagle_AssertM(mExecTrail.size() > 0);
			if(lAheadRow == 0)
				lAheadRow = (mExecTrail.size() - 1);
			else
				--lAheadRow;
			break;
		}
		case eAntEast: {
			Beagle_AssertM(mExecTrail.size() > 0);
			Beagle_AssertM(mExecTrail.front().size() > 0);
			++lAheadCol;
			if(lAheadCol >= mExecTrail.front().size()) lAheadCol = 0;
			break;
		}
		case eAntSouth: {
			Beagle_AssertM(mExecTrail.size() > 0);
			++lAheadRow;
			if(lAheadRow >= mExecTrail.size()) lAheadRow = 0;
			break;
		}
		case eAntWest: {
			Beagle_AssertM(mExecTrail.size() > 0);
			Beagle_AssertM(mExecTrail.front().size() > 0);
			if(lAheadCol == 0)
				lAheadCol = (mExecTrail.front().size() - 1);
			else
				--lAheadCol;
			break;
		}
		default: {
			throw Beagle_RunTimeExceptionM("Invalid value of ant direction in ant simulator.");
		}
	}
	return mExecTrail[lAheadRow][lAheadCol] == eFoodPiece;
}


/*!
 *  \brief Turns the ant 90 degrees counter-clockwise (north, west, south, east).
 *  \return True if the turn was made, false if the action budget was already
 *    spent (nothing changes then).
 *  \throw Beagle::RunTimeException If the ant's direction is invalid.
 *
 *  Counts one action.
 */
bool AntSimulator::turnLeft()
{
	if(mNbMovesAnt >= mMaxMoves) return false;
	++mNbMovesAnt;
	switch(mDirectionAnt) {
		case eAntNorth: {
			mDirectionAnt = eAntWest;
			break;
		}
		case eAntEast: {
			mDirectionAnt = eAntNorth;
			break;
		}
		case eAntSouth: {
			mDirectionAnt = eAntEast;
			break;
		}
		case eAntWest: {
			mDirectionAnt = eAntSouth;
			break;
		}
		default: {
			throw Beagle_RunTimeExceptionM("Invalid value of ant direction in ant simulator.");
		}
	}
	return true;
}


/*!
 *  \brief Turns the ant 90 degrees clockwise (north, east, south, west).
 *  \return True if the turn was made, false if the action budget was already
 *    spent (nothing changes then).
 *  \throw Beagle::RunTimeException If the ant's direction is invalid.
 *
 *  Counts one action.
 */
bool AntSimulator::turnRight()
{
	if(mNbMovesAnt >= mMaxMoves) return false;
	++mNbMovesAnt;
	switch(mDirectionAnt) {
		case eAntNorth: {
			mDirectionAnt = eAntEast;
			break;
		}
		case eAntEast: {
			mDirectionAnt = eAntSouth;
			break;
		}
		case eAntSouth: {
			mDirectionAnt = eAntWest;
			break;
		}
		case eAntWest: {
			mDirectionAnt = eAntNorth;
			break;
		}
		default: {
			throw Beagle_RunTimeExceptionM("Invalid value of ant direction in ant simulator.");
		}
	}
	return true;
}


/*!
 *  \brief Writes the simulator as an `<AntSimulator>` element.
 *  \param ioStreamer XML streamer to write into.
 *  \param inIndent Whether to indent the output.
 *  \throw Beagle::RunTimeException If the start or current direction is invalid.
 *
 *  Writes the attributes listed in the class description (omitting the zero
 *  ones from `moves-ant` to `col-ant`, and `moves-max` only for an empty
 *  simulator) and the execution trail as one string per row. Once the ant has made an action, its cell is written as its direction
 *  character, hiding what lies under it; read() recovers it.
 */
void AntSimulator::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	ioStreamer.openTag("AntSimulator", inIndent);
	ioStreamer.insertAttribute("rows", uint2str(mExecTrail.size()));
	if(mExecTrail.size() == 0)
		ioStreamer.insertAttribute("cols", "0");
	else
		ioStreamer.insertAttribute("cols", uint2str(mExecTrail.front().size()));
	ioStreamer.insertAttribute("row-start", uint2str(mRowStart));
	ioStreamer.insertAttribute("col-start", uint2str(mColStart));
	switch(mDirectionStart) {
		case eAntNorth: {
			ioStreamer.insertAttribute("dir-start", "north");
			break;
		}
		case eAntEast: {
			ioStreamer.insertAttribute("dir-start", "east");
			break;
		}
		case eAntSouth: {
			ioStreamer.insertAttribute("dir-start", "south");
			break;
		}
		case eAntWest: {
			ioStreamer.insertAttribute("dir-start", "west");
			break;
		}
		default: {
			throw Beagle_RunTimeExceptionM("Invalid value of start direction in ant simulator.");
		}
	}
	if((mMaxMoves != 0) || !mExecTrail.empty()) ioStreamer.insertAttribute("moves-max", uint2str(mMaxMoves));
	if(mNbMovesAnt != 0) ioStreamer.insertAttribute("moves-ant", uint2str(mNbMovesAnt));
	if(mNbPiecesEaten != 0) ioStreamer.insertAttribute("eaten-ant", uint2str(mNbPiecesEaten));
	if(mRowAnt != 0) ioStreamer.insertAttribute("row-ant", uint2str(mRowAnt));
	if(mColAnt != 0) ioStreamer.insertAttribute("col-ant", uint2str(mColAnt));
	switch(mDirectionAnt) {
		case eAntNorth: {
			ioStreamer.insertAttribute("dir-ant", "north");
			break;
		}
		case eAntEast: {
			ioStreamer.insertAttribute("dir-ant", "east");
			break;
		}
		case eAntSouth: {
			ioStreamer.insertAttribute("dir-ant", "south");
			break;
		}
		case eAntWest: {
			ioStreamer.insertAttribute("dir-ant", "west");
			break;
		}
		default: {
			throw Beagle_RunTimeExceptionM("Invalid value of ant direction in ant simulator.");
		}
	}
	for(unsigned int i = 0; i < mExecTrail.size(); ++i) {
		std::ostringstream lOSS;
		for(unsigned int j = 0; j < mExecTrail[i].size(); ++j) {
			if((mNbMovesAnt > 0) && (i == mRowAnt) && (j == mColAnt)) {
				lOSS << mDirectionAnt;
			} else
				lOSS << mExecTrail[i][j];
		}
		ioStreamer.insertStringContent(lOSS.str());
	}
	ioStreamer.closeTag();
}
