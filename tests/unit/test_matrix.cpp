// Characterization tests for Beagle::Matrix (PACC::Matrix underneath): products
// and transposes against hand-computed values, and the symmetric eigen
// decomposition checked by its mathematical properties only (eigenvalues, and
// A v = lambda v per column), so that a different solver with other vector signs
// or column order still passes.

#include "doctest.h"

#include "Beagle/Core.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

Beagle::Matrix makeMatrix(const double (&inValues)[9])
{
	Beagle::Matrix lMatrix(3, 3);
	for(unsigned int i=0; i<3; ++i) {
		for(unsigned int j=0; j<3; ++j) lMatrix(i, j) = inValues[3*i+j];
	}
	return lMatrix;
}

} // namespace

TEST_CASE("Beagle::Matrix 3x3 multiply and transpose match hand-computed values")
{
	const double lA[9] = {1, 2, 3,
	                      4, 5, 6,
	                      7, 8, 10};
	const double lB[9] = {2, 0, 1,
	                      1, 3, 0,
	                      0, 1, 4};
	const Beagle::Matrix lMatA = makeMatrix(lA);
	const Beagle::Matrix lMatB = makeMatrix(lB);

	const double lAB[9] = {4, 9, 13,
	                       13, 21, 28,
	                       22, 34, 47};
	const PACC::Matrix lProduct = lMatA * lMatB;
	REQUIRE(lProduct.getRows() == 3);
	REQUIRE(lProduct.getCols() == 3);
	for(unsigned int i=0; i<3; ++i) {
		for(unsigned int j=0; j<3; ++j) {
			CAPTURE(i);
			CAPTURE(j);
			CHECK(lProduct(i, j) == lAB[3*i+j]);
		}
	}

	const double lAt[9] = {1, 4, 7,
	                       2, 5, 8,
	                       3, 6, 10};
	const PACC::Matrix lTranspose = lMatA.transpose();
	REQUIRE(lTranspose.getRows() == 3);
	REQUIRE(lTranspose.getCols() == 3);
	for(unsigned int i=0; i<3; ++i) {
		for(unsigned int j=0; j<3; ++j) {
			CAPTURE(i);
			CAPTURE(j);
			CHECK(lTranspose(i, j) == lAt[3*i+j]);
		}
	}
}

TEST_CASE("Eigen decomposition of [[4,1,0],[1,3,1],[0,1,2]]: eigenvalues match to 1e-12, A·v = λ·v for each column to 1e-12")
{
	const double lA[9] = {4, 1, 0,
	                      1, 3, 1,
	                      0, 1, 2};
	const Beagle::Matrix lMatA = makeMatrix(lA);

	PACC::Vector lValues;
	PACC::Matrix lVectors;
	lMatA.computeEigens(lValues, lVectors);
	REQUIRE(lValues.size() == 3);
	REQUIRE(lVectors.getRows() == 3);
	REQUIRE(lVectors.getCols() == 3);

	// Exact eigenvalues: 3 - sqrt(3), 3, 3 + sqrt(3). Compared in sorted order.
	std::vector<double> lSorted;
	for(unsigned int k=0; k<3; ++k) lSorted.push_back(lValues[k]);
	std::sort(lSorted.begin(), lSorted.end());
	const double lExpected[3] = {3.0 - std::sqrt(3.0), 3.0, 3.0 + std::sqrt(3.0)};
	for(unsigned int k=0; k<3; ++k) {
		CAPTURE(k);
		CHECK(std::fabs(lSorted[k] - lExpected[k]) < 1e-12);
	}

	// Column k of lVectors is a unit eigenvector for lValues[k].
	for(unsigned int k=0; k<3; ++k) {
		CAPTURE(k);
		double lNorm2 = 0.0;
		for(unsigned int i=0; i<3; ++i) lNorm2 += lVectors(i, k) * lVectors(i, k);
		CHECK(std::fabs(lNorm2 - 1.0) < 1e-12);
		for(unsigned int i=0; i<3; ++i) {
			double lAv = 0.0;
			for(unsigned int j=0; j<3; ++j) lAv += lMatA(i, j) * lVectors(j, k);
			CAPTURE(i);
			CHECK(std::fabs(lAv - lValues[k] * lVectors(i, k)) < 1e-12);
		}
	}
}
