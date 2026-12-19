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

// BitStr::BitString::swap exchanges two bits (it used to call itself forever),
// and the one-point crossover of several genotypes.

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/BitStr.hpp"
#include "Beagle/EC.hpp"

#include <cstring>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

TEST_CASE("BitString::swap exchanges two bits")
{
	// Sized by the constructor (compiled in the library): an inlined vector<bool>::resize
	// here triggers a gcc 13 -Warray-bounds false positive at -O2.
	Beagle::BitStr::BitString lBits(4);
	lBits[0] = true;
	lBits[1] = false;
	lBits[2] = false;
	lBits[3] = true;

	lBits.swap(0, 1);
	CHECK(lBits[0] == false);
	CHECK(lBits[1] == true);
	CHECK(lBits[2] == false);
	CHECK(lBits[3] == true);

	lBits.swap(2, 2);
	CHECK(lBits[0] == false);
	CHECK(lBits[1] == true);
	CHECK(lBits[2] == false);
	CHECK(lBits[3] == true);
}

namespace
{

// An individual of two genotypes of three bits each, all equal to inBit.
Beagle::Individual::Handle twoGenotypes(bool inBit)
{
	Beagle::Individual::Handle lIndividual = new Beagle::Individual;
	for(unsigned int i = 0; i < 2; ++i) lIndividual->push_back(new Beagle::BitStr::BitString(3, inBit));
	return lIndividual;
}

// The bits of an individual's genotypes, concatenated, as a string of 0 and 1.
std::string concatenated(const Beagle::Individual& inIndividual)
{
	std::string lBits;
	for(unsigned int i = 0; i < inIndividual.size(); ++i) {
		const Beagle::BitStr::BitString& lGenotype =
			Beagle::castObjectT<const Beagle::BitStr::BitString&>(*inIndividual[i]);
		for(unsigned int j = 0; j < lGenotype.size(); ++j) lBits += lGenotype[j] ? '1' : '0';
	}
	return lBits;
}

} // namespace

TEST_CASE("One-point crossover of several genotypes cuts their concatenation")
{
	// Only the genotype holding the cut was crossed, and a cut on a boundary
	// between genotypes exchanged nothing (ledger ec-12). Parents 000|000 and
	// 111|111 must give 1^c 0^(6-c) and 0^c 1^(6-c) for a cut c in [1, 5].
	Beagle::System::Handle lSystem = new Beagle::System;
	lSystem->addPackage(new Beagle::Package);
	lSystem->addPackage(new Beagle::EC::Package);
	lSystem->addPackage(new Beagle::BitStr::Package(3));
	std::vector<std::string> lStore = {"test_bitstring", "-OBlg.console.level=0", "-OBlg.file.name="};
	std::vector<char*>       lArgv;
	for(std::string& lArg : lStore) lArgv.push_back(&lArg[0]);
	lArgv.push_back(nullptr);
	lSystem->initialize((int)lStore.size(), lArgv.data());
	Beagle::Context lContext;
	lContext.setSystemHandle(lSystem);

	Beagle::BitStr::CrossoverOnePointOp lOp;
	std::set<unsigned int>              lCuts;
	for(unsigned int lRun = 0; lRun < 200; ++lRun) {
		Beagle::Individual::Handle lIndiv1 = twoGenotypes(false);
		Beagle::Individual::Handle lIndiv2 = twoGenotypes(true);
		REQUIRE(lOp.mate(*lIndiv1, lContext, *lIndiv2, lContext));
		const std::string  lBits1 = concatenated(*lIndiv1);
		const std::string  lBits2 = concatenated(*lIndiv2);
		const unsigned int lCut = (unsigned int)lBits1.find('0');
		REQUIRE(lCut >= 1);
		REQUIRE(lCut <= 5);
		CHECK(lBits1 == std::string(lCut, '1') + std::string(6 - lCut, '0'));
		CHECK(lBits2 == std::string(lCut, '0') + std::string(6 - lCut, '1'));
		lCuts.insert(lCut);
	}
	CHECK(lCuts.size() == 5);
}

