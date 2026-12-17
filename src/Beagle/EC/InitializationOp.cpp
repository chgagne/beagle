/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2026 by Christian Gagne and Marc Parizeau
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
 *  http://vision.gel.ulaval.ca/~cgagne
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   Beagle/EC/InitializationOp.cpp
 *  \brief  Source code of class InitializationOp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/EC.hpp"

#ifdef BEAGLE_HAVE_LIBZ
#include "gzstream.h"
#endif // BEAGLE_HAVE_LIBZ

using namespace Beagle;
using namespace Beagle::EC;

// Doxygen 1.18 does not match the definitions of this file to the class when
// the GP library is in its input (it reports each one as "not declared"), so
// each method is documented with \fn and its definition is hidden from Doxygen
// between \cond and \endcond.

/*!
 *  \fn Beagle::EC::InitializationOp::InitializationOp(std::string inReproProbaName, std::string inName)
 *  \brief Constructs an initialization operator.
 *  \param inReproProbaName Register key of the breeding probability; it can also
 *    be set by the XML attribute `repropb`.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
//! \cond
InitializationOp::InitializationOp(std::string inReproProbaName, std::string inName) :
	Beagle::BreederOp(inName),
	mReproProbaName(inReproProbaName)
{ }
//! \endcond


/*!
 *  \fn Beagle::Individual::Handle Beagle::EC::InitializationOp::breed(Beagle::Individual::Bag& inBreedingPool, Beagle::BreederNode::Handle inChild, Beagle::Context& ioContext)
 *  \brief Creates one new individual, as a breeder.
 *  \param inBreedingPool Breeding pool; ignored.
 *  \param inChild Child node in the breeder tree; ignored (the operator is a leaf).
 *  \param ioContext Evolutionary context; its individual handle is set to the
 *    new individual.
 *  \return Handle to the new individual, with an invalid fitness.
 *
 *  Allocates an individual with the factory's `Individual` concept, calls
 *  initIndividual(), invalidates its fitness and, with a Beagle::History
 *  component, traces the action `initialization`. Seeds are not used.
 */
//! \cond
Individual::Handle InitializationOp::breed(Individual::Bag& /*inBreedingPool*/,
                                           BreederNode::Handle /*inChild*/,
                                           Context& ioContext)
{
	Beagle_StackTraceBeginM();
	const Factory&            lFactory = ioContext.getSystem().getFactory();
	Individual::Alloc::Handle lIndivAlloc =
		castHandleT<Individual::Alloc>(lFactory.getConceptAllocator("Individual"));
	Individual::Handle lNewIndiv = castHandleT<Individual>(lIndivAlloc->allocate());
	initIndividual(*lNewIndiv, ioContext);
	if(lNewIndiv->getFitness() != NULL) lNewIndiv->getFitness()->setInvalid();
	History::Handle lHistory = castHandleT<History>(ioContext.getSystem().haveComponent("History"));
	if(lHistory != NULL) {
		lHistory->incrementHistoryVar(*lNewIndiv);
		lHistory->trace(ioContext, std::vector<HistoryID>(), lNewIndiv, getName(), "initialization");
	}
	ioContext.setIndividualHandle(lNewIndiv);
	return lNewIndiv;
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn double Beagle::EC::InitializationOp::getBreedingProba(Beagle::BreederNode::Handle inChild)
 *  \brief Returns the probability of choosing this operator among its siblings.
 *  \param inChild Child node in the breeder tree; ignored.
 *  \return Value of the breeding probability key (`ec.repro.prob` by default).
 */
//! \cond
double InitializationOp::getBreedingProba(BreederNode::Handle)
{
	Beagle_StackTraceBeginM();
	return mReproductionProba->getWrappedValue();
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::EC::InitializationOp::registerParams(Beagle::System& ioSystem)
 *  \brief Registers the breeding probability, the deme sizes and the seeds file.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers the key given by #mReproProbaName (Double, default 0.1),
 *  `ec.pop.size` (UIntArray, default 100) and `ec.init.seedsfile` (String,
 *  default empty), or takes the existing entries.
 */
//! \cond
void InitializationOp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	BreederOp::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Probability that an individual is reproducted as is, without modification. ";
		lOSS << "This parameter is useful only in selection and initialization operators that ";
		lOSS << "are composing a breeder tree.";
		Register::Description lDescription(
			"Reproduction probability",
			"Double",
			"0.1",
			lOSS.str());
		mReproductionProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mReproProbaName, new Double(0.1), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Number of demes and size of each deme of the population. ";
		lOSS << "The format of an UIntArray is S1,S2,...,Sn, where Si is the ith value. ";
		lOSS << "The size of the UIntArray is the number of demes present in the ";
		lOSS << "vivarium, while each value of the vector is the size of the corresponding ";
		lOSS << "deme.";
		Register::Description lDescription(
			"Vivarium and demes sizes",
			"UIntArray",
			"100",
			lOSS.str());
		mPopSize = castHandleT<UIntArray>(
			ioSystem.getRegister().insertEntry("ec.pop.size", new UIntArray(1, 100), lDescription));
	}
	{
		std::ostringstream lOSS;
		lOSS << "Name of file to use for seeding the evolution ";
		lOSS << "with crafted individual. An empty string means no seeding.";
		Register::Description lDescription(
			"Seeds individual filename",
			"String",
			"",
			lOSS.str());
		mSeedsFile = castHandleT<String>(
			ioSystem.getRegister().insertEntry("ec.init.seedsfile", new String(""), lDescription));
	}
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::EC::InitializationOp::operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext)
 *  \brief Replaces the content of the deme by new individuals.
 *  \param ioDeme Deme to fill; its previous individuals are discarded.
 *  \param ioContext Evolutionary context; its deme index selects the entry of
 *    `ec.pop.size`.
 *
 *  Follows the steps given in the class description.
 */
