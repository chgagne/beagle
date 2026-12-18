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

// legacy_maxfctfloat-cmaes_load: read the CMA-ES strategy values of the
// maxfctfloat-cmaes milestone written by the 4.0-alpha (PACC Math) code,
// tests/data/legacy/maxfctfloat-cmaes-gen3.obm.gz, into Beagle::Matrix and
// Beagle::Vector (Eigen since 4.0), and check that they equal the file's values to
// the written precision: each value read is the strtod of the token in the file,
// and writing the matrix or vector back gives text that reads as the same values.
// (Up to 4.0.0-alpha2 the text written back was the file's text, 15 significant
// digits; values are now written with 17, so that they read back exactly.)
//
// The continuation of that milestone is no longer compared with a recorded one:
// the eigen decomposition changed (Eigen's SelfAdjointEigenSolver; decision E1),
// so the trajectory differs. legacy_maxfctfloat-cmaes checks that the restart runs.
//
// Usage: legacy_cma_load <maxfctfloat-cmaes-gen3.obm.gz>. Exit 0 on success.

#include "Beagle/CMA.hpp"
#include "gzstream.h"

#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace Beagle;

namespace
{

int gFailures = 0;

void check(bool inCondition, const std::string& inWhat)
{
	if(!inCondition) {
		std::cerr << "FAILED: " << inWhat << std::endl;
		++gFailures;
	}
}

// The numbers of a matrix or vector text, in order (separators ',', ';' and white space).
std::vector<double> numbers(const std::string& inText)
{
	std::string lText = inText;
	for(std::string::size_type i = 0; i < lText.size(); ++i) {
		if((lText[i] == ',') || (lText[i] == ';')) lText[i] = ' ';
	}
	std::istringstream  lISS(lText);
	std::vector<double> lValues;
	std::string         lToken;
	while(lISS >> lToken) lValues.push_back(std::strtod(lToken.c_str(), 0));
	return lValues;
}

// The values of a matrix, row by row.
std::vector<double> values(const Eigen::MatrixXd& inMatrix)
{
	std::vector<double> lValues;
	for(Eigen::Index i = 0; i < inMatrix.rows(); ++i) {
		for(Eigen::Index j = 0; j < inMatrix.cols(); ++j) lValues.push_back(inMatrix(i, j));
	}
	return lValues;
}

// Check the object read from inTag (a Beagle::Matrix or Beagle::Vector) against the file.
void checkValues(const std::string& inName, XML::ConstIterator inTag,
                 const std::vector<double>& inRead, const std::string& inWritten)
{
	check(bool(inTag) && bool(inTag->getFirstChild()), inName + " is in the milestone");
	if(!inTag || !inTag->getFirstChild()) return;
	const std::string& lFileText = inTag->getFirstChild()->getValue();
	check(inRead == numbers(lFileText), inName + " read equals the file's values");
	check(inRead == numbers(inWritten), inName + " written back reads as the same values");
}

}

int main(int argc, char* argv[])
{
	if(argc != 2) {
		std::cerr << "usage: legacy_cma_load <maxfctfloat-cmaes-gen3.obm.gz>" << std::endl;
		return 2;
	}
	try {
		System::Handle lSystem = new System();
		igzstream      lStream(argv[1]);
		if(!lStream.good()) {
			std::cerr << "cannot open " << argv[1] << std::endl;
			return 1;
		}
		XML::Document      lDocument(lStream, argv[1]);
		XML::ConstFinder   lFinder(lDocument.getFirstDataTag());
		XML::ConstIterator lHolderTag = lFinder.find("/Beagle/System/CMAHolder");
		check(bool(lHolderTag), "the milestone has /Beagle/System/CMAHolder");
		if(!lHolderTag) return 1;

		CMA::CMAHolder lHolder;
		lHolder.readWithSystem(lHolderTag, *lSystem);
		check(lHolder.size() == 1, "one set of CMA values read");
		if(lHolder.size() != 1) return 1;
		const CMA::CMAValues& lValues = lHolder.begin()->second;
		check(lValues.mB.eigen().rows() == 5 && lValues.mB.eigen().cols() == 5, "B is 5x5");
		check(lValues.mD.eigen().size() == 5, "D has 5 values");

		XML::ConstIterator lValuesTag = lHolderTag->getFirstChild();
		while(lValuesTag && ((lValuesTag->getType() != XML::eData) || (lValuesTag->getValue() != "CMAValues"))) ++lValuesTag;
		check(bool(lValuesTag), "the milestone has CMAHolder/CMAValues");
		if(!lValuesTag) return 1;
		const char* lNames[5] = {"B", "D", "PC", "PS", "Xmean"};
		for(unsigned int k = 0; k < 5; ++k) {
			const std::string  lName = lNames[k];
			XML::ConstIterator lTag = lValuesTag->getFirstChild();
			while(lTag && ((lTag->getType() != XML::eData) || (lTag->getValue() != lName))) ++lTag;
			if(lName == "B") {
				checkValues(lName, lTag, values(lValues.mB.eigen()), lValues.mB.serialize());
			} else {
				const Vector& lVector = (lName == "D") ? lValues.mD : (lName == "PC") ? lValues.mPC
					: (lName == "PS")                                                 ? lValues.mPS
																					  : lValues.mXmean;
				checkValues(lName, lTag, values(lVector.eigen()), lVector.serialize());
			}
		}

		// B was written by PACC's eigen decomposition: orthonormal to the written precision.
		const Eigen::MatrixXd& lB = lValues.mB.eigen();
		const double           lError = ((lB.transpose() * lB) - Eigen::MatrixXd::Identity(5, 5)).cwiseAbs().maxCoeff();
		check(lError < 1e-13, "B read is orthonormal");
		std::cout << "CMA values read: B " << lB.rows() << "x" << lB.cols()
		          << ", |B^T B - I| = " << lError << std::endl;
	} catch(Exception& inException) {
		std::cerr << "FAILED: " << inException.what() << std::endl;
		return 1;
	} catch(std::exception& inException) {
		std::cerr << "FAILED: " << inException.what() << std::endl;
		return 1;
	}
	return (gFailures == 0) ? 0 : 1;
}