TEST_CASE("BitString::decode and decodeGray check the keys and the length in every build")
{
	// [BitStr-FltVec] The checks ran in Debug builds only; Release read past
	// the end of the bits, or divided by a wrong range.
	Beagle::BitStr::BitString                    lBits(8, true);
	Beagle::BitStr::BitString::DecodingKeyVector lKeys(2, Beagle::BitStr::BitString::DecodingKey(0.0, 1.0, 4));
	std::vector<double>                          lValues;
	lBits.decode(lKeys, lValues);
	CHECK(lValues == std::vector<double>({1.0, 1.0}));

	Beagle::BitStr::BitString lShort(6, true);
	CHECK_THROWS_AS(lShort.decode(lKeys, lValues), Beagle::RunTimeException);
	CHECK_THROWS_AS(lShort.decodeGray(lKeys, lValues), Beagle::RunTimeException);

	Beagle::BitStr::BitString::DecodingKeyVector lBadBounds(2, Beagle::BitStr::BitString::DecodingKey(1.0, 1.0, 4));
	CHECK_THROWS_AS(lBits.decode(lBadBounds, lValues), Beagle::RunTimeException);
	Beagle::BitStr::BitString                    lLong(64, true);
	Beagle::BitStr::BitString::DecodingKeyVector lTooWide(1, Beagle::BitStr::BitString::DecodingKey(0.0, 1.0, 64));
	CHECK_THROWS_AS(lLong.decode(lTooWide, lValues), Beagle::RunTimeException);
}

namespace
{

// Exposes the protected static decoders of 4.0.0 (convertGray2Bin, then
// convertBin2Dec), the reference for decode() and decodeGray().
struct ReferenceDecoder : public Beagle::BitStr::BitString
{
	using Beagle::BitStr::BitString::convertBin2Dec;
	using Beagle::BitStr::BitString::convertGray2Bin;
};

// decode() as computed in 4.0.0: the key checks, then convertBin2Dec().
std::vector<double> referenceDecode(const Beagle::BitStr::BitString::DecodingKeyVector& inKeys,
                                    const Beagle::BitStr::BitString&                    inBits)
{
	std::vector<double> lValues;
	ReferenceDecoder::convertBin2Dec(inKeys, inBits, lValues);
	return lValues;
}

// decodeGray() as computed in 4.0.0: convertGray2Bin() into a temporary, then convertBin2Dec().
std::vector<double> referenceDecodeGray(const Beagle::BitStr::BitString::DecodingKeyVector& inKeys,
                                        const Beagle::BitStr::BitString&                    inBits)
{
	std::vector<bool>   lBinary;
	std::vector<double> lValues;
	ReferenceDecoder::convertGray2Bin(inKeys, inBits, lBinary);
	ReferenceDecoder::convertBin2Dec(inKeys, lBinary, lValues);
	return lValues;
}

// The message of the RunTimeException thrown by inCall, or an empty string.
template <class Call>
std::string thrownMessage(Call inCall)
{
	try {
		inCall();
	} catch(Beagle::RunTimeException& inException) {
		return inException.getMessage();
	}
	return std::string();
}

} // namespace

TEST_CASE("BitString::decode and decodeGray give the values of the 4.0.0 decoders")
{
	// [V1] decodeGray() and decode() decode in one pass, without a temporary
	// vector; the values must stay bit-identical to convertGray2Bin() followed by
	// convertBin2Dec(). Random strings, 1 to 5 keys, 1 to 40 bits per key (and
	// the extremes 1 and 63), bounds of either sign.
	std::mt19937                           lRandom(20261219u);
	std::uniform_int_distribution<int>     lNbKeys(1, 5);
	std::uniform_int_distribution<int>     lNbBits(1, 40);
	std::uniform_real_distribution<double> lBound(-500.0, 500.0);
	std::bernoulli_distribution            lCoin(0.5);
	unsigned int                           lNbCompared = 0;
	for(unsigned int lTrial = 0; lTrial < 2000; ++lTrial) {
		Beagle::BitStr::BitString::DecodingKeyVector lKeys(lNbKeys(lRandom));
		unsigned int                                 lTotal = 0;
		for(unsigned int i = 0; i < lKeys.size(); ++i) {
			double lLower = lBound(lRandom);
			double lUpper = lBound(lRandom);
			if(lLower == lUpper) lUpper += 1.0;
			if(lLower > lUpper) std::swap(lLower, lUpper);
			unsigned int lEncoding = (unsigned int)lNbBits(lRandom);
			if(lTrial % 50 == 0) lEncoding = 63;
			if(lTrial % 50 == 1) lEncoding = 1;
			lKeys[i] = Beagle::BitStr::BitString::DecodingKey(lLower, lUpper, lEncoding);
			lTotal += lEncoding;
		}
		Beagle::BitStr::BitString lBits(lTotal);
		for(unsigned int i = 0; i < lTotal; ++i) lBits[i] = lCoin(lRandom);
		if(lTrial % 7 == 0) lBits.assign(lTotal, true);
		if(lTrial % 7 == 1) lBits.assign(lTotal, false);

		std::vector<double> lValues(3, -1.0);
		lBits.decode(lKeys, lValues);
		REQUIRE(lValues.size() == lKeys.size());
		const std::vector<double> lExpected = referenceDecode(lKeys, lBits);
		for(unsigned int i = 0; i < lKeys.size(); ++i) {
			// Bit-identical, not approximately equal.
			CHECK(std::memcmp(&lValues[i], &lExpected[i], sizeof(double)) == 0);
		}

		std::vector<double> lGrayValues(7, -1.0);
		lBits.decodeGray(lKeys, lGrayValues);
		REQUIRE(lGrayValues.size() == lKeys.size());
		const std::vector<double> lGrayExpected = referenceDecodeGray(lKeys, lBits);
		for(unsigned int i = 0; i < lKeys.size(); ++i) {
			CHECK(std::memcmp(&lGrayValues[i], &lGrayExpected[i], sizeof(double)) == 0);
		}
		lNbCompared += (unsigned int)lKeys.size();
	}
	CHECK(lNbCompared > 5000);

	// The worked example of the class description.
	Beagle::BitStr::BitString lExample(6);
	lExample[0] = true;
	lExample[2] = true;
	lExample[4] = true;
	lExample[5] = true;
	Beagle::BitStr::BitString::DecodingKeyVector lExampleKeys;
	lExampleKeys.push_back(Beagle::BitStr::BitString::DecodingKey(0.0, 7.0, 3));
	lExampleKeys.push_back(Beagle::BitStr::BitString::DecodingKey(-1.0, 1.0, 3));
	std::vector<double> lValues;
	lExample.decode(lExampleKeys, lValues);
	CHECK(lValues[0] == 5.0);
	CHECK(lValues[1] == doctest::Approx(-1.0 + 3.0 / 7.0 * 2.0));
	lExample.decodeGray(lExampleKeys, lValues);
	CHECK(lValues[0] == 6.0);
	CHECK(lValues[1] == doctest::Approx(-1.0 + 2.0 / 7.0 * 2.0));
}

