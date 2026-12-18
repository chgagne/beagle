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

// legacy_spambase: load the spambase milestone written by the 4.0-alpha (PACC XML)
// code, tests/data/legacy/spambase-gen3.obm.gz, through Beagle::XML.
//
// Before 4.0, spambase named its two Bool tokens "0" and "1", so the milestone holds
// <GP-Primitive name="0"/> entries and <0/>, <1/> elements in the trees. They are not
// valid XML names: Beagle::XML pre-processes them on read (decision X5), and spambase
// now names the tokens FALSE and TRUE, with "0" and "1" declared as aliases
// (GP::PrimitiveSet::addAlias()). This program builds the spambase primitive set as
// SpambaseMain.cpp does, then reads the primitive super set and every individual's tree
// of the milestone, and checks that each legacy token resolves to FALSE or TRUE.
//
// It loads rather than restarts. Restarting spambase from that milestone stopped in
// DataSetClassification::readWithSystem, also with the 4.0-alpha code, on the empty
// <Data id="0"/> entries made from the blank lines at the end of spambase.data; an
// empty <Data/> now reads as an entry without values (R3-1), and the restart works,
// but that is not an XML matter.
//
// Usage: legacy_spambase_load <spambase-gen3.obm.gz>. Exit 0 on success.

#include "Beagle/GP.hpp"
#include "Beagle/STGP.hpp"
#include "gzstream.h"

#include "EphemeralPercent.hpp"
#include "EqualTo.hpp"
#include "IfThenElse.hpp"
#include "LessThan.hpp"

#include <iostream>
#include <string>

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

// Count the elements named inName in the subtree of inNode (inNode included).
unsigned int countElements(XML::ConstIterator inNode, const std::string& inName)
{
	unsigned int lCount = 0;
	if((inNode->getType() == XML::eData) && (inNode->getValue() == inName)) ++lCount;
	for(XML::ConstIterator lChild = inNode->getFirstChild(); lChild; ++lChild) {
		lCount += countElements(lChild, inName);
	}
	return lCount;
}

}

int main(int argc, char* argv[])
{
	if(argc != 2) {
		std::cerr << "usage: legacy_spambase_load <spambase-gen3.obm.gz>" << std::endl;
		return 2;
	}
	try {
		// The primitive set of SpambaseMain.cpp.
		GP::PrimitiveSet::Handle lSet = new GP::PrimitiveSet(&typeid(Bool));
		lSet->insert(new GP::And);
		lSet->insert(new GP::Or);
		lSet->insert(new GP::Not);
		lSet->insert(new GP::Add);
		lSet->insert(new GP::Subtract);
		lSet->insert(new GP::Multiply);
		lSet->insert(new GP::Divide);
		lSet->insert(new LessThan);
		lSet->insert(new EqualTo);
		lSet->insert(new IfThenElse);
		lSet->insert(new EphemeralPercent);
		lSet->insert(new GP::TokenT<Bool>("FALSE", Bool(false)));
		lSet->insert(new GP::TokenT<Bool>("TRUE", Bool(true)));
		lSet->addAlias("0", "FALSE");
		lSet->addAlias("1", "TRUE");
		for(unsigned int i = 0; i < 57; ++i) {
			lSet->insert(new GP::TokenT<Double>(std::string("IN") + uint2str(i)));
		}
		System::Handle lSystem = new System();
		lSystem->addPackage(new STGP::PackageConstrained(lSet));

		// The milestone, through Beagle::XML (gzip).
		igzstream lStream(argv[1]);
		if(!lStream.good()) {
			std::cerr << "cannot open " << argv[1] << std::endl;
			return 1;
		}
		XML::Document    lDocument(lStream, argv[1]);
		XML::ConstFinder lFinder(lDocument.getFirstDataTag());

		// The primitive set of the file names the tokens "0" and "1".
		XML::ConstIterator lSuperSetTag = lFinder.find("/Beagle/System/GP-PrimitiveSuperSet");
		check(bool(lSuperSetTag), "the milestone has /Beagle/System/GP-PrimitiveSuperSet");
		if(!lSuperSetTag) return 1;
		GP::PrimitiveSuperSet::Handle lSuperSet =
			castHandleT<GP::PrimitiveSuperSet>(lSystem->getComponent("GP-PrimitiveSuperSet"));
		lSuperSet->readWithSystem(lSuperSetTag, *lSystem);
		check(lSuperSet->size() == 1, "one primitive set read");
		GP::PrimitiveSet& lRead = *(*lSuperSet)[0];
		check(lRead.size() == lSet->size(), "the primitive set read has every primitive");
		check(lRead.getPrimitiveByName("FALSE") != NULL, "legacy primitive '0' read as FALSE");
		check(lRead.getPrimitiveByName("TRUE") != NULL, "legacy primitive '1' read as TRUE");

		// Every individual's tree.
		GP::Context::Handle lContext = castHandleT<GP::Context>(
			castHandleT<Context::Alloc>(lSystem->getFactory().getConceptAllocator("Context"))->allocate());
		lContext->setSystemHandle(lSystem);
		unsigned int lTrees = 0, lLegacyTokens = 0, lTokensRead = 0;
		for(XML::ConstIterator lIndividual = lFinder.find("//Individual"); lIndividual; lIndividual = lFinder.findNext()) {
			for(XML::ConstIterator lChild = lIndividual->getFirstChild(); lChild; ++lChild) {
				if((lChild->getType() != XML::eData) || (lChild->getValue() != "Genotype")) continue;
				GP::Tree::Handle lTree = new GP::Tree;
				lTree->readWithContext(lChild, *lContext);
				check(lTree->size() == str2uint(lChild->getAttribute("size")), "tree size matches its 'size' attribute");
				lLegacyTokens += countElements(lChild, "0") + countElements(lChild, "1");
				for(unsigned int i = 0; i < lTree->size(); ++i) {
					const std::string& lName = (*lTree)[i].mPrimitive->getName();
					if((lName == "FALSE") || (lName == "TRUE")) ++lTokensRead;
				}
				++lTrees;
			}
		}
		check(lTrees > 0, "trees were read");
		check(lLegacyTokens > 0, "the milestone holds <0/> and <1/> elements");
		check(lTokensRead == lLegacyTokens, "every <0/> and <1/> was read as FALSE or TRUE");
		std::cout << lTrees << " trees read; " << lLegacyTokens << " legacy tokens, "
		          << lTokensRead << " read as FALSE/TRUE" << std::endl;
	} catch(Exception& inException) {
		std::cerr << "FAILED: " << inException.what() << std::endl;
		return 1;
	} catch(std::exception& inException) {
		std::cerr << "FAILED: " << inException.what() << std::endl;
		return 1;
	}
	return (gFailures == 0) ? 0 : 1;
}
