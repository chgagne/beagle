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

// CMA-ES strategy values on Eigen (4.0): the start state (B = I, D = 1) and the
// decomposition of the covariance matrix into B and D, including repeated
// eigenvalues, where any orthonormal basis of an eigenspace is valid. Checked by
// properties (B orthonormal, B D^2 B^T = C, D decreasing), not by literal
// eigenvectors, whose signs and, for repeated eigenvalues, directions are free.

#include "doctest.h"

#include "Beagle/CMA.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/FltVec.hpp"

#include <cmath>
#include <sstream>
#include <string>
#include <vector>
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

// MuWCommaLambdaCMAFltVecOp with the breeding replaced by children of known
// fitness, and the update replaced by a record of the mu_eff and weights it gets.
class RecordingCMAOp : public Beagle::CMA::MuWCommaLambdaCMAFltVecOp
{
public:
	mutable double                 mMuEff = -1.0;
	mutable Eigen::Index           mWeightCount = -1;
	mutable Beagle::CMA::CMAValues mValues;

protected:
	void generateChildren(Beagle::Deme& ioDeme, Beagle::Context&, unsigned int inNbChildren, unsigned int inN,
	                      Beagle::CMA::CMAValues&, const Beagle::Vector&) const override
	{
		ioDeme.clear();
		for(unsigned int i = 0; i < inNbChildren; ++i) {
			Beagle::FltVec::FloatVector::Handle lVector = new Beagle::FltVec::FloatVector(inN, double(i));
			Beagle::Individual::Handle          lChild = new Beagle::Individual;
			lChild->push_back(lVector);
			lChild->setFitness(new Beagle::EC::FitnessSimple(double(i)));
			ioDeme.push_back(lChild);
		}
	}
	Beagle::CMA::CMAValues& getCMAValues(unsigned int, unsigned int inN, Beagle::Context&) const override
	{
		mValues.initialize(inN, 0.5);
		return mValues;
	}
	void updateValues(Beagle::Deme&, Beagle::Context&, unsigned int, double inMuEff, const Beagle::Vector& inWeights,
	                  Beagle::CMA::CMAValues&) const override
	{
		mMuEff = inMuEff;
		mWeightCount = inWeights.eigen().size();
	}
};

