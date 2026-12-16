// CMA-ES strategy values on Eigen (4.0): the start state (B = I, D = 1) and the
// decomposition of the covariance matrix into B and D, including repeated
// eigenvalues, where any orthonormal basis of an eigenspace is valid. Checked by
// properties (B orthonormal, B D^2 B^T = C, D decreasing), not by literal
// eigenvectors, whose signs and, for repeated eigenvalues, directions are free.

#include "doctest.h"

#include "Beagle/CMA.hpp"

#include <cmath>
#include <limits>

namespace
{

// B D^2 B^T, the covariance matrix the strategy values stand for.
Eigen::MatrixXd covariance(const Beagle::CMA::CMAValues& inValues)
{
	const Eigen::MatrixXd& lB = inValues.mB.eigen();
	const Eigen::VectorXd& lD = inValues.mD.eigen();
	return lB * lD.array().square().matrix().asDiagonal() * lB.transpose();
}

void checkDecomposition(const Beagle::CMA::CMAValues& inValues, const Eigen::MatrixXd& inC)
{
	const Eigen::Index     lN = inC.rows();
	const Eigen::MatrixXd& lB = inValues.mB.eigen();
	const Eigen::VectorXd& lD = inValues.mD.eigen();
	REQUIRE(lB.rows() == lN);
	REQUIRE(lB.cols() == lN);
	REQUIRE(lD.size() == lN);
	// B is orthonormal.
	const Eigen::MatrixXd lBtB = lB.transpose() * lB;
	CHECK((lBtB - Eigen::MatrixXd::Identity(lN, lN)).cwiseAbs().maxCoeff() < 1e-12);
	// B D^2 B^T = C.
	CHECK((covariance(inValues) - inC).cwiseAbs().maxCoeff() < 1e-12);
	// D is positive and in decreasing order (largest axis first, as with PACC).
	for(Eigen::Index i = 0; i < lN; ++i) {
		CAPTURE(i);
		CHECK(lD[i] > 0.0);
		if(i > 0) CHECK(lD[i - 1] >= lD[i]);
	}
	// Each column of B is an eigenvector of C for D[i]^2.
	for(Eigen::Index i = 0; i < lN; ++i) {
		CAPTURE(i);
		const Eigen::VectorXd lResidual = (inC * lB.col(i)) - ((lD[i] * lD[i]) * lB.col(i));
		CHECK(lResidual.cwiseAbs().maxCoeff() < 1e-12);
	}
}

} // namespace

TEST_CASE("CMA-ES start: B = I, D = 1, zero paths, and the decomposition of C = I gives them back")
{
	Beagle::CMA::CMAValues lValues;
	lValues.initialize(5, 0.5);
	CHECK(lValues.mB.eigen() == Eigen::MatrixXd::Identity(5, 5));
	CHECK(lValues.mD.eigen() == Eigen::VectorXd::Ones(5));
	CHECK(lValues.mPC.eigen() == Eigen::VectorXd::Zero(5));
	CHECK(lValues.mPS.eigen() == Eigen::VectorXd::Zero(5));
	CHECK(lValues.mSigma.getWrappedValue() == 0.5);

	// At the start the mutation B D z is z itself.
	Eigen::VectorXd lZ(5);
	lZ << 0.25, -1.5, 2.0, 0.0, -0.75;
	const Eigen::VectorXd lStep = lValues.mB.eigen() * (lValues.mD.eigen().asDiagonal() * lZ);
	CHECK(lStep == lZ);

	// C = I has one eigenvalue repeated five times: any orthonormal B is valid,
	// and D must be all ones.
	const Eigen::MatrixXd lIdentity = Eigen::MatrixXd::Identity(5, 5);
	CHECK(covariance(lValues) == lIdentity);
	REQUIRE(lValues.decompose(lIdentity));
	checkDecomposition(lValues, lIdentity);
	for(Eigen::Index i = 0; i < 5; ++i) CHECK(std::fabs(lValues.mD.eigen()[i] - 1.0) < 1e-12);
}