//! \cond
void InitializationOp::operate(Deme& ioDeme, Context& ioContext)
{
	Beagle_StackTraceBeginM();

#ifndef BEAGLE_NDEBUG
	if(ioContext.getVivariumHandle() != NULL) {
		Beagle_AssertM(mPopSize->size() == ioContext.getVivarium().size());
	}
#endif // BEAGLE_NDEBUG

	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Initializing the ") +
			uint2ordinal(ioContext.getDemeIndex() + 1) + " deme");
	if(!ioDeme.empty()) {
		Beagle_LogBasicM(
			ioContext.getSystem().getLogger(),
			std::string("Warning!  Applying '") + getName() + "' will overwrite the " +
				uint2str(ioDeme.size()) + " individual(s) currently in the deme with newly initialized " +
				"individuals.  If this is not what you desire consider using OversizeOp instead.");
	}
	Beagle_LogTraceM(
		ioContext.getSystem().getLogger(),
		std::string("Resizing the deme from ") +
			uint2str(ioDeme.size()) + " to " +
			uint2str((*mPopSize)[ioContext.getDemeIndex()]) + " individuals");

	const Factory&            lFactory = ioContext.getSystem().getFactory();
	Individual::Alloc::Handle lIndividualAlloc =
		castHandleT<Individual::Alloc>(lFactory.getConceptAllocator("Individual"));
	ioDeme.clear();
	const unsigned int lDemeSize = (*mPopSize)[ioContext.getDemeIndex()];
	for(unsigned int i = 0; i < lDemeSize; ++i) {
		ioDeme.push_back(lIndividualAlloc->allocate());
	}

	unsigned int lSeededIndividuals = 0;
	if(mSeedsFile->getWrappedValue().empty() == false) {
		Beagle_LogInfoM(
			ioContext.getSystem().getLogger(),
			std::string("Reading seeds file '") + mSeedsFile->getWrappedValue() +
				std::string("' to initialize the ") + uint2ordinal(ioContext.getDemeIndex() + 1) +
				std::string(" deme"));
		lSeededIndividuals = readSeeds(mSeedsFile->getWrappedValue(), ioDeme, ioContext);
		Beagle_LogDetailedM(
			ioContext.getSystem().getLogger(),
			uint2str(lSeededIndividuals) + std::string(" individuals read to seed the deme"));
	}

	History::Handle lHistory = castHandleT<History>(ioContext.getSystem().haveComponent("History"));

	Individual::Handle lOldIndividualHandle = ioContext.getIndividualHandle();
	unsigned int       lOldIndividualIndex = ioContext.getIndividualIndex();
	for(unsigned int i = lSeededIndividuals; i < ioDeme.size(); ++i) {
		Beagle_LogVerboseM(
			ioContext.getSystem().getLogger(),
			std::string("Initializing the ") + uint2ordinal(i + 1) + " individual");
		ioContext.setIndividualHandle(ioDeme[i]);
		ioContext.setIndividualIndex(i);
		initIndividual(*ioDeme[i], ioContext);
		if(ioDeme[i]->getFitness() != NULL) {
			ioDeme[i]->getFitness()->setInvalid();
		}
		if(lHistory != NULL) {
			lHistory->incrementHistoryVar(*ioDeme[i]);
			lHistory->trace(ioContext, std::vector<HistoryID>(), ioDeme[i], getName(), "initialization");
		}
	}
	ioContext.setIndividualIndex(lOldIndividualIndex);
	ioContext.setIndividualHandle(lOldIndividualHandle);

	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn unsigned int Beagle::EC::InitializationOp::readSeeds(std::string inFileName, Beagle::Deme& ioDeme, Beagle::Context& ioContext)
 *  \brief Reads seed individuals from a file into the first positions of a deme.
 *  \param inFileName Name of the seeds file. When Beagle is built with zlib, the
 *    file is read through a gzip stream, so it may be compressed.
 *  \param ioDeme Deme whose individuals, already allocated, are overwritten from
 *    index 0; its size is not changed.
 *  \param ioContext Evolutionary context; its individual index and handle are set
 *    to each individual read, then restored.
 *  \return Number of individuals read, at most the size of \p ioDeme.
 *  \throw Beagle::IOException If the file is not well-formed XML.
 *
 *  The file is an XML document with a root `Beagle` element holding a `Seeds`
 *  element, whose `Individual` children are read in order with
 *  Beagle::Individual::readWithContext(), in the format of a milestone:
 *  \code{.xml}
 *  <?xml version="1.0" encoding="ISO-8859-1"?>
 *  <Beagle>
 *    <Seeds>
 *      <Individual>
 *        <Genotype type="BitStr-BitString">11111</Genotype>
 *      </Individual>
 *    </Seeds>
 *  </Beagle>
 *  \endcode
 *  Other elements are ignored. With fewer seeds than individuals, operate()
 *  initializes the rest as usual; with more, the extra seeds are ignored. Each
 *  deme reads the same file, so with several demes each one starts with the same
 *  seeds.
 */