// The mu_eff that operate() passes to the update when the deme holds one
// individual on entry (the default CMA-ES initialization) and ec.pop.size is inMu.
double muEffFromSingleIndividualDeme(unsigned int inMu, Eigen::Index& outWeightCount)
{
	Beagle::System::Handle lSystem = new Beagle::System;
	RecordingCMAOp         lOp;
	lOp.registerParams(*lSystem);
	Beagle::Register& lRegister = lSystem->getRegister();
	if(!lRegister.isRegistered("ec.pop.size")) {
		lRegister.insertEntry("ec.pop.size", new Beagle::UIntArray(1, inMu),
		                      Beagle::Register::Description("Population size", "UIntArray", "1", ""));
	}
	Beagle::Object::Handle lPopSize = lRegister["ec.pop.size"];
	*Beagle::castHandleT<Beagle::UIntArray>(lPopSize) = Beagle::UIntArray(1, inMu);
	lRegister.insertEntry("fltvec.init.vectorsize", new Beagle::UInt(2),
	                      Beagle::Register::Description("Vector size", "UInt", "2", ""));
	lOp.setRootNode(new Beagle::BreederNode);

	Beagle::Deme::Handle       lDeme = new Beagle::Deme;
	Beagle::Individual::Handle lStart = new Beagle::Individual;
	lStart->push_back(new Beagle::FltVec::FloatVector(2, 0.0));
	lDeme->push_back(lStart);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setDemeHandle(lDeme);
	lContext.setDemeIndex(0);
	lOp.operate(*lDeme, lContext);
	CHECK(lDeme->size() == inMu);
	outWeightCount = lOp.mWeightCount;
	return lOp.mMuEff;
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
	// The dot product is a plain loop: GCC 13 (Release) reports a false
	// -Wmaybe-uninitialized inside Eigen's SSE dot() here.
	double lDot = 0.0;
	for(Eigen::Index i = 0; i < 5; ++i) lDot += lValues1.mB.eigen()(i, 0) * lU[i];
	CHECK(std::fabs(std::fabs(lDot) - lU.norm()) < 1e-12);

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

TEST_CASE("CMA-ES decomposition limits the condition number of C to 1e14, so no axis length is 0 or NaN")
{
	// A covariance matrix updated in floating point can lose its positive
	// semi-definiteness by rounding: here one eigenvalue is -1e-18. The
	// square root of it was NaN; clamped to 0 (es-emo-08) it gave D_i = 0, and
	// the update divides by D_i. As in Hansen's cmaes.m, maxEW/1e14 - minEW is
	// added to every eigenvalue when maxEW > 1e14 minEW.
	Beagle::CMA::CMAValues lValues;
	lValues.initialize(2, 1.0);
	Eigen::MatrixXd lC = Eigen::MatrixXd::Zero(2, 2);
	lC(0, 0) = 1.0;
	lC(1, 1) = -1e-18;
	REQUIRE(lValues.decompose(lC));
	const Eigen::VectorXd& lD = lValues.mD.eigen();
	CHECK(lD[0] == doctest::Approx(std::sqrt(1.0 + 1e-14 + 1e-18)));
	CHECK(lD[1] == doctest::Approx(1e-7));
	CHECK(lD[1] > 0.0);

	// A well-conditioned matrix is decomposed exactly as before.
	Eigen::MatrixXd lDiag = Eigen::MatrixXd::Zero(2, 2);
	lDiag(0, 0) = 4.0;
	lDiag(1, 1) = 1e-10;
	REQUIRE(lValues.decompose(lDiag));
	CHECK(lD[0] == 2.0);
	CHECK(lD[1] == std::sqrt(1e-10));
}

namespace
{
// Gives access to the protected update of the strategy values.
class UpdatingCMAOp : public Beagle::CMA::MuWCommaLambdaCMAFltVecOp
{
public:
	using Beagle::CMA::MuWCommaLambdaCMAFltVecOp::updateValues;
};
} // namespace

TEST_CASE("CMA-ES update after a singular covariance matrix keeps sigma and p_sigma finite")
{
	// CMA-1 rev: z_mean divides by D_i. A covariance matrix with a zero
	// eigenvalue gave D_i = 0; the children, sampled as m + sigma B D z, then
	// have no component along that axis, and z_mean_i = 0 / 0 made p_sigma and
	// sigma NaN.
	Beagle::System::Handle lSystem = new Beagle::System;
	Beagle::Context        lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setGeneration(1);

	Beagle::CMA::CMAValues lValues;
	lValues.initialize(2, 0.5);
	Eigen::MatrixXd lC = Eigen::MatrixXd::Zero(2, 2);
	lC(0, 0) = 1.0;
	REQUIRE(lValues.decompose(lC));
	lValues.mXmean.eigen() = Eigen::VectorXd::Zero(2);

	Beagle::Deme lDeme;
	const double lPoints[2][2] = {{0.25, 0.0}, {-0.5, 0.0}};
	for(const auto& lPoint : lPoints) {
		Beagle::FltVec::FloatVector::Handle lVector = new Beagle::FltVec::FloatVector(2, 0.0);
		(*lVector)[0] = lPoint[0];
		(*lVector)[1] = lPoint[1];
		Beagle::Individual::Handle lIndividual = new Beagle::Individual;
		lIndividual->push_back(lVector);
		lDeme.push_back(lIndividual);
	}
	Beagle::Vector lWeights(2);
	lWeights.eigen()[0] = 0.75;
	lWeights.eigen()[1] = 0.25;
	const double lMuEff = 1.0 / (0.75 * 0.75 + 0.25 * 0.25);

	UpdatingCMAOp lOp;
	lOp.updateValues(lDeme, lContext, 2, lMuEff, lWeights, lValues);
	CHECK(std::isfinite(lValues.mSigma.getWrappedValue()));
	CHECK(lValues.mSigma.getWrappedValue() > 0.0);
	CHECK(lValues.mPS.eigen().allFinite());
	CHECK(lValues.mPC.eigen().allFinite());
	CHECK(lValues.mD.eigen().allFinite());
	CHECK(lValues.mD.eigen().minCoeff() > 0.0);
}

TEST_CASE("CMA-ES update uses the mu_eff of its weight vector when the deme starts from one individual")
{
	// es-emo-07: operate() forced mu_eff to 1 when the deme held one individual
	// on entry (the default initialization), while the update used the full
	// vector of mu = ec.pop.size weights. mu_eff = (sum w)^2 / sum w^2 for the
	// weights log(mu + 1) - log(i + 1) (Hansen and Ostermeier 2001).
	const unsigned int lMu = 5;
	double             lSum = 0.0;
	double             lSumSquares = 0.0;
	for(unsigned int i = 0; i < lMu; ++i) {
		const double lW = std::log(double(lMu + 1)) - std::log(double(i + 1));
		lSum += lW;
		lSumSquares += lW * lW;
	}
	Eigen::Index lWeightCount = 0;
	CHECK(muEffFromSingleIndividualDeme(lMu, lWeightCount) == doctest::Approx((lSum * lSum) / lSumSquares));
	CHECK(lWeightCount == Eigen::Index(lMu));

	// ec.pop.size = 1: one weight, mu_eff = 1, as before.
	CHECK(muEffFromSingleIndividualDeme(1, lWeightCount) == doctest::Approx(1.0));
	CHECK(lWeightCount == 1);
}

TEST_CASE("PackageCMAES with no vector size sets the population size of n = 1, not of log(0)")
{
	// [CMA-1] With inInitSize = 0 the default lambda = 4 + floor(3 ln n) cast
	// -inf to unsigned int (undefined behaviour; UBSan reports it, and arm64
	// happens to saturate to 0). It now uses n = 1: lambda = 4, mu = 2.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::CMA::PackageCMAES(0));
	Beagle::Object::Handle lPopSize = lSystem->getRegister().insertEntry(
		"ec.pop.size", new Beagle::UIntArray(1, 100), Beagle::Register::Description("Population size", "UIntArray", "100", ""));
	REQUIRE(Beagle::castHandleT<Beagle::UIntArray>(lPopSize)->size() == 1);
	CHECK((*Beagle::castHandleT<Beagle::UIntArray>(lPopSize))[0] == 2);
}

namespace
{

// Exposes the protected steps of the replacement strategy.
class ExposedCMAOp : public Beagle::CMA::MuWCommaLambdaCMAFltVecOp
{
public:
	using Beagle::CMA::MuWCommaLambdaCMAFltVecOp::generateChildren;
	using Beagle::CMA::MuWCommaLambdaCMAFltVecOp::generateSelectionWeights;
};

// A breeder operator of probability 1 that is never asked to breed.
class IdleBreederOp : public Beagle::BreederOp
{
public:
	IdleBreederOp() :
		Beagle::BreederOp("IdleBreederOp")
	{ }
	Beagle::Individual::Handle breed(Beagle::Individual::Bag&, const Beagle::BreederNode::Handle&, Beagle::Context&) override
	{
		return NULL;
	}
	double getBreedingProba(const Beagle::BreederNode::Handle&) override
	{
		return 1.0;
	}
	void operate(Beagle::Deme&, Beagle::Context&) override
	{ }
};

// A deme of individuals of fitness and value inValues[i] (vectors of size inN).
Beagle::Deme::Handle makeValueDeme(const std::vector<double>& inValues, unsigned int inN)
{
	Beagle::Deme::Handle lDeme = new Beagle::Deme;
	for(const double lValue : inValues) {
		Beagle::Individual::Handle lIndividual = new Beagle::Individual;
		lIndividual->push_back(new Beagle::FltVec::FloatVector(inN, lValue));
		lIndividual->setFitness(new Beagle::EC::FitnessSimple(lValue));
		lDeme->push_back(lIndividual);
	}
	return lDeme;
}

} // namespace

TEST_CASE("CMA-ES starting mean uses the mu best of a deme of any size, with weights for that count")
{
	// [CMA-1] generateChildren() weighted the individuals of the deme by rank
	// with the mu weights: a deme larger than mu (an initializer with another
	// population size) read past the weights, a smaller one (other than 1) got
	// weights that do not sum to 1.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::CMA::PackageCMAES(2));
	ExposedCMAOp lOp;
	lSystem->registerComponentParams();
	lOp.registerParams(*lSystem);
	lOp.setRootNode(new Beagle::BreederNode(new IdleBreederOp));
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);

	auto lMean = [&](const std::vector<double>& inValues, unsigned int inMu) {
		Beagle::Deme::Handle lDeme = makeValueDeme(inValues, 2);
		lContext.setDemeHandle(lDeme);
		Beagle::Vector lWeights;
		lOp.generateSelectionWeights(inMu, lWeights);
		Beagle::CMA::CMAValues lValues;
		lValues.initialize(2, 0.5);
		lOp.generateChildren(*lDeme, lContext, 0, 2, lValues, lWeights);
		return lValues.mXmean.eigen()[0];
	};
	Beagle::Vector lW2;
	lOp.generateSelectionWeights(2, lW2);
	Beagle::Vector lW3;
	lOp.generateSelectionWeights(3, lW3);
	// Seven individuals, mu = 2: the two best, 7 and 6.
	CHECK(lMean({1, 2, 3, 4, 5, 6, 7}, 2) == doctest::Approx((lW2.eigen()[0] * 7.0) + (lW2.eigen()[1] * 6.0)));
	// Three individuals, mu = 5: the three, weighted as three parents.
	CHECK(lMean({1, 2, 3}, 5) == doctest::Approx((lW3.eigen()[0] * 3.0) + (lW3.eigen()[1] * 2.0) + (lW3.eigen()[2] * 1.0)));
	// Mu individuals and a single one: as before.
	CHECK(lMean({1, 2}, 2) == doctest::Approx((lW2.eigen()[0] * 2.0) + (lW2.eigen()[1] * 1.0)));
	CHECK(lMean({4}, 5) == 4.0);
}