TEST_CASE("CMA-ES decomposition with repeated eigenvalues: 2 I + u u^T and a rotated diag(3,3,1,1)")
{
	// 2 I + u u^T, |u|^2 = 7: eigenvalue 9 along u, and 2 repeated four times.
	Eigen::VectorXd lU(5);
	lU << 1.0, 2.0, 0.0, -1.0, 1.0;
	const Eigen::MatrixXd  lC1 = (2.0 * Eigen::MatrixXd::Identity(5, 5)) + (lU * lU.transpose());
	Beagle::CMA::CMAValues lValues1;
	lValues1.initialize(5, 1.0);
	REQUIRE(lValues1.decompose(lC1));
	checkDecomposition(lValues1, lC1);
	CHECK(std::fabs(lValues1.mD.eigen()[0] - 3.0) < 1e-12);
	for(Eigen::Index i = 1; i < 5; ++i) CHECK(std::fabs(lValues1.mD.eigen()[i] - std::sqrt(2.0)) < 1e-12);
	// The largest axis is u, up to its sign.
	// The column is copied first: on the column block, GCC 13 (Release) reports a
	// false -Wmaybe-uninitialized inside Eigen's SSE dot().
	const Eigen::VectorXd lB0 = lValues1.mB.eigen().col(0);
	CHECK(std::fabs(std::fabs(lB0.dot(lU)) - lU.norm()) < 1e-12);

	// H diag(1,3,1,3) H with the Householder reflection H = I - 2 v v^T / |v|^2:
	// eigenvalues 3, 3, 1, 1 in decreasing order.
	Eigen::VectorXd lV(4);
	lV << 1.0, -2.0, 0.5, 1.0;
	const Eigen::MatrixXd lH = Eigen::MatrixXd::Identity(4, 4) - ((2.0 / lV.squaredNorm()) * (lV * lV.transpose()));
	Eigen::VectorXd       lDiag(4);
	lDiag << 1.0, 3.0, 1.0, 3.0;
	const Eigen::MatrixXd  lC2 = lH * lDiag.asDiagonal() * lH;
	Beagle::CMA::CMAValues lValues2;
	REQUIRE(lValues2.decompose(lC2));
	checkDecomposition(lValues2, lC2);
	const double lExpected[4] = {3.0, 3.0, 1.0, 1.0};
	for(Eigen::Index i = 0; i < 4; ++i) {
		CAPTURE(i);
		CHECK(std::fabs((lValues2.mD.eigen()[i] * lValues2.mD.eigen()[i]) - lExpected[i]) < 1e-12);
	}
}

TEST_CASE("CMA-ES decomposition orders D from the largest eigenvalue, as PACC did")
{
	// Tridiagonal [[2,-1,0,0],[-1,2,-1,0],[0,-1,2,-1],[0,0,-1,2]]: eigenvalues
	// 2 - 2 cos(k pi / 5), k = 1..4.
	Eigen::MatrixXd lC(4, 4);
	lC << 2, -1, 0, 0,
		-1, 2, -1, 0,
		0, -1, 2, -1,
		0, 0, -1, 2;
	Beagle::CMA::CMAValues lValues;
	REQUIRE(lValues.decompose(lC));
	checkDecomposition(lValues, lC);
	const double lPi = std::acos(-1.0);
	for(unsigned int i = 0; i < 4; ++i) {
		CAPTURE(i);
		const double lExpected = 2.0 - 2.0 * std::cos((4 - i) * lPi / 5.0);
		CHECK(std::fabs((lValues.mD.eigen()[i] * lValues.mD.eigen()[i]) - lExpected) < 1e-12);
	}
}

TEST_CASE("CMA-ES decomposition of a matrix with a NaN fails and leaves B and D unchanged")
{
	Beagle::CMA::CMAValues lValues;
	lValues.initialize(3, 1.0);
	Eigen::MatrixXd lC = Eigen::MatrixXd::Identity(3, 3);
	lC(1, 0) = std::numeric_limits<double>::quiet_NaN();
	lC(0, 1) = lC(1, 0);
	CHECK_FALSE(lValues.decompose(lC));
	CHECK(lValues.mB.eigen() == Eigen::MatrixXd::Identity(3, 3));
	CHECK(lValues.mD.eigen() == Eigen::VectorXd::Ones(3));
}

TEST_CASE("CMA-ES decomposition clamps a slightly negative eigenvalue to a zero axis length, not NaN")
{
	// A covariance matrix updated in floating point can lose its positive
	// semi-definiteness by rounding: here one eigenvalue is -1e-18.
	Beagle::CMA::CMAValues lValues;
	lValues.initialize(2, 1.0);
	Eigen::MatrixXd lC = Eigen::MatrixXd::Zero(2, 2);
	lC(0, 0) = 1.0;
	lC(1, 1) = -1e-18;
	REQUIRE(lValues.decompose(lC));
	const Eigen::VectorXd& lD = lValues.mD.eigen();
	CHECK(lD[0] == 1.0);
	CHECK_FALSE(std::isnan(lD[1]));
	CHECK(lD[1] == 0.0);
}
