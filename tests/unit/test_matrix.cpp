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

// Characterization tests for Beagle::Matrix (an Eigen::MatrixXd underneath since
// 4.0; PACC::Matrix before): products and transposes against hand-computed
// values, and the symmetric eigen decomposition checked by its mathematical
// properties only (eigenvalues, and A v = lambda v per column), so that a
// different solver with other vector signs or column order still passes.

#include "doctest.h"

#include "Beagle/Core.hpp"

#include <Eigen/Eigenvalues>

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <cmath>
#include <vector>

namespace
{

Beagle::Matrix makeMatrix(const double (&inValues)[9])
{
	Beagle::Matrix lMatrix(3, 3);
	for(unsigned int i = 0; i < 3; ++i) {
		for(unsigned int j = 0; j < 3; ++j) lMatrix.eigen()(i, j) = inValues[3 * i + j];
	}
	return lMatrix;
}

} // namespace

TEST_CASE("Beagle::Matrix 3x3 multiply and transpose match hand-computed values")
{
	const double         lA[9] = {1, 2, 3,
	                              4, 5, 6,
	                              7, 8, 10};
	const double         lB[9] = {2, 0, 1,
	                              1, 3, 0,
	                              0, 1, 4};
	const Beagle::Matrix lMatA = makeMatrix(lA);
	const Beagle::Matrix lMatB = makeMatrix(lB);

	const double          lAB[9] = {4, 9, 13,
	                                13, 21, 28,
	                                22, 34, 47};
	const Eigen::MatrixXd lProduct = lMatA.eigen() * lMatB.eigen();
	REQUIRE(lProduct.rows() == 3);
	REQUIRE(lProduct.cols() == 3);
	for(unsigned int i = 0; i < 3; ++i) {
		for(unsigned int j = 0; j < 3; ++j) {
			CAPTURE(i);
			CAPTURE(j);
			CHECK(lProduct(i, j) == lAB[3 * i + j]);
		}
	}

	const double          lAt[9] = {1, 4, 7,
	                                2, 5, 8,
	                                3, 6, 10};
	const Eigen::MatrixXd lTranspose = lMatA.eigen().transpose();
	REQUIRE(lTranspose.rows() == 3);
	REQUIRE(lTranspose.cols() == 3);
	for(unsigned int i = 0; i < 3; ++i) {
		for(unsigned int j = 0; j < 3; ++j) {
			CAPTURE(i);
			CAPTURE(j);
			CHECK(lTranspose(i, j) == lAt[3 * i + j]);
		}
	}
}

TEST_CASE("Eigen decomposition of [[4,1,0],[1,3,1],[0,1,2]]: eigenvalues match to 1e-12, A·v = λ·v for each column to 1e-12")
{
	const double         lA[9] = {4, 1, 0,
	                              1, 3, 1,
	                              0, 1, 2};
	const Beagle::Matrix lMatA = makeMatrix(lA);

	const Eigen::SelfAdjointEigenSolver<Eigen::MatrixXd> lSolver(lMatA.eigen());
	REQUIRE(lSolver.info() == Eigen::Success);
	const Eigen::VectorXd lValues = lSolver.eigenvalues();
	const Eigen::MatrixXd lVectors = lSolver.eigenvectors();
	REQUIRE(lValues.size() == 3);
	REQUIRE(lVectors.rows() == 3);
	REQUIRE(lVectors.cols() == 3);

	// Exact eigenvalues: 3 - sqrt(3), 3, 3 + sqrt(3). Compared in sorted order.
	std::vector<double> lSorted;
	for(unsigned int k = 0; k < 3; ++k) lSorted.push_back(lValues[k]);
	std::sort(lSorted.begin(), lSorted.end());
	const double lExpected[3] = {3.0 - std::sqrt(3.0), 3.0, 3.0 + std::sqrt(3.0)};
	for(unsigned int k = 0; k < 3; ++k) {
		CAPTURE(k);
		CHECK(std::fabs(lSorted[k] - lExpected[k]) < 1e-12);
	}

	// Column k of lVectors is a unit eigenvector for lValues[k].
	for(unsigned int k = 0; k < 3; ++k) {
		CAPTURE(k);
		double lNorm2 = 0.0;
		for(unsigned int i = 0; i < 3; ++i) lNorm2 += lVectors(i, k) * lVectors(i, k);
		CHECK(std::fabs(lNorm2 - 1.0) < 1e-12);
		for(unsigned int i = 0; i < 3; ++i) {
			double lAv = 0.0;
			for(unsigned int j = 0; j < 3; ++j) lAv += lMatA.eigen()(i, j) * lVectors(j, k);
			CAPTURE(i);
			CHECK(std::fabs(lAv - lValues[k] * lVectors(i, k)) < 1e-12);
		}
	}
}