namespace
{

// Runs operate() on a deme of one individual, with ec.pop.size = inPopSize,
// cma.mulambdaratio = inRatio and ec.elite.keepsize = 0, at deme index inDeme.
void operateWith(Beagle::UIntArray inPopSize, float inRatio, unsigned int inDeme)
{
	Beagle::System::Handle lSystem = new Beagle::System;
	RecordingCMAOp         lOp;
	lOp.registerParams(*lSystem);
	Beagle::Register& lRegister = lSystem->getRegister();
	if(!lRegister.isRegistered("ec.pop.size")) {
		lRegister.insertEntry("ec.pop.size", new Beagle::UIntArray(inPopSize),
		                      Beagle::Register::Description("Population size", "UIntArray", "1", ""));
	}
	Beagle::Object::Handle lPopSize = lRegister["ec.pop.size"];
	*Beagle::castHandleT<Beagle::UIntArray>(lPopSize) = inPopSize;
	Beagle::Object::Handle lRatio = lRegister["cma.mulambdaratio"];
	Beagle::castHandleT<Beagle::Float>(lRatio)->getWrappedValue() = inRatio;
	Beagle::Object::Handle lKeepSize = lRegister["ec.elite.keepsize"];
	Beagle::castHandleT<Beagle::UInt>(lKeepSize)->getWrappedValue() = 0;
	lRegister.insertEntry("fltvec.init.vectorsize", new Beagle::UInt(2),
	                      Beagle::Register::Description("Vector size", "UInt", "2", ""));
	lOp.setRootNode(new Beagle::BreederNode);
	Beagle::Deme::Handle       lDeme = new Beagle::Deme;
	Beagle::Individual::Handle lStart = new Beagle::Individual;
	lStart->push_back(new Beagle::FltVec::FloatVector(2, 0.0));
	lDeme->push_back(lStart);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setDemeHandle(lDeme);
	lContext.setDemeIndex(inDeme);
	lOp.operate(*lDeme, lContext);
	CHECK(lDeme->size() == inPopSize[inDeme]);
}

} // namespace

