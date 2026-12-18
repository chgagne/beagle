/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2026 by Christian Gagne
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

// The ipd example's game (src/Beagle-Examples/ipd/IPDEvalOp.cpp): the payoffs are
// the standard prisoner's dilemma ones, T=5 (defect against a cooperator), R=3
// (both cooperate), P=1 (both defect), S=0 (cooperate against a defector), and the
// strategy bits are: bit 0 the first move, bit 1 the move after the other
// cooperated, bit 2 the move after the other defected (1 = cooperate).

#include "doctest.h"

#include "Beagle/BitStr.hpp"
#include "IPDEvalOp.hpp"

#include <string>

namespace
{

// Gives access to the protected IPDEvalOp::playIPD.
class IPDGame : public IPDEvalOp
{
public:
	IPDGame() :
		IPDEvalOp(0)
	{ }
	void play(const std::string& inStrategy1, const std::string& inStrategy2,
	          unsigned int& outScore1, unsigned int& outScore2) const
	{
		Beagle::Individual::Handle lInd1 = makePlayer(inStrategy1);
		Beagle::Individual::Handle lInd2 = makePlayer(inStrategy2);
		playIPD(*lInd1, *lInd2, outScore1, outScore2);
	}

private:
	// Strategy given as "b0b1b2", for example "110" for tit for tat.
	static Beagle::Individual::Handle makePlayer(const std::string& inStrategy)
	{
		Beagle::BitStr::BitString::Handle lBS = new Beagle::BitStr::BitString(3);
		for(unsigned int i = 0; i < 3; ++i)
			(*lBS)[i] = (inStrategy[i] == '1');
		Beagle::Individual::Handle lInd = new Beagle::Individual;
		lInd->push_back(lBS);
		return lInd;
	}
};

unsigned int score(const std::string& inStrategy1, const std::string& inStrategy2, bool inFirst = true)
{
	IPDGame      lGame;
	unsigned int lScore1 = 0, lScore2 = 0;
	lGame.play(inStrategy1, inStrategy2, lScore1, lScore2);
	return inFirst ? lScore1 : lScore2;
}

} // namespace

TEST_CASE("ipd: one-move payoffs are T=5, R=3, P=1, S=0 over the 8 turns")
{
	// Always cooperate (111) and always defect (000).
	CHECK(score("111", "111") == 8 * 3);        // R every turn
	CHECK(score("000", "000") == 8 * 1);        // P every turn
	CHECK(score("000", "111") == 8 * 5);        // T every turn
	CHECK(score("000", "111", false) == 8 * 0); // S every turn
	CHECK(score("111", "000") == 8 * 0);
	CHECK(score("111", "000", false) == 8 * 5);
}

TEST_CASE("ipd: bit 1 answers a cooperation, bit 2 answers a defection")
{
	// Tit for tat (110) against always defect: S, then P for 7 turns.
	CHECK(score("110", "000") == 0 + 7 * 1);
	CHECK(score("110", "000", false) == 5 + 7 * 1);
	// Tit for tat against itself cooperates throughout.
	CHECK(score("110", "110") == 8 * 3);
	// Suspicious tit for tat (010) against tit for tat (110): they alternate,
	// T S T S ... for the first player.
	CHECK(score("010", "110") == 4 * 5 + 4 * 0);
	CHECK(score("010", "110", false) == 4 * 0 + 4 * 5);
	// "011" defects at first, then always cooperates: T, then R against 111.
	CHECK(score("011", "111") == 5 + 7 * 3);
	// "100" cooperates at first, then always defects: against always cooperate,
	// R then T for 7 turns.
	CHECK(score("100", "111") == 3 + 7 * 5);
}
