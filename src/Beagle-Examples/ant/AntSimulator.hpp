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
 *  \file   ant/AntSimulator.hpp
 *  \brief  Definition of the class AntSimulator.
 *  \author Christian Gagne <cgagne@gmail.com>
 *
 *  Declares AntSimulator, the grid world on which the artificial ant programs act.
 */

#ifndef AntSimulator_hpp
#define AntSimulator_hpp

#include "Beagle/EC.hpp"

#include <vector>


/*!
 *  \class AntSimulator AntSimulator.hpp "AntSimulator.hpp"
 *  \brief Toroidal grid with food pieces and an ant, acted on by the GP primitives.
 *  \ingroup Ant
 *
 *  AntSimulator plays two roles. It is a Beagle::Component, added to the System
 *  by the main routine under the name "AntSimulator": the System reads it from
 *  a `<System>` element and writes it into milestones. It is also the
 *  Beagle::GP::Datum handed to the tree by AntEvalOp::evaluate(): the
 *  primitives cast the datum back to AntSimulator and call moveForward(),
 *  turnLeft(), turnRight() and senseFood() on it. A datum is normally the value a
 *  primitive returns; here no value is returned, and the tree communicates only
 *  through the simulator's state.
 *
 *  \par Data layout
 *  The grid is a vector of rows, each a vector of characters, indexed
 *  `[row][column]`; row 0 is the top line of the trail text and north is
 *  towards row 0. Each cell holds one State character. Two grids are kept:
 *  - the **original trail** (mOrigTrail): start cell `S`, empty cells `.` and
 *    food pieces `#`, as read; reset() copies it into the execution trail;
 *  - the **execution trail** (mExecTrail): the same grid as the ant changes it,
 *    with `x` for an empty cell it walked on and `@` for a piece it ate.
 *
 *  The ant itself is not stored in the grid: its position (mRowAnt, mColAnt)
 *  and direction (mDirectionAnt, one of the four direction characters) are
 *  members, as are its start values. The grid wraps around: moving east from
 *  the last column leads to column 0, moving north from row 0 to the last row.
 *  For example, the Santa Fe trail starts with
 *  \verbatim
 *    S###....       row 0: start at column 0, facing east
 *    ...#....       row 1
 *  \endverbatim
 *  and after the actions `M M M R M` the execution trail starts with
 *  \verbatim
 *    S@@@....       row 0: the three pieces east of the start are eaten
 *    ...@....       row 1: after turning south, the piece below is eaten
 *  \endverbatim
 *  with the ant at row 1, column 3, facing south, 4 pieces eaten and 5 actions
 *  used. write() would show that cell as `v`, the ant's direction character.
 *
 *  \par Action budget
 *  moveForward(), turnLeft() and turnRight() each count one action and do
 *  nothing once the number of actions done reaches getMaxMoves(); senseFood()
 *  is free. The primitives also check the budget before acting, so that a tree
 *  stops quickly once it is spent.
 *
 *  \par XML
 *  read() and write() use one element whose text holds one line of characters
 *  per row, the execution trail, with the ant shown by its direction character
 *  (`^`, `}`, `v`, `{`) once it has made at least one action:
 *  \code{.xml}
 *  <AntSimulator rows="32" cols="32" row-start="0" col-start="0" dir-start="east" moves-max="600">
 *    S###............................
 *    ...#............................
 *    ...
 *  </AntSimulator>
 *  \endcode
 *  | Attribute | Required | Meaning (value when absent) |
 *  |---|---|---|
 *  | `rows`, `cols` | yes | Grid size. |
 *  | `row-start`, `col-start` | no | Start cell (0, 0); the `S` of the text must be there. |
 *  | `dir-start` | no | Start direction: `north`, `east`, `south` or `west` (`east`). |
 *  | `moves-max` | yes, unless rows or cols is 0 | Action budget (0: the ant cannot act at all). |
 *  | `moves-ant`, `eaten-ant` | no | Actions done and pieces eaten so far (0). |
 *  | `row-ant`, `col-ant`, `dir-ant` | no | Current position and direction (the start values when `moves-ant` is absent, 0 otherwise). |
 *  The attributes after `moves-max` describe a run in progress; write() emits
 *  them so that a milestone restores the simulator as it was. It omits
 *  `moves-ant`, `eaten-ant`, `row-ant` and `col-ant` when they are 0, and
 *  always writes `moves-max` (except for an empty simulator) and `dir-ant`.
 *  Since 4.0 read() requires `moves-max` (a trail without it gave the ant no
 *  budget at all), and an absent `row-ant` or `col-ant` of an ant that has
 *  acted is 0, as written (it was taken as the start value, which differs when
 *  the start is not on row 0 or column 0). Before 4.0 getNumberColumns() and
 *  getNumberRows() were swapped and getPiecesAvailable() always returned 0.
 *
 *  \sa AntEvalOp, IfFoodAhead, Move, TurnLeft, TurnRight
 */
