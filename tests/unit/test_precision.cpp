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

// Doubles written to XML read back exactly (rulings, section 1; ledger coreA-02,
// coreB-08, vectors-05, es-emo-12, ec-13). Every writer of a value that a
// milestone restores uses std::numeric_limits<T>::max_digits10 significant digits
// (17 for double, 9 for float), the fewest that give back the same value. Up to
// this change they wrote 6 (WrapperT, ArrayT, FloatVector, PairVector), 12
// (FitnessSimple, FitnessMultiObj, the regression targets) or 15 (Vector, Matrix),
// and a restarted run continued from rounded values.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/EC.hpp"
#include "Beagle/EMO.hpp"
#include "Beagle/FltVec.hpp"
#include "Beagle/SAES.hpp"

#include <cfloat>
#include <cmath>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace
{

// Values that 6, 12 or 15 significant digits do not all give back (0.1 has a
// 17-digit text, DBL_MAX overflows at 15 digits).
const std::vector<double> gValues = {0.1, 1.0 / 3.0, 3.168912345678901, -2.718281828459045e-7,
                                     1.0e300 / 7.0, 0.30000000000000004, DBL_MAX, -DBL_MIN};

// The text inObject writes (Object::write, without indentation).
std::string written(const Beagle::Object& inObject)
{
	std::ostringstream lOSS;
	{
		Beagle::XML::Streamer lStreamer(lOSS, 0);
		lStreamer.openTag("V", false);
		inObject.write(lStreamer, false);
		lStreamer.closeTag();
	}
	return lOSS.str();
}

// Parse inText and return the document (the caller keeps it alive).
Beagle::XML::ConstIterator parse(Beagle::XML::Document& ioDocument, const std::string& inText)
{
	std::istringstream lISS(inText);
	ioDocument.parse(lISS, "test");
	return ioDocument.getFirstDataTag();
}

// Write inObject inside <V> and read it back into outObject with read().
void roundTrip(const Beagle::Object& inObject, Beagle::Object& outObject)
{
	Beagle::XML::Document lDocument;
	outObject.read(parse(lDocument, written(inObject))->getFirstChild());
}

} // namespace

TEST_CASE("Double and Float write max_digits10 digits and read back exactly")
{
	CHECK(written(Beagle::Double(0.1)) == "<V>0.10000000000000001</V>");
	CHECK(written(Beagle::Float(0.1f)) == "<V>0.100000001</V>");
	CHECK(written(Beagle::Double(0.5)) == "<V>0.5</V>");
	for(double lValue : gValues) {
		CAPTURE(lValue);
		Beagle::Double lRead;
		roundTrip(Beagle::Double(lValue), lRead);
		CHECK(lRead.getWrappedValue() == lValue);
		if((std::fabs(lValue) < FLT_MAX) && (std::fabs(lValue) > FLT_MIN)) {
			const float   lFloat = float(lValue);
			Beagle::Float lReadFloat;
			roundTrip(Beagle::Float(lFloat), lReadFloat);
			CHECK(lReadFloat.getWrappedValue() == lFloat);
		}
	}
	// Integers are not affected.
	CHECK(written(Beagle::UInt(123456789)) == "<V>123456789</V>");
}

TEST_CASE("DoubleArray and FloatArray read back exactly")
{
	Beagle::DoubleArray lArray;
	lArray.assign(gValues.begin(), gValues.end());
	Beagle::DoubleArray lRead;
	roundTrip(lArray, lRead);
	CHECK(std::vector<double>(lRead) == std::vector<double>(lArray));

	Beagle::FloatArray lFloats(3);
	lFloats[0] = 0.1f;
	lFloats[1] = 1.0f / 3.0f;
	lFloats[2] = -FLT_MAX;
	Beagle::FloatArray lReadFloats;
	roundTrip(lFloats, lReadFloats);
	CHECK(std::vector<float>(lReadFloats) == std::vector<float>(lFloats));
}

TEST_CASE("Vector and Matrix read back exactly")
{
	Beagle::Vector lVector(gValues.size());
	for(unsigned int i = 0; i < gValues.size(); ++i) lVector.eigen()[i] = gValues[i];
	Beagle::Vector lReadVector;
	roundTrip(lVector, lReadVector);
	CHECK(lReadVector.eigen() == lVector.eigen());
	CHECK(lVector.serialize().find("0.10000000000000001;") == 0);

	Beagle::Matrix lMatrix(2, 4);
	for(unsigned int k = 0; k < 8; ++k) lMatrix.eigen()(k / 4, k % 4) = gValues[k];
	Beagle::Matrix lReadMatrix;
	roundTrip(lMatrix, lReadMatrix);
	CHECK(lReadMatrix.eigen() == lMatrix.eigen());
}