//! \cond
unsigned int InitializationOp::readSeeds(std::string inFileName,
                                         Deme&       ioDeme,
                                         Context&    ioContext)
{
	Beagle_StackTraceBeginM();
#ifdef BEAGLE_HAVE_LIBZ
	igzstream lIFStream(inFileName.c_str());
#else // BEAGLE_HAVE_LIBZ
	std::ifstream lIFStream(inFileName.c_str());
#endif // BEAGLE_HAVE_LIBZ
	Beagle::XML::Document lParser;
	try {
		lParser.parse(lIFStream, inFileName);
	} catch(IOException& inExcept) {
		std::ostringstream lOSS;
		lOSS << "The seeds file is invalid: " << inExcept.what();
		throw Beagle_IOExceptionMessageM(lOSS.str());
	}

	unsigned int       lReadIndividuals = 0;
	unsigned int       lOldIndivIndex = ioContext.getIndividualIndex();
	Individual::Handle lOldIndivHandle = ioContext.getIndividualHandle();
	for(Beagle::XML::ConstIterator lNode = lParser.getFirstRoot(); lNode; ++lNode) {
		if((lNode->getType() == Beagle::XML::eData) && (lNode->getValue() == "Beagle")) {
			for(Beagle::XML::ConstIterator lChild = lNode->getFirstChild(); lChild; ++lChild) {
				if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Seeds")) {
					for(Beagle::XML::ConstIterator lChild2 = lChild->getFirstChild(); lChild2; ++lChild2) {
						if((lChild2->getType() == Beagle::XML::eData) && (lChild2->getValue() == "Individual")) {
							if(lReadIndividuals >= ioDeme.size()) break;
							Beagle_NonNullPointerAssertM(ioDeme[lReadIndividuals]);
							ioContext.setIndividualIndex(lReadIndividuals);
							ioContext.setIndividualHandle(ioDeme[lReadIndividuals]);
							Beagle_LogVerboseM(
								ioContext.getSystem().getLogger(),
								std::string("Reading the ") + uint2ordinal(lReadIndividuals + 1) +
									std::string(" individual from seeds file"));
							ioDeme[lReadIndividuals]->readWithContext(lChild2, ioContext);
							Beagle_LogDebugM(ioContext.getSystem().getLogger(), *ioDeme[lReadIndividuals]);
							++lReadIndividuals;
						}
					}
				}
			}
		}
	}
	ioContext.setIndividualHandle(lOldIndivHandle);
	ioContext.setIndividualIndex(lOldIndivIndex);
	return lReadIndividuals;
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::EC::InitializationOp::readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem)
 *  \brief Reads the operator's XML element.
 *  \param inIter XML element of the operator; its tag must be the operator's name.
 *  \param ioSystem Evolutionary system; not used.
 *  \throw Beagle::IOException If the tag is not the operator's name.
 *
 *  Reads the optional attribute `repropb`, the register key of the breeding
 *  probability. It must be read before registerParams() runs to take effect, as
 *  it does when the operator comes from a configuration file.
 */
//! \cond
void InitializationOp::readWithSystem(Beagle::XML::ConstIterator inIter, System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string mReproProbaReadName = inIter->getAttribute("repropb");
	if(mReproProbaReadName.empty() == false) mReproProbaName = mReproProbaReadName;
	Beagle_StackTraceEndM();
}
//! \endcond


/*!
 *  \fn void Beagle::EC::InitializationOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
 *  \brief Writes the attribute `repropb` of the operator's XML element.
 *  \param ioStreamer XML streamer the attribute is written into.
 *  \param inIndent Not used.
 */
//! \cond
void InitializationOp::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.insertAttribute("repropb", mReproProbaName);
	Beagle_StackTraceEndM();
}
//! \endcond
