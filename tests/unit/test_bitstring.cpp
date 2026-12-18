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

#include <set>
#include <string>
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