class AntSimulator : public Beagle::Component
{

public:

	//! AntSimulator allocator type.
	typedef Beagle::AllocatorT<AntSimulator, Beagle::Component::Alloc> Alloc;
	//! AntSimulator handle type.
	typedef Beagle::PointerT<AntSimulator, Beagle::Component::Handle> Handle;
	//! AntSimulator bag type.
	typedef Beagle::ContainerT<AntSimulator, Beagle::Component::Bag> Bag;

	//! Characters of the trail cells and of the ant's direction; the value is the character used in the XML text.
	enum State
	{
		eStart = 'S',      //!< Start cell of the ant.
		eEmpty = '.',      //!< Empty cell not visited.
		ePassed = 'x',     //!< Empty cell the ant has walked on (execution trail only).
		eFoodPiece = '#',  //!< Food piece not eaten.
		eEatenPiece = '@', //!< Food piece the ant has eaten (execution trail only).
		eAntNorth = '^',   //!< Ant facing north (towards row 0).
		eAntEast = '}',    //!< Ant facing east (towards higher columns).
		eAntSouth = 'v',   //!< Ant facing south (towards higher rows).
		eAntWest = '{'     //!< Ant facing west (towards column 0).
	};

	explicit AntSimulator(unsigned int inMaxMoves = 400);

	bool         moveForward();
	virtual void read(Beagle::XML::ConstIterator inIter);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	void         reset();
	bool         senseFood() const;
	bool         turnLeft();
	bool         turnRight();
	virtual void write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	/*!
	 *  \brief Returns the number of columns of the trail.
	 *  \return Length of the first row of the original trail; 0 before a trail is read.
	 */
	inline unsigned int getNumberColumns() const
	{
		return mOrigTrail.empty() ? 0 : mOrigTrail.front().size();
	}

	/*!
	 *  \brief Returns the number of rows of the trail.
	 *  \return Number of rows of the original trail; 0 before a trail is read.
	 *
	 *  AntEvalOp::init() uses a nonzero value to know that a trail is loaded.
	 */
	inline unsigned int getNumberRows() const
	{
		return mOrigTrail.size();
	}

	/*!
	 *  \brief Returns the current column of the ant.
	 *  \return Column of the ant, in [0, number of columns - 1].
	 */
	inline unsigned int getColumnAnt() const
	{
		return mColAnt;
	}

	/*!
	 *  \brief Returns the current row of the ant.
	 *  \return Row of the ant, in [0, number of rows - 1].
	 */
	inline unsigned int getRowAnt() const
	{
		return mRowAnt;
	}

	/*!
	 *  \brief Returns the current direction of the ant, one of eAntNorth, eAntEast, eAntSouth, eAntWest.
	 *  \return Direction character: eAntNorth, eAntEast, eAntSouth or eAntWest.
	 */
	inline char getDirectionAnt() const
	{
		return mDirectionAnt;
	}

	/*!
	 *  \brief Returns the start column of the ant.
	 *  \return Start column, set by read() (`col-start`, 0 by default).
	 */
	inline unsigned int getColumnStart() const
	{
		return mColStart;
	}

	/*!
	 *  \brief Returns the start row of the ant.
	 *  \return Start row, set by read() (`row-start`, 0 by default).
	 */
	inline unsigned int getRowStart() const
	{
		return mRowStart;
	}