TEST_CASE("FloatVector and PairVector read back exactly")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	Beagle::Context        lContext;
	lContext.setSystemHandle(lSystem);

	Beagle::FltVec::FloatVector lFloats(gValues.size());
	for(unsigned int i = 0; i < gValues.size(); ++i) lFloats[i] = gValues[i];
	Beagle::FltVec::FloatVector lReadFloats;
	{
		Beagle::XML::Document lDocument;
		std::ostringstream    lOSS;
		{
			Beagle::XML::Streamer lStreamer(lOSS);
			lFloats.write(lStreamer, false);
		}
		lReadFloats.readWithContext(parse(lDocument, lOSS.str()), lContext);
	}
	CHECK(std::vector<double>(lReadFloats) == std::vector<double>(lFloats));

	// DBL_MAX included: PairVector::readWithContext took it for a missing number
	// before R3-3.
	Beagle::SAES::PairVector lPairs(gValues.size());
	for(unsigned int i = 0; i < gValues.size(); ++i) {
		lPairs[i].mValue = gValues[i];
		lPairs[i].mStrategy = gValues[gValues.size() - 1 - i];
	}
	Beagle::SAES::PairVector lReadPairs;
	{
		Beagle::XML::Document lDocument;
		std::ostringstream    lOSS;
		{
			Beagle::XML::Streamer lStreamer(lOSS);
			lPairs.write(lStreamer, false);
		}
		lReadPairs.readWithContext(parse(lDocument, lOSS.str()), lContext);
	}
	REQUIRE(lReadPairs.size() == lPairs.size());
	for(unsigned int i = 0; i < lPairs.size(); ++i) {
		CAPTURE(i);
		CHECK(lReadPairs[i].mValue == lPairs[i].mValue);
		CHECK(lReadPairs[i].mStrategy == lPairs[i].mStrategy);
	}

	// R3-3: a missing or malformed number is still rejected, by the stream state.
	for(const char* lText : {"(1,)", "(,2)", "(1,2)/(x,3)", "(1,2", "(1;2)"}) {
		CAPTURE(lText);
		Beagle::XML::Document    lDocument;
		Beagle::SAES::PairVector lBad;
		bool                     lThrown = false;
		try {
			lBad.readWithContext(parse(lDocument, std::string("<Genotype>") + lText + "</Genotype>"), lContext);
		} catch(Beagle::IOException&) {
			lThrown = true;
		}
		CHECK(lThrown);
	}
}

TEST_CASE("FitnessSimple and FitnessMultiObj read back exactly")
{
	Beagle::System::Handle lSystem = new Beagle::System;
	Beagle::Context        lContext;
	lContext.setSystemHandle(lSystem);

	for(double lValue : gValues) {
		CAPTURE(lValue);
		Beagle::EC::FitnessSimple lFitness(lValue);
		std::ostringstream        lOSS;
		{
			Beagle::XML::Streamer lStreamer(lOSS);
			lFitness.write(lStreamer, false);
		}
		Beagle::XML::Document     lDocument;
		Beagle::EC::FitnessSimple lRead;
		lRead.readWithContext(parse(lDocument, lOSS.str()), lContext);
		CHECK(lRead.getValue() == lValue);
	}

	Beagle::EMO::FitnessMultiObj lMulti(gValues.size());
	for(unsigned int i = 0; i < gValues.size(); ++i) lMulti[i] = gValues[i];
	std::ostringstream lOSS;
	{
		Beagle::XML::Streamer lStreamer(lOSS);
		lMulti.write(lStreamer, false);
	}
	Beagle::XML::Document        lDocument;
	Beagle::EMO::FitnessMultiObj lReadMulti;
	lReadMulti.readWithContext(parse(lDocument, lOSS.str()), lContext);
	CHECK(std::vector<double>(lReadMulti) == std::vector<double>(lMulti));
}

TEST_CASE("DataSetRegression reads back the same targets and inputs")
{
	// coreB-08: the targets were written with 12 digits and the inputs with 15,
	// so a restarted symbolic regression evaluated rounded data.
	Beagle::System::Handle    lSystem = new Beagle::System;
	Beagle::DataSetRegression lData;
	lData.resize(3);
	for(unsigned int i = 0; i < 3; ++i) {
		lData[i].first = gValues[i];
		lData[i].second = Beagle::Vector(2);
		lData[i].second.eigen()[0] = gValues[i + 3];
		lData[i].second.eigen()[1] = gValues[i + 4];
	}
	std::ostringstream lOSS;
	{
		Beagle::XML::Streamer lStreamer(lOSS);
		lData.write(lStreamer, false);
	}
	Beagle::XML::Document     lDocument;
	Beagle::DataSetRegression lRead;
	lRead.readWithSystem(parse(lDocument, lOSS.str()), *lSystem);
	REQUIRE(lRead.size() == 3);
	for(unsigned int i = 0; i < 3; ++i) {
		CAPTURE(i);
		CHECK(lRead[i].first == lData[i].first);
		CHECK(lRead[i].second.eigen() == lData[i].second.eigen());
	}
}