TEST_CASE("CMA-ES operate accepts lambda = mu and refuses fewer children than mu or a missing deme size")
{
	// [CMA-1] With cma.mulambdaratio = 1 and ec.elite.keepsize = 0 the deme
	// holds mu children, which a Debug assert rejected (deme > mu); fewer
	// children than mu resized the deme with null individuals. The deme index
	// was not checked against ec.pop.size.
	CHECK_NOTHROW(operateWith(Beagle::UIntArray(1, 4), 1.0f, 0));
	CHECK_THROWS_AS(operateWith(Beagle::UIntArray(1, 4), 0.5f, 0), Beagle::ValidationException);
	CHECK_THROWS_AS(operateWith(Beagle::UIntArray(1, 4), 2.0f, 1), Beagle::ValidationException);
}

TEST_CASE("CMAHolder read refuses a CMAValues element without one of its six children")
{
	// [CMA-1 rev] A CMAValues element without <Sigma> left sigma indeterminate.
	Beagle::System::Handle  lSystem = new Beagle::System;
	Beagle::CMA::CMAHolder  lHolder;
	Beagle::CMA::CMAValues& lValues = lHolder[0];
	lValues.initialize(2, 0.5);
	lValues.mXmean.eigen() = Eigen::VectorXd::Zero(2);
	std::ostringstream lOSS;
	{
		Beagle::XML::Streamer lStreamer(lOSS);
		lHolder.write(lStreamer, false);
	}
	const std::string lFull = lOSS.str();
	{
		std::istringstream     lISS(lFull);
		Beagle::XML::Document  lDocument(lISS);
		Beagle::CMA::CMAHolder lRead;
		lRead.readWithSystem(lDocument.getFirstDataTag(), *lSystem);
		CHECK(lRead[0].mSigma.getWrappedValue() == 0.5);
	}
	const std::string::size_type lBegin = lFull.find("<Sigma>");
	const std::string::size_type lEnd = lFull.find("</Sigma>");
	REQUIRE(lBegin != std::string::npos);
	REQUIRE(lEnd != std::string::npos);
	const std::string      lNoSigma = lFull.substr(0, lBegin) + lFull.substr(lEnd + 8);
	std::istringstream     lISS(lNoSigma);
	Beagle::XML::Document  lDocument(lISS);
	Beagle::CMA::CMAHolder lRead;
	CHECK_THROWS_AS(lRead.readWithSystem(lDocument.getFirstDataTag(), *lSystem), Beagle::IOException);
}

