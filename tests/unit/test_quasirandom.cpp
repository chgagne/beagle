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

// Characterization test: the scrambled Halton sequences of Beagle::QuasiRandom
// for a fixed seed, as produced by PACC::QRandSequencer before it was ported
// into Beagle (Phase 4). Recorded from the PACC 1.4.1 code (2026-12-12).

#include "doctest.h"

#include <cmath>
#include <string>
#include <vector>

#include "Beagle/Core.hpp"

namespace
{

// Relative comparison for the values that go through log, cos and sin, where
// floating-point contraction may differ between compilers.
bool isNear(double inA, double inB)
{
	return std::fabs(inA - inB) <= 1e-14 * std::fabs(inB);
}

}

TEST_CASE("QuasiRandom: dimension 3, seed 1, scrambling and uniform vectors")
{
	Beagle::Randomizer  lRand(1);
	Beagle::QuasiRandom lQR;
	lQR.reset(3, lRand);
	CHECK(lQR.getDimensionality() == 3);
	// Bases and permutations drawn from the randomizer, then the count (0).
	CHECK(lQR.getState() == "3,7,6,3,2,4,1,5,3,1,2,2,1,5,4,3,1,2,0");
	// The scrambling consumed exactly the same draws as before.
	CHECK(lRand.getInteger() == 1704103302UL);

	const double lExpected[10][3] = {
		{0.8571428571428571, 0.33333333333333331, 0.5},
		{0.42857142857142855, 0.66666666666666663, 0.25},
		{0.2857142857142857, 0.1111111111111111, 0.75},
		{0.5714285714285714, 0.44444444444444442, 0.125},
		{0.14285714285714285, 0.77777777777777779, 0.625},
		{0.7142857142857143, 0.22222222222222221, 0.375},
		{0.12244897959183673, 0.55555555555555558, 0.875},
		{0.97959183673469385, 0.88888888888888884, 0.0625},
		{0.55102040816326525, 0.037037037037037035, 0.5625},
		{0.40816326530612246, 0.37037037037037035, 0.3125}};
	for(unsigned int i = 0; i < 10; ++i) {
		CAPTURE(i);
		Eigen::VectorXd lV;
		lQR.getUniformVector(lV);
		REQUIRE(lV.size() == 3);
		for(unsigned int j = 0; j < 3; ++j) CHECK(lV[j] == lExpected[i][j]);
	}
}

TEST_CASE("QuasiRandom: dimension 3, seed 1, Gaussian vectors")
{
	Beagle::Randomizer  lRand(1);
	Beagle::QuasiRandom lQR;
	lQR.reset(3, lRand);

	const double lExpected[10][3] = {
		{-0.44129877570958176, -1.4740405640870464, 1.6034144382668978},
		{0.46891314020442731, 0.62985965599699789, -0.12075249837025968},
		{-1.8910062424338032, 0.22102693034553506, -0.64940786870804434},
		{0.14079385176215659, -0.32639683599728564, -1.0642613246634143},
		{-0.13015940248101332, 2.2347506357370741, 2.2808390431051424},
		{-0.96926991223375436, -0.63749884997795991, 0.13502133178903636},
		{0.82493899941831461, -0.41429993707519425, -0.78467162486649678},
		{1.2647023919293192, 0.63515741377801982, 0.051029935718019441},
		{-0.56450623154578206, 0.37128158923913845, -1.6210277750153419},
		{-0.10050565447535967, -1.7256154450059236, 0.51081845420021188}};
	// The recorded Gaussian vectors follow 10 uniform vectors of the same sequence.
	for(unsigned int i = 0; i < 10; ++i) {
		Eigen::VectorXd lV;
		lQR.getUniformVector(lV);
	}
	for(unsigned int i = 0; i < 10; ++i) {
		CAPTURE(i);
		Eigen::VectorXd lV;
		lQR.getGaussianVector(lV);
		REQUIRE(lV.size() == 3);
		for(unsigned int j = 0; j < 3; ++j) {
			CAPTURE(j);
			CHECK(isNear(lV[j], lExpected[i][j]));
		}
	}
}

