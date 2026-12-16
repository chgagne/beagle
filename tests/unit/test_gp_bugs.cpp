// Regression tests for bugs found in the GP, STGP and LinGP modules during the
// Phase 10 review (ledger IDs in each test name).

#include "doctest.h"

#include "Beagle/Core.hpp"
#include "Beagle/GP.hpp"

#include <sstream>
#include <string>

namespace
{

Beagle::XML::ConstIterator parseText(Beagle::XML::Document& ioDocument, const std::string& inText)
{
	std::istringstream lISS(inText);
	ioDocument.parse(lISS, "test");
	return ioDocument.getFirstDataTag();
}

} // namespace

TEST_CASE("gp-05: FitnessKoza::copy keeps the Koza measures")
{
	Beagle::System          lSystem;
	Beagle::GP::FitnessKoza lOriginal(0.5f, 0.25f, 3.0f, 4.0f, 7);
	Beagle::GP::FitnessKoza lCopy;
	Beagle::Member&         lCopyMember = lCopy;
	lCopyMember.copy(lOriginal, lSystem);
	CHECK(lCopy.getNormalizedFitness() == doctest::Approx(0.5));
	CHECK(lCopy.getAdjustedFitness() == doctest::Approx(0.25));
	CHECK(lCopy.getStandardizedFitness() == doctest::Approx(3.0));
	CHECK(lCopy.getRawFitness() == doctest::Approx(4.0));
	CHECK(lCopy.getHits() == 7);
	CHECK(lCopy.isValid());
}

TEST_CASE("gp-06: FitnessKoza::read marks a valid fitness as valid")
{
	Beagle::XML::Document      lDocument;
	Beagle::XML::ConstIterator lRoot = parseText(
		lDocument,
		"<Fitness type=\"GP-FitnessKoza\" valid=\"yes\"><Normalized>0.5</Normalized><Adjusted>0.25</Adjusted>"
		"<Standardized>3</Standardized><Raw>4</Raw><Hits>7</Hits></Fitness>");
	Beagle::GP::FitnessKoza lFitness;
	CHECK_FALSE(lFitness.isValid());
	lFitness.read(lRoot);
	CHECK(lFitness.isValid());
	CHECK(lFitness.getNormalizedFitness() == doctest::Approx(0.5));
	CHECK(lFitness.getHits() == 7);
}