	/*!
	 *  \brief Returns the start direction of the ant, one of eAntNorth, eAntEast, eAntSouth, eAntWest.
	 *  \return Direction character: eAntNorth, eAntEast, eAntSouth or eAntWest.
	 */
	inline char getDirectionStart() const
	{
		return mDirectionStart;
	}

	/*!
	 *  \brief Returns the number of actions (moves and turns) done since the last reset().
	 *  \return Number of moves and turns counted; sensing is not counted.
	 */
	inline unsigned int getMovesDone() const
	{
		return mNbMovesAnt;
	}

	/*!
	 *  \brief Returns the action budget.
	 *  \return Maximum number of actions (moves and turns); with 0, no action is
	 *    allowed.
	 */
	inline unsigned int getMaxMoves() const
	{
		return mMaxMoves;
	}

	/*!
	 *  \brief Returns the number of food pieces eaten since the last reset().
	 *  \return Number of food pieces eaten.
	 */
	inline unsigned int getPiecesEaten() const
	{
		return mNbPiecesEaten;
	}

	/*!
	 *  \brief Returns the number of food pieces of the trail.
	 *  \return Number of food pieces of the original trail, counted by read(); 0
	 *    before a trail is read.
	 */
	inline unsigned int getPiecesAvailable() const
	{
		return mNbPiecesAvail;
	}

	/*!
	 *  \brief Returns a cell of the execution trail.
	 *  \param inRow Row of the cell.
	 *  \param inCol Column of the cell.
	 *  \return State character of the cell (`S`, `.`, `x`, `#` or `@`); the ant
	 *    is not part of the grid.
	 *  \pre The cell is inside the grid (asserted in Debug builds).
	 */
	inline char getStateExecutionTrail(unsigned int inRow, unsigned int inCol) const
	{
		Beagle_AssertM(inRow < mExecTrail.size());
		Beagle_AssertM(inCol < mExecTrail[inRow].size());
		return mExecTrail[inRow][inCol];
	}

	/*!
	 *  \brief Returns a cell of the original trail, as it was before the ant acted.
	 *  \param inRow Row of the cell.
	 *  \param inCol Column of the cell.
	 *  \return State character of the cell (`S`, `.` or `#`).
	 *  \pre The cell is inside the grid (asserted in Debug builds).
	 */
	inline char getStateOriginalTrail(unsigned int inRow, unsigned int inCol) const
	{
		Beagle_AssertM(inRow < mOrigTrail.size());
		Beagle_AssertM(inCol < mOrigTrail[inRow].size());
		return mOrigTrail[inRow][inCol];
	}

	/*!
	 *  \brief Changes the action budget.
	 *  \param inMaxMoves New maximum number of actions; with 0, no action is allowed.
	 *
	 *  Reading a trail replaces it with the `moves-max` attribute.
	 */
	inline void setMaxMoves(unsigned int inMaxMoves)
	{
		mMaxMoves = inMaxMoves;
	}

protected:

	std::vector<std::vector<char>> mOrigTrail; //!< Original trail, indexed [row][column]; `S`, `.` and `#` only.
	unsigned int                   mMaxMoves;       //!< Action budget (moves and turns).
	unsigned int                   mNbPiecesAvail;  //!< Number of food pieces of the original trail (set by read()).
	unsigned int                   mRowStart;       //!< Start row of the ant.
	unsigned int                   mColStart;       //!< Start column of the ant.
	unsigned int                   mDirectionStart; //!< Start direction of the ant, a State direction character.

	std::vector<std::vector<char>> mExecTrail; //!< Execution trail, the original one as changed by the ant (`x`, `@`).
	unsigned int                   mNbMovesAnt;     //!< Actions done since the last reset().
	unsigned int                   mNbPiecesEaten;  //!< Food pieces eaten since the last reset().
	unsigned int                   mRowAnt;         //!< Current row of the ant.
	unsigned int                   mColAnt;         //!< Current column of the ant.
	char                           mDirectionAnt;   //!< Current direction of the ant, a State direction character.
};


#endif // AntSimulator_hpp