// XML: Beagle::Matrix reads the markup of PACC::Matrix::read() and writes the one of
// PACC::Matrix::write() with writeElement() (PACC 1.4.1, removed in 4.0).
TEST_CASE("Beagle::Matrix reads and writes the XML of PACC::Matrix")
{
	Beagle::Matrix lMatrix(2, 3);
	const double   lValues[6] = {1, 2, 3, 4, 5, 6.5};
	for(unsigned int k = 0; k < 6; ++k) lMatrix.eigen()(k / 3, k % 3) = lValues[k];

	std::ostringstream lOSS;
	{
		Beagle::XML::Streamer lStreamer(lOSS);
		lMatrix.writeElement(lStreamer, "TSPDistanceMatrix");
	}
	CHECK(lOSS.str() == "<TSPDistanceMatrix rows=\"2\" cols=\"3\">1,2,3;4,5,6.5</TSPDistanceMatrix>\n");
	lMatrix.setName("M");
	std::ostringstream lNamedOSS;
	{
		Beagle::XML::Streamer lStreamer(lNamedOSS);
		lMatrix.writeElement(lStreamer);
	}
	CHECK(lNamedOSS.str() == "<Matrix name=\"M\" rows=\"2\" cols=\"3\">1,2,3;4,5,6.5</Matrix>\n");

	// The element form, with its attributes.
	std::istringstream    lISS(lNamedOSS.str());
	Beagle::XML::Document lDocument(lISS);
	Beagle::Matrix        lRead;
	lRead.read(lDocument.getFirstDataTag());
	CHECK(lRead.eigen().rows() == 2);
	CHECK(lRead.eigen().cols() == 3);
	CHECK(lRead.getName() == "M");
	for(unsigned int k = 0; k < 6; ++k) CHECK(lRead.eigen()(k / 3, k % 3) == lValues[k]);

	// The string form, as Object::write() writes it (white space also separates elements).
	CHECK(lMatrix.serialize() == "1,2,3;4,5,6.5");
	std::istringstream    lStringISS("<Value>1 2;3 4</Value>");
	Beagle::XML::Document lStringDocument(lStringISS);
	Beagle::Matrix        lFromString;
	lFromString.read(lStringDocument.getFirstDataTag()->getFirstChild());
	CHECK(lFromString.eigen().rows() == 2);
	CHECK(lFromString.eigen().cols() == 2);
	CHECK(lFromString.eigen()(1, 0) == 3);

	// Inconsistent attributes and rows are errors.
	std::istringstream    lBadISS("<Matrix rows=\"3\" cols=\"2\">1,2;3,4</Matrix>");
	Beagle::XML::Document lBadDocument(lBadISS);
	Beagle::Matrix        lBad;
	CHECK_THROWS_AS(lBad.read(lBadDocument.getFirstDataTag()), Beagle::IOException);
	std::istringstream    lRaggedISS("<Matrix>1,2;3</Matrix>");
	Beagle::XML::Document lRaggedDocument(lRaggedISS);
	CHECK_THROWS_AS(lBad.read(lRaggedDocument.getFirstDataTag()), Beagle::IOException);

	// A 'rows' or 'cols' attribute that is not a number, or out of range, is an IOException naming it.
	const char* lBadAttributes[] = {"rows=\"abc\" cols=\"2\"", "rows=\"2\" cols=\"x\"",
	                                "rows=\"99999999999\" cols=\"2\"", "rows=\"2\" cols=\"99999999999\""};
	const char* lBadNames[] = {"rows", "cols", "rows", "cols"};
	for(unsigned int k = 0; k < 4; ++k) {
		std::istringstream    lAttrISS(std::string("<Matrix ") + lBadAttributes[k] + ">1,2;3,4</Matrix>");
		Beagle::XML::Document lAttrDocument(lAttrISS);
		std::string           lMessage;
		try {
			lBad.read(lAttrDocument.getFirstDataTag());
		} catch(Beagle::IOException& lException) {
			lMessage = lException.what();
		}
		INFO(lBadAttributes[k]);
		CHECK(lMessage.find(std::string("invalid '") + lBadNames[k] + "' attribute") != std::string::npos);
	}
}

TEST_CASE("Beagle::Vector writes its values separated by ';' and reads them back")
{
	Beagle::Vector lVector(3);
	lVector.eigen()[0] = 1.5;
	lVector.eigen()[1] = -0.25;
	lVector.eigen()[2] = 2;
	CHECK(lVector.serialize() == "1.5;-0.25;2");
	std::istringstream    lISS("<V>1.5;-0.25;2</V>");
	Beagle::XML::Document lDocument(lISS);
	Beagle::Vector        lRead;
	lRead.read(lDocument.getFirstDataTag()->getFirstChild());
	REQUIRE(lRead.eigen().size() == 3);
	CHECK(lRead.eigen()[1] == -0.25);
}