TEST_CASE("QuasiRandom: dimension 3, seed 1, integer sequences in [-50,50]")
{
	Beagle::Randomizer  lRand(1);
	Beagle::QuasiRandom lQR;
	lQR.reset(3, lRand);
	for(unsigned int i = 0; i < 20; ++i) {
		Eigen::VectorXd lV;
		lQR.getUniformVector(lV);
	}

	const long lExpected[10][3] = {
		{-46, -32, 15},
		{39, 1, -10},
		{-4, 35, 40},
		{-18, -21, -41},
		{11, 12, 9},
		{-32, 46, -16},
		{25, -49, 34},
		{-42, -16, -29},
		{43, 17, 21},
		{1, -38, -4}};
	for(unsigned int i = 0; i < 10; ++i) {
		CAPTURE(i);
		std::vector<long> lS;
		lQR.getIntegerSequence(lS, -50, 50);
		REQUIRE(lS.size() == 3);
		for(unsigned int j = 0; j < 3; ++j) CHECK(lS[j] == lExpected[i][j]);
	}
}

TEST_CASE("QuasiRandom: setState restores the position in the sequence")
{
	Beagle::Randomizer  lRand(1);
	Beagle::QuasiRandom lFirst;
	lFirst.reset(3, lRand);
	for(unsigned int i = 0; i < 7; ++i) {
		Eigen::VectorXd lV;
		lFirst.getUniformVector(lV);
	}
	CHECK(lFirst.getState().substr(lFirst.getState().rfind(',') + 1) == "7");

	Beagle::QuasiRandom lSecond;
	lSecond.setState(lFirst.getState());
	Eigen::VectorXd lA, lB;
	lFirst.getUniformVector(lA);
	lSecond.getUniformVector(lB);
	REQUIRE(lA.size() == 3);
	REQUIRE(lB.size() == 3);
	for(unsigned int j = 0; j < 3; ++j) CHECK(lA[j] == lB[j]);
}

// Golden property for the Eigen switch: the covariance square root S computed by
// QuasiRandom::computeSqRootCovar satisfies S S^T = C (1e-12), whatever the
// order and signs of the eigenvectors underneath.
TEST_CASE("QuasiRandom::computeSqRootCovar: S·Sᵀ = C for a 3x3 SPD matrix, to 1e-12")
{
	const double    lC[3][3] = {{4.0, 1.0, 0.5},
	                            {1.0, 3.0, 0.25},
	                            {0.5, 0.25, 2.0}};
	Eigen::MatrixXd lCovar(3, 3);
	for(unsigned int i = 0; i < 3; ++i)
		for(unsigned int j = 0; j < 3; ++j) lCovar(i, j) = lC[i][j];
	Eigen::MatrixXd lSqRoot;
	Beagle::QuasiRandom::computeSqRootCovar(lSqRoot, lCovar);
	REQUIRE(lSqRoot.rows() == 3);
	REQUIRE(lSqRoot.cols() == 3);
	for(unsigned int i = 0; i < 3; ++i) {
		for(unsigned int j = 0; j < 3; ++j) {
			double lSST = 0.0;
			for(unsigned int k = 0; k < 3; ++k) lSST += lSqRoot(i, k) * lSqRoot(j, k);
			CAPTURE(i);
			CAPTURE(j);
			CHECK(std::fabs(lSST - lC[i][j]) < 1e-12);
		}
	}
}

// Phase 10 PR D round 2: setState() did not validate its text, so that a short
// permutation or a malformed number left zeros in the permutations, a base of
// 0 wrote past an empty vector and a base of 1 never ended.
TEST_CASE("QuasiRandom::setState refuses a malformed state and keeps the generator")
{
	Beagle::Randomizer  lRand(1);
	Beagle::QuasiRandom lQR;
	lQR.reset(3, lRand);
	const std::string lState = lQR.getState();
	for(const char* lBad : {"3,7,6,3,2,4,1,5,3,1,2,2,1,5,4,3,1,2", "3,7,6,3,2,4,1,5,3,1,2,2,1,5,4,3,1,2,0,9",
	                        "3,7,6,3,2,4,1,5,3,1,2,2,1,5,4,3,1,x,0", "3,7,6,3,2,4,1,5,3,1,2,2,1,5,4,3,1,1,0",
	                        "3,7,6,3,2,4,1,9,3,1,2,2,1,5,4,3,1,2,0", "2,3", "-1"}) {
		INFO(lBad);
		CHECK_THROWS_AS(lQR.setState(lBad), Beagle::RunTimeException);
		CHECK(lQR.getState() == lState);
	}
	lQR.setState(lState);
	CHECK(lQR.getState() == lState);
}

TEST_CASE("QuasiRandom::setState refuses a base of 0 or 1")
{
	Beagle::QuasiRandom lQR;
	CHECK_THROWS_AS(lQR.setState("1,0,3,1,2,0"), Beagle::RunTimeException);
	CHECK_THROWS_AS(lQR.setState("1,1,3,1,2,0"), Beagle::RunTimeException);
}