TEST_CASE("CMA-ES operators refuse a component named CMAHolder of another type, in every build")
{
	// [CMA-1 rev] The NULL checks after getComponent() and castHandleT() were
	// dead: getComponent() throws when the component is missing, and the cast
	// is unchecked in Release builds (Debug builds threw BadCastException).
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addComponent(new Beagle::Component("CMAHolder"));
	lSystem->addPackage(new Beagle::CMA::PackageCMAES(2));
	Beagle::CMA::TermCMAOp lOp;
	lSystem->registerComponentParams();
	lOp.registerParams(*lSystem);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setDemeIndex(0);
	lContext.setGeneration(3);
	Beagle::Deme lDeme;
	CHECK_THROWS_WITH_AS(lOp.terminate(lDeme, lContext), doctest::Contains("CMAHolder"), Beagle::RunTimeException);
}

TEST_CASE("CMA-ES quasi-random mutation refuses a vector longer than its strategy or the quasi-random dimension")
{
	// [CMA-1] Both sizes were checked by Debug asserts only; Release read past D
	// or the quasi-random point.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::CMA::PackageCMAES(2));
	Beagle::CMA::MutationQRCMAFltVecOp lOp;
	lSystem->registerComponentParams();
	lOp.registerParams(*lSystem);
	lSystem->getRegister().insertEntry("fltvec.init.vectorsize", new Beagle::UInt(2),
	                                   Beagle::Register::Description("Vector size", "UInt", "2", ""));
	Beagle::Object::Handle lFileName = lSystem->getRegister()["lg.file.name"];
	Beagle::castHandleT<Beagle::String>(lFileName)->setWrappedValue("");
	Beagle::Object::Handle lConsoleLevel = lSystem->getRegister()["lg.console.level"];
	Beagle::castHandleT<Beagle::UInt>(lConsoleLevel)->setWrappedValue(0);
	lSystem->initComponents();
	lOp.init(*lSystem);
	Beagle::CMA::CMAHolder::Handle lHolder =
		Beagle::castHandleT<Beagle::CMA::CMAHolder>(lSystem->getComponent("CMAHolder"));
	(*lHolder)[0].initialize(2, 0.5);
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setDemeIndex(0);
	Beagle::Individual lIndividual;
	lIndividual.push_back(new Beagle::FltVec::FloatVector(2, 0.0));
	CHECK_NOTHROW(lOp.mutate(lIndividual, lContext));
	lIndividual[0] = new Beagle::FltVec::FloatVector(5, 0.0);
	CHECK_THROWS_AS(lOp.mutate(lIndividual, lContext), Beagle::RunTimeException);
	(*lHolder)[0].initialize(5, 0.5);
	CHECK_THROWS_AS(lOp.mutate(lIndividual, lContext), Beagle::RunTimeException);
}