// Golden values for the Eigen switch (Phase 6): these passed on PACC::Matrix and
// pass on Eigen with the same values and tolerances. The solver may order
// the eigenvalues differently and flip the signs of the vectors, so eigenvalues
// are compared as a sorted set and each column is checked by A v = lambda v and
// unit norm. The solver calls are confined to the helpers below.
namespace
{

struct Eigens4
{
	std::vector<double>              mValues;               // eigenvalues, in the solver's order
	std::vector<std::vector<double>> mColumns; // mColumns[k] = eigenvector k
};

Eigens4 decompose4(const double (&inA)[16])
{
	Beagle::Matrix lA(4, 4);
	for(unsigned int i = 0; i < 4; ++i)
		for(unsigned int j = 0; j < 4; ++j) lA.eigen()(i, j) = inA[4 * i + j];
	const Eigen::SelfAdjointEigenSolver<Eigen::MatrixXd> lSolver(lA.eigen());
	REQUIRE(lSolver.info() == Eigen::Success);
	const Eigen::VectorXd lValues = lSolver.eigenvalues();
	const Eigen::MatrixXd lVectors = lSolver.eigenvectors();
	REQUIRE(lValues.size() == 4);
	REQUIRE(lVectors.rows() == 4);
	REQUIRE(lVectors.cols() == 4);
	Eigens4 lResult;
	for(unsigned int k = 0; k < 4; ++k) lResult.mValues.push_back(lValues[k]);
	for(unsigned int k = 0; k < 4; ++k) {
		std::vector<double> lColumn;
		for(unsigned int i = 0; i < 4; ++i) lColumn.push_back(lVectors(i, k));
		lResult.mColumns.push_back(lColumn);
	}
	return lResult;
}

} // namespace

TEST_CASE("Eigen decomposition of a 4x4 SPD matrix: sorted eigenvalues, A·v = λ·v and unit norm per column, to 1e-12")
{
	// Tridiagonal [[2,-1,0,0],[-1,2,-1,0],[0,-1,2,-1],[0,0,-1,2]]: eigenvalues
	// 2 - 2 cos(k pi / 5), k = 1..4, exact to 1e-15.
	const double  lA[16] = {2, -1, 0, 0,
	                        -1, 2, -1, 0,
	                        0, -1, 2, -1,
	                        0, 0, -1, 2};
	const double  lPi = std::acos(-1.0);
	const Eigens4 lEig = decompose4(lA);

	std::vector<double> lSorted = lEig.mValues;
	std::sort(lSorted.begin(), lSorted.end());
	for(unsigned int k = 0; k < 4; ++k) {
		CAPTURE(k);
		CHECK(std::fabs(lSorted[k] - (2.0 - 2.0 * std::cos((k + 1) * lPi / 5.0))) < 1e-12);
	}

	for(unsigned int k = 0; k < 4; ++k) {
		CAPTURE(k);
		double lNorm2 = 0.0;
		for(unsigned int i = 0; i < 4; ++i) lNorm2 += lEig.mColumns[k][i] * lEig.mColumns[k][i];
		CHECK(std::fabs(lNorm2 - 1.0) < 1e-12);
		for(unsigned int i = 0; i < 4; ++i) {
			double lAv = 0.0;
			for(unsigned int j = 0; j < 4; ++j) lAv += lA[4 * i + j] * lEig.mColumns[k][j];
			CAPTURE(i);
			CHECK(std::fabs(lAv - lEig.mValues[k] * lEig.mColumns[k][i]) < 1e-12);
		}
	}
}

TEST_CASE("Beagle::Matrix and Beagle::Vector write() inside an element: exact text")
{
	Beagle::Matrix lMatrix(2, 3);
	const double   lValues[6] = {1, 2, 3, 4, 5, 6.5};
	for(unsigned int k = 0; k < 6; ++k) lMatrix.eigen()(k / 3, k % 3) = lValues[k];
	Beagle::Vector lVector(3);
	lVector.eigen()[0] = 1.5;
	lVector.eigen()[1] = -0.25;
	lVector.eigen()[2] = 2;

	std::ostringstream lOSS;
	{
		Beagle::XML::Streamer lStreamer(lOSS);
		lStreamer.openTag("Test");
		lMatrix.write(lStreamer, false);
		lVector.write(lStreamer, false);
		lStreamer.closeTag();
	}
	CHECK(lOSS.str() == "<Test>1,2,3;4,5,6.5\n  1.5;-0.25;2</Test>\n");
}

// New in 4.0 (Eigen): reading into a non-empty vector replaces its values. With
// PACC, Vector::read() cleared the storage but kept the old size, then grew from
// that size reading the cleared storage (undefined behaviour; this case crashed
// on devel 6a88fa7). See the spambase note in 3-ChangeLog.txt.
TEST_CASE("Beagle::Vector::read() into a non-empty vector replaces its values")
{
	Beagle::Vector        lVector(3, 7.0);
	std::istringstream    lISS("<V>1.5;-0.25</V>");
	Beagle::XML::Document lDocument(lISS);
	lVector.read(lDocument.getFirstDataTag()->getFirstChild());
	REQUIRE(lVector.eigen().size() == 2);
	CHECK(lVector.eigen()[0] == 1.5);
	CHECK(lVector.eigen()[1] == -0.25);
}