TEST_CASE("BitString::decode and decodeGray throw the 4.0.0 exceptions for invalid keys")
{
	using Key = Beagle::BitStr::BitString::DecodingKey;
	using Keys = Beagle::BitStr::BitString::DecodingKeyVector;
	std::vector<double> lValues;

	// Invalid keys whose lengths still cover the string: the message is the one
	// of convertBin2Dec(), naming the first invalid key.
	const std::vector<Keys> lInvalid = {
		Keys{Key(0.0, 1.0, 4), Key(2.0, 2.0, 4)},
		Keys{Key(3.0, -3.0, 4), Key(0.0, 1.0, 4)},
		Keys{Key(0.0, 1.0, 8), Key(0.0, 1.0, 0)},
		Keys{Key(0.0, 1.0, 0), Key(5.0, 1.0, 8)},
	};
	for(const Keys& lKeys : lInvalid) {
		Beagle::BitStr::BitString lBits(8, true);
		const std::string         lExpected = thrownMessage([&]() { referenceDecode(lKeys, lBits); });
		REQUIRE(lExpected.find("convertBin2Dec") != std::string::npos);
		CHECK(thrownMessage([&]() { lBits.decode(lKeys, lValues); }) == lExpected);
		CHECK(thrownMessage([&]() { lBits.decodeGray(lKeys, lValues); }) == lExpected);
	}
	Beagle::BitStr::BitString lLong(64, true);
	const Keys                lTooWide{Key(0.0, 1.0, 64)};
	const std::string         lTooWideMessage = thrownMessage([&]() { referenceDecode(lTooWide, lLong); });
	CHECK(lTooWideMessage.find("[1,63]") != std::string::npos);
	CHECK(thrownMessage([&]() { lLong.decode(lTooWide, lValues); }) == lTooWideMessage);
	CHECK(thrownMessage([&]() { lLong.decodeGray(lTooWide, lValues); }) == lTooWideMessage);

	// A length mismatch is reported before the keys are checked.
	Beagle::BitStr::BitString lShort(6, true);
	const Keys                lBadAndLong{Key(1.0, 0.0, 4), Key(0.0, 1.0, 4)};
	CHECK(thrownMessage([&]() { lShort.decode(lBadAndLong, lValues); }) ==
	      "In BitStr::BitString::decode(): The total number of bits specified by the encoding keys (8) "
	      "is different from the number of bits of the genotype string (6) !");
	CHECK(thrownMessage([&]() { lShort.decodeGray(lBadAndLong, lValues); }) ==
	      "In BitStr::BitString::decodeGray(): the total number of bits specified by the encoding keys (8) "
	      "is different from the number of bits of the genotype string (6)!");
}