namespace
{

// ec.elite.keepsize as registered in inSystem, after a configuration file
// sets it to inConfValue when inConfValue is not empty.
unsigned int keepSizeIn(Beagle::System& ioSystem, const std::string& inConfValue)
{
	Beagle::Register& lRegister = ioSystem.getRegister();
	if(!inConfValue.empty()) {
		std::istringstream    lStream("<?xml version=\"1.0\"?><Register><Entry key=\"ec.elite.keepsize\">" +
		                              inConfValue + "</Entry></Register>");
		Beagle::XML::Document lDocument(lStream);
		lRegister.read(lDocument.getFirstDataTag());
	}
	return Beagle::castHandleT<Beagle::UInt>(lRegister["ec.elite.keepsize"])->getWrappedValue();
}

} // namespace

TEST_CASE("CMA-ES comma selection keeps no parent by default; a configuration can still set ec.elite.keepsize")
{
	// [Ruling D2] The operator inherited the default 1 of EC::MuCommaLambdaOp,
	// so the best parent always competed with the children: elitist, unlike
	// Hansen's (mu_w,lambda) CMA-ES. It now registers its own default of 0.
	{
		Beagle::System::Handle                 lSystem = new Beagle::System;
		Beagle::CMA::MuWCommaLambdaCMAFltVecOp lOp;
		lOp.registerParams(*lSystem);
		CHECK(keepSizeIn(*lSystem, "") == 0);
		CHECK(lSystem->getRegister().getDescription("ec.elite.keepsize").mDefaultValue == "0");
	}
	{
		Beagle::System::Handle                 lSystem = new Beagle::System;
		Beagle::CMA::MuWCommaLambdaCMAFltVecOp lOp;
		lOp.registerParams(*lSystem);
		CHECK(keepSizeIn(*lSystem, "1") == 1);
	}
	{
		// The first operator to register the key sets its default: a
		// GenerationalOp registered before keeps 1 for both ...
		Beagle::System::Handle                 lSystem = new Beagle::System;
		Beagle::EC::GenerationalOp             lGenerational;
		Beagle::CMA::MuWCommaLambdaCMAFltVecOp lOp;
		lGenerational.registerParams(*lSystem);
		lOp.registerParams(*lSystem);
		CHECK(keepSizeIn(*lSystem, "") == 1);
	}
	{
		// ... and one registered after gets 0; a configuration value wins.
		Beagle::System::Handle                 lSystem = new Beagle::System;
		Beagle::EC::GenerationalOp             lGenerational;
		Beagle::CMA::MuWCommaLambdaCMAFltVecOp lOp;
		lOp.registerParams(*lSystem);
		lGenerational.registerParams(*lSystem);
		CHECK(keepSizeIn(*lSystem, "") == 0);
		CHECK(keepSizeIn(*lSystem, "2") == 2);
	}
}

TEST_CASE("CMA-ES refuses an individual without exactly one float vector of the vector size, in every build")
{
	// [CMA round 2] The shape of the deme's individuals was a Debug assertion;
	// a Release build read past a shorter vector.
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::CMA::PackageCMAES(2));
	ExposedCMAOp lOp;
	lSystem->registerComponentParams();
	lOp.registerParams(*lSystem);
	lOp.setRootNode(new Beagle::BreederNode(new IdleBreederOp));
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);
	Beagle::Vector lWeights;
	lOp.generateSelectionWeights(2, lWeights);
	auto lMessage = [&](Beagle::Deme::Handle inDeme) {
		lContext.setDemeHandle(inDeme);
		Beagle::CMA::CMAValues lValues;
		lValues.initialize(2, 0.5);
		try {
			lOp.generateChildren(*inDeme, lContext, 0, 2, lValues, lWeights);
		} catch(Beagle::RunTimeException& inException) {
			return inException.getMessage();
		}
		return std::string();
	};
	// A vector of 1 value among vectors of 2, and a single individual of 3.
	Beagle::Deme::Handle lDeme = makeValueDeme({1, 2}, 2);
	(*(*lDeme)[0])[0] = new Beagle::FltVec::FloatVector(1, 1.0);
	CHECK(lMessage(lDeme).find("fltvec.init.vectorsize") != std::string::npos);
	CHECK(lMessage(makeValueDeme({1}, 3)).find("of 3 values") != std::string::npos);
	// An individual with two genotypes.
	lDeme = makeValueDeme({1}, 2);
	(*lDeme)[0]->push_back(new Beagle::FltVec::FloatVector(2, 0.0));
	CHECK(lMessage(lDeme).find("2 genotype(s)") != std::string::npos);
	// The right shape is accepted.
	CHECK(lMessage(makeValueDeme({1, 2}, 2)).empty());
}

namespace
{

// A system with the CMA-ES package (a CMAHolder unless inWithHolder is false),
// logging nothing, its components initialized, and a CMA-ES mutation
// operator registered and initialized on it.
Beagle::System::Handle mutationSystem(Beagle::CMA::MutationCMAFltVecOp& ioOp, bool inWithHolder)
{
	Beagle::System::Handle lSystem = new Beagle::System;
	if(inWithHolder) lSystem->addPackage(new Beagle::CMA::PackageCMAES(2));
	lSystem->registerComponentParams();
	ioOp.registerParams(*lSystem);
	Beagle::Object::Handle lFileName = lSystem->getRegister()["lg.file.name"];
	Beagle::castHandleT<Beagle::String>(lFileName)->setWrappedValue("");
	Beagle::Object::Handle lConsoleLevel = lSystem->getRegister()["lg.console.level"];
	Beagle::castHandleT<Beagle::UInt>(lConsoleLevel)->setWrappedValue(0);
	lSystem->initComponents();
	ioOp.init(*lSystem);
	return lSystem;
}

} // namespace

TEST_CASE("CMA-ES mutation adds B (sigma D z) bit for bit as a product of Eigen vectors, on the stack and above it")
{
	// Since 4.1.0 the draw and the step are kept on the stack up to 64 elements
	// (in heap vectors above), behind an Eigen::Map; the result must be the one
	// of the Eigen::VectorXd product it replaces, to the last bit.
	const unsigned int lDims[] = {1, 2, 5, 13, 64, 65, 100};
	for(unsigned int lN : lDims) {
		CAPTURE(lN);
		Beagle::CMA::MutationCMAFltVecOp lOp;
		Beagle::System::Handle           lSystem = mutationSystem(lOp, true);
		Beagle::CMA::CMAHolder::Handle   lHolder =
			Beagle::castHandleT<Beagle::CMA::CMAHolder>(lSystem->getComponent("CMAHolder"));
		Beagle::CMA::CMAValues& lValues = (*lHolder)[0];
		lValues.initialize(lN, 0.37);
		// Any B and D will do: the operator does not need them orthonormal.
		Beagle::Randomizer lFill(lN);
		for(unsigned int i = 0; i < lN; ++i) {
			lValues.mD.eigen()[i] = lFill.rollUniform(0.1, 2.0);
			for(unsigned int j = 0; j < lN; ++j) lValues.mB.eigen()(i, j) = lFill.rollUniform(-1.0, 1.0);
		}
		lSystem->getRandomizer().seed(17);
		Beagle::Randomizer lReference(17);

		Beagle::Context lContext;
		lContext.setSystemHandle(lSystem);
		lContext.setDemeIndex(0);
		for(unsigned int lChild = 0; lChild < 3; ++lChild) {
			CAPTURE(lChild);
			Beagle::FltVec::FloatVector::Handle lVector = new Beagle::FltVec::FloatVector(lN, 0.0);
			for(unsigned int i = 0; i < lN; ++i) (*lVector)[i] = 0.25 * double(i) - 1.0;
			const Beagle::FltVec::FloatVector lStart = *lVector;
			Beagle::Individual                lIndividual;
			lIndividual.push_back(lVector);
			REQUIRE(lOp.mutate(lIndividual, lContext));

			Eigen::VectorXd lArz(lN);
			for(unsigned int i = 0; i < lN; ++i)
				lArz[i] = lReference.rollGaussian(0.0, lValues.mSigma.getWrappedValue() * lValues.mD.eigen()[i]);
			const Eigen::VectorXd lStep = lValues.mB.eigen() * lArz;
			bool                  lSame = true;
			for(unsigned int i = 0; (i < lN) && lSame; ++i) {
				CAPTURE(i);
				lSame = ((*lVector)[i] == lStart[i] + lStep[i]);
				CHECK(lSame);
			}
		}
	}
}

TEST_CASE("CMA-ES mutation finds a CMAHolder added after init(), and refuses one of another type in every build")
{
	// init() keeps the holder; without one at init(), mutate() looks it up by
	// name at each call, as before 4.1.0.
	Beagle::CMA::MutationCMAFltVecOp lOp;
	Beagle::System::Handle           lSystem = mutationSystem(lOp, false);
	Beagle::Context                  lContext;
	lContext.setSystemHandle(lSystem);
	lContext.setDemeIndex(0);
	Beagle::Individual lIndividual;
	lIndividual.push_back(new Beagle::FltVec::FloatVector(2, 0.0));
	CHECK_THROWS_WITH_AS(lOp.mutate(lIndividual, lContext), doctest::Contains("CMAHolder"), Beagle::RunTimeException);

	Beagle::CMA::CMAHolder::Handle lHolder = new Beagle::CMA::CMAHolder;
	lSystem->addComponent(lHolder);
	CHECK_THROWS_WITH_AS(lOp.mutate(lIndividual, lContext), doctest::Contains("not found in CMA holder"), Beagle::RunTimeException);
	(*lHolder)[0].initialize(2, 0.5);
	CHECK(lOp.mutate(lIndividual, lContext));
	// The holder is then kept by the next init().
	lOp.init(*lSystem);
	CHECK(lOp.mutate(lIndividual, lContext));

	Beagle::CMA::MutationCMAFltVecOp lOther;
	Beagle::System::Handle           lOtherSystem = mutationSystem(lOther, false);
	lOtherSystem->addComponent(new Beagle::Component("CMAHolder"));
	lOther.init(*lOtherSystem);
	lContext.setSystemHandle(lOtherSystem);
	CHECK_THROWS_WITH_AS(lOther.mutate(lIndividual, lContext), doctest::Contains("CMAHolder"), Beagle::RunTimeException);
}

TEST_CASE("CMA-ES mutation uses the holder kept by init() only with contexts of that System")
{
	// An operator shared between Systems (or reused for another run) must not
	// mutate with the strategy of the System it was initialized with.
	Beagle::CMA::MutationCMAFltVecOp lOp;
	Beagle::System::Handle           lSystemA = mutationSystem(lOp, true);
	Beagle::CMA::MutationCMAFltVecOp lOtherOp;
	Beagle::System::Handle           lSystemB = mutationSystem(lOtherOp, true);
	Beagle::CMA::CMAHolder::Handle   lHolderA =
		Beagle::castHandleT<Beagle::CMA::CMAHolder>(lSystemA->getComponent("CMAHolder"));
	Beagle::CMA::CMAHolder::Handle lHolderB =
		Beagle::castHandleT<Beagle::CMA::CMAHolder>(lSystemB->getComponent("CMAHolder"));
	(*lHolderA)[0].initialize(2, 0.5);
	Beagle::Individual lIndividual;
	lIndividual.push_back(new Beagle::FltVec::FloatVector(2, 0.0));
	Beagle::Context lContextB;
	lContextB.setSystemHandle(lSystemB);
	lContextB.setDemeIndex(0);
	// System B has no entry for deme 0: A's must not be used.
	CHECK_THROWS_WITH_AS(lOp.mutate(lIndividual, lContextB), doctest::Contains("not found in CMA holder"), Beagle::RunTimeException);
	// With B's entry, the step is B's: sigma 0 there leaves the vector unchanged.
	(*lHolderB)[0].initialize(2, 0.0);
	CHECK(lOp.mutate(lIndividual, lContextB));
	const Beagle::FltVec::FloatVector& lVector = Beagle::castObjectT<const Beagle::FltVec::FloatVector&>(*lIndividual[0]);
	CHECK(lVector[0] == 0.0);
	CHECK(lVector[1] == 0.0);
	// With A's context, A's holder (sigma 0.5) moves it.
	Beagle::Context lContextA;
	lContextA.setSystemHandle(lSystemA);
	lContextA.setDemeIndex(0);
	CHECK(lOp.mutate(lIndividual, lContextA));
	CHECK(((lVector[0] != 0.0) || (lVector[1] != 0.0)));
}
