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
 *  https://christiangagne.net
 *  https://github.com/chgagne/beagle
 *
 */

/*!
 *  \file   Beagle/Core/Individual.cpp
 *  \brief  Source code of class Individual.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/Core.hpp"

#include <typeinfo>

#include <fstream>

using namespace Beagle;


/*!
 *  \brief Constructs an individual of \p inN genotype slots, without fitness or members.
 *  \param inN Initial number of genotype slots.
 *  \param inModel Handle copied into each slot (the slots share it); NULL by default.
 */
Individual::Individual(unsigned int inN, Genotype::Handle inModel) :
	Genotype::Bag(inN, inModel)
{ }


/*!
 *  \brief Adds a member to the individual, under the member's name.
 *  \param inMember Member added; its getName() is the key.
 *  \throw Beagle::RunTimeException If the individual already has a member of that name.
 */
void Individual::addMember(Member::Handle inMember)
{
	Beagle_StackTraceBeginM();
	MemberMap::const_iterator lIterMap = mMemberMap.find(inMember->getName());
	if(lIterMap != mMemberMap.end()) {
		std::ostringstream lOSS;
		lOSS << "A member named '" << inMember->getName();
		lOSS << "' is already present in the member map; ";
		lOSS << "could not add it.";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	mMemberMap[inMember->getName()] = inMember;
	Beagle_StackTraceEndM();
}


namespace
{

/*!
 *  \brief Finds the allocator of a part of an individual being copied.
 *  \param inFactory Factory searched (Beagle::Factory::findAllocator()).
 *  \param inPart Part of the original individual (member, fitness or genotype).
 *  \return The allocator of the part's type.
 *  \throw Beagle::RunTimeException If the factory does not know the part's type.
 */
const Allocator& findPartAllocator(const Factory& inFactory, const Member& inPart)
{
	const std::string& lType = inPart.getType();
	const Allocator*   lAlloc = inFactory.findAllocator(lType);
	if(lAlloc == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("Type '") + lType +
		                               "' of a part of the individual to copy is not in the factory.");
	}
	return *lAlloc;
}

/*!
 *  \brief Tells whether a part of an individual can be overwritten by a copy.
 *  \param inDestination Part of the destination individual (may be NULL).
 *  \param inOriginal Part of the original copied into it.
 *  \return True if \p inDestination is of the exact type of \p inOriginal, is
 *    held by nothing else, and allows it (Beagle::Member::canCopyInPlace()).
 */
bool canCopyPartInPlace(const Member::Handle& inDestination, const Member& inOriginal)
{
	if(inDestination == NULL) return false;
	const Member& lDestination = *inDestination;
	return (lDestination.getRefCounter() == 1) && (typeid(lDestination) == typeid(inOriginal)) &&
		lDestination.canCopyInPlace();
}

} // namespace


/*!
 *  \brief Makes this individual a deep copy of another (see the class description).
 *  \param inOriginal Individual copied.
 *  \param ioSystem System whose factory allocates the new members, fitness and genotypes.
 *  \throw Beagle::RunTimeException If the type of a part of \p inOriginal is
 *    not known to the factory.
 *
 *  Does nothing when \p inOriginal is this individual. Otherwise replaces the
 *  members, the fitness and the genotypes. A NULL fitness stays
 *  NULL. The members are allocated by the type name of the original member,
 *  which must be known to the factory; so are the fitness and each genotype,
 *  unless this individual's part at the same place can be overwritten in place
 *  (same exact type, held by nothing else, Beagle::Member::canCopyInPlace()
 *  true; see the class description). The allocators are found with
 *  Beagle::Factory::findAllocator(), and the original's parts are read through
 *  references: the parts and allocators are shared by the breeding threads,
 *  whose copies then write none of their reference counts.
 */
void Individual::copy(const Individual& inOriginal, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	// A copy of itself leaves the individual as it is (the parts released below
	// would otherwise be those being read).
	if(this == &inOriginal) return;
	const Factory& lFactory = ioSystem.getFactory();

	// Copy members
	mMemberMap.clear();
	for(MemberMap::const_iterator lIterMap = inOriginal.mMemberMap.begin();
	    lIterMap != inOriginal.mMemberMap.end(); ++lIterMap) {
		const Member&  lOrigMember = castObjectT<const Member&>(*lIterMap->second);
		Member::Handle lMember = castObjectT<Member*>(findPartAllocator(lFactory, lOrigMember).allocate());
		lMember->copy(lOrigMember, ioSystem);
		mMemberMap[lIterMap->first] = lMember;
	}

	// Copy fitness
	const Fitness::Handle& lOrigFitness = inOriginal.mFitness;
	if(lOrigFitness == NULL) {
		mFitness = NULL;
	} else {
		if(canCopyPartInPlace(mFitness, *lOrigFitness) == false) {
			mFitness = castObjectT<Fitness*>(findPartAllocator(lFactory, *lOrigFitness).allocate());
		}
		mFitness->copy(*lOrigFitness, ioSystem);
	}

	// Copy genotypes
	resize(inOriginal.size());
	for(unsigned int i = 0; i < inOriginal.size(); ++i) {
		const Genotype&   lOrigGenotype = *inOriginal[i];
		Genotype::Handle& lGenotype = (*this)[i];
		if(canCopyPartInPlace(lGenotype, lOrigGenotype) == false) {
			lGenotype = castObjectT<Genotype*>(findPartAllocator(lFactory, lOrigGenotype).allocate());
		}
		lGenotype->copy(lOrigGenotype, ioSystem);
	}

	Beagle_StackTraceEndM();
}


/*!
 *  \brief Distance between two individuals in genotype space; not defined in this class.
 *  \param inRightIndividual Individual compared with this one.
 *  \return Nothing: the method always throws.
 *  \throw Beagle::InternalException Always; a derived class that needs a distance
 *    defines it.
 */
double Individual::getDistanceGenotype(const Individual&) const
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("getDistanceGenotype", "Individual", getType());
	return 0.0;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Distance between two individuals in phenotype space; not defined in this class.
 *  \param inRightIndividual Individual compared with this one.
 *  \return Nothing: the method always throws.
 *  \throw Beagle::InternalException Always; a derived class that needs a distance
 *    defines it.
 */
double Individual::getDistancePhenotype(const Individual&) const
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("getDistancePhenotype", "Individual", getType());
	return 0.0;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the name of the individual concept: "Individual".
 *  \return The string "Individual".
 */
const std::string& Individual::getName() const
{
	Beagle_StackTraceBeginM();
	const static std::string lName("Individual");
	return lName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the size of the individual: the sum of its genotypes' sizes.
 *  \return Sum of Beagle::Genotype::getSize() over the genotypes.
 */
unsigned int Individual::getSize() const
{
	Beagle_StackTraceBeginM();
	unsigned int lSize = 0;
	for(unsigned int i = 0; i < size(); ++i) lSize += (*this)[i]->getSize();
	return lSize;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the type name of the individual: "Individual".
 *  \return The string "Individual", also its factory name; derived classes return their own.
 */
const std::string& Individual::getType() const
{
	Beagle_StackTraceBeginM();
	const static std::string lType("Individual");
	return lType;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether two individuals have equal fitness.
 *  \param inRightObj Individual compared with this one; it must be a Beagle::Individual.
 *  \return True if both fitnesses are NULL, or if both are set and equal; false if
 *    only one is NULL. The genotypes are not compared (see isIdentical()).
 */
bool Individual::isEqual(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const Individual& lRightIndividual = castObjectT<const Individual&>(inRightObj);
	if((mFitness == NULL) && (lRightIndividual.mFitness == NULL)) return true;
	if((mFitness == NULL) || (lRightIndividual.mFitness == NULL)) return false;
	return mFitness->isEqual(*lRightIndividual.mFitness);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tells whether this individual may be reused as the destination of a
 *    copy by a breeding loop (see "Recycling" in the class description).
 *  \return True if the fitness (when there is one) and every genotype allow
 *    copies in place (Beagle::Member::canCopyInPlace()).
 *
 *  A recycled individual is overwritten by copy() and keeps nothing of its
 *  previous value: copy() replaces the members, the fitness and the genotypes.
 *  A subclass with state of its own that its copy() does not overwrite must
 *  override this method to return false.
 */
bool Individual::isRecyclable() const
{
	Beagle_StackTraceBeginM();
	if((mFitness != NULL) && (mFitness->canCopyInPlace() == false)) return false;
	for(unsigned int i = 0; i < size(); ++i) {
		if(((*this)[i] != NULL) && ((*this)[i]->canCopyInPlace() == false)) return false;
	}
	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether two individuals have equal fitness and equal genotypes.
 *  \param inRightIndividual Individual compared with this one.
 *  \return True if isEqual() holds, both have the same number of genotypes, and
 *    each pair of genotypes is equal (Beagle::Object::isEqual() of the genotype
 *    class). Members are not compared.
 */
bool Individual::isIdentical(const Individual& inRightIndividual) const
{
	Beagle_StackTraceBeginM();
	if(isEqual(inRightIndividual) == false) return false;
	if(size() != inRightIndividual.size()) return false;
	for(unsigned int i = 0; i < size(); ++i) {
		if((*this)[i]->isEqual(*inRightIndividual[i]) == false) return false;
	}
	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Tests whether this individual is less fit than another.
 *  \param inRightObj Individual compared with this one; it must be a Beagle::Individual.
 *  \return True if both fitnesses are set and this one is less than the other
 *    (Beagle::Fitness::isLess()); false if either fitness is NULL.
 *
 *  The selection, replacement and hall-of-fame code rank individuals with it,
 *  directly or through the `<` operator of Beagle::Object.
 */
bool Individual::isLess(const Object& inRightObj) const
{
	Beagle_StackTraceBeginM();
	const Individual& lRightIndividual = castObjectT<const Individual&>(inRightObj);
	if((mFitness == NULL) || (lRightIndividual.mFitness == NULL)) return false;
	return mFitness->isLess(*lRightIndividual.mFitness);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Not available: individuals are read with readWithContext().
 *  \param inIter XML iterator; not used.
 *  \throw Beagle::InternalException Always.
 */
void Individual::read(Beagle::XML::ConstIterator)
{
	Beagle_StackTraceBeginM();
	throw Beagle_UndefinedMethodInternalExceptionM("read", "Individual", getType());
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the individual from the first `Individual` element of an XML file.
 *  \param inFileName Name of the file read.
 *  \param ioSystem System used to read: its factory allocates a context of the
 *    `Context` concept (individual index 0) and the parts of the individual.
 *  \return True if an `Individual` element was found and read; false if the file
 *    has none, including when the file is missing or empty.
 *  \throw std::runtime_error If the file holds malformed XML.
 *  \throw Beagle::IOException If the element cannot be read (see readWithContext()).
 *
 *  The element is searched anywhere under the document's first element
 *  (path `//Individual`), so an individual can be taken from a milestone, a log
 *  or a file of its own.
 */
bool Individual::readFromFile(std::string inFileName, System& ioSystem)
{
	Beagle_StackTraceBeginM();
	std::ifstream         lIFS(inFileName.c_str());
	Beagle::XML::Document lParser(lIFS, inFileName);
	lIFS.close();
	Beagle::XML::ConstFinder   lIndivFinder(lParser.getFirstDataTag());
	Beagle::XML::ConstIterator lIndivTag = lIndivFinder.find("//Individual");
	if(!lIndivTag) return false;

	Context::Alloc::Handle lContextAlloc =
		castHandleT<Context::Alloc>(ioSystem.getFactory().getConceptAllocator("Context"));
	Context::Handle lContext = castHandleT<Context>(lContextAlloc->allocate());
	lContext->setSystemHandle(&ioSystem);
	lContext->setIndividualHandle(this);
	lContext->setIndividualIndex(0);

	readWithContext(lIndivTag, *lContext);

	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the fitness from the first `Fitness` element among the siblings from \p inIter on.
 *  \param inIter XML iterator on the first child of the `Individual` element.
 *  \param ioContext Evolutionary context; its system's factory allocates the fitness.
 *  \throw Beagle::IOException If the fitness type is unknown to the factory, or if
 *    no type is given and no `Fitness` concept is set.
 *
 *  A `Fitness` element without `type` and with `valid="no"` sets the fitness to
 *  NULL. Otherwise the fitness is allocated from `type`, or from the `Fitness`
 *  concept when `type` is absent, and reads the element. Without a `Fitness`
 *  element, the current fitness is kept.
 */
void Individual::readFitness(Beagle::XML::ConstIterator inIter, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	const Factory& lFactory = ioContext.getSystem().getFactory();
	for(Beagle::XML::ConstIterator lIter = inIter; lIter; ++lIter) {
		if((lIter->getType() != Beagle::XML::eData) || (lIter->getValue() != "Fitness")) continue;
		const std::string&     lFitnessType = lIter->getAttribute("type");
		Fitness::Alloc::Handle lFitnessAlloc = NULL;
		if(lFitnessType.empty()) {
			const std::string& lFitnessValid = lIter->getAttribute("valid");
			if(lFitnessValid == "no") {
				mFitness = NULL;
				break;
			}
			lFitnessAlloc = castHandleT<Fitness::Alloc>(lFactory.getConceptAllocator("Fitness"));
			if(lFitnessAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "Fitness object can't be read, ";
				lOSS << "it appears that its type is not given and that there is not ";
				lOSS << "valid concept allocator associated to it!";
				throw Beagle_IOExceptionNodeM(*lIter, lOSS.str());
			}
		} else {
			lFitnessAlloc = castHandleT<Fitness::Alloc>(lFactory.getAllocator(lFitnessType));
			if(lFitnessAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "Type '" << lFitnessType << "' associated to fitness object ";
				lOSS << "is not valid!";
				throw Beagle_IOExceptionNodeM(*lIter, lOSS.str());
			}
		}
		mFitness = castHandleT<Fitness>(lFitnessAlloc->allocate());
		mFitness->readWithContext(lIter, ioContext);
		break;
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the genotypes from the `Genotype` elements among the siblings from \p inIter on.
 *  \param inIter XML iterator on the first child of the `Individual` element.
 *  \param ioContext Evolutionary context; its system's factory allocates the
 *    genotypes. Its genotype handle and index are set to each genotype while it is
 *    read, and restored at the end.
 *  \throw Beagle::IOException If a genotype type is unknown to the factory, or if
 *    no type is given and no `Genotype` concept is set.
 *
 *  Empties the individual first, then appends one genotype per element, in order,
 *  allocated from the `type` attribute or the `Genotype` concept.
 */
void Individual::readGenotypes(Beagle::XML::ConstIterator inIter, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	const Factory&   lFactory = ioContext.getSystem().getFactory();
	unsigned int     lPrevGenoIndex = ioContext.getGenotypeIndex();
	Genotype::Handle lPrevGenoHandle = ioContext.getGenotypeHandle();
	clear();
	for(Beagle::XML::ConstIterator lIter = inIter; lIter; ++lIter) {
		if((lIter->getType() != Beagle::XML::eData) || (lIter->getValue() != "Genotype")) continue;
		const std::string&      lGenotypeType = lIter->getAttribute("type");
		Genotype::Alloc::Handle lGenotypeAlloc = NULL;
		if(lGenotypeType.empty()) {
			lGenotypeAlloc = castHandleT<Genotype::Alloc>(lFactory.getConceptAllocator("Genotype"));
			if(lGenotypeAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "Genotype object can't be read, ";
				lOSS << "it appears that its type is not given and that there is not ";
				lOSS << "valid concept allocator associated to it!";
				throw Beagle_IOExceptionNodeM(*lIter, lOSS.str());
			}
		} else {
			lGenotypeAlloc = castHandleT<Genotype::Alloc>(lFactory.getAllocator(lGenotypeType));
			if(lGenotypeAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "Type '" << lGenotypeType << "' associated to genotype object ";
				lOSS << "is not valid!";
				throw Beagle_IOExceptionNodeM(*lIter, lOSS.str());
			}
		}
		Genotype::Handle lGenotype = castHandleT<Genotype>(lGenotypeAlloc->allocate());
		ioContext.setGenotypeHandle(lGenotype);
		ioContext.setGenotypeIndex(size());
		push_back(lGenotype);
		lGenotype->readWithContext(lIter, ioContext);
	}
	ioContext.setGenotypeHandle(lPrevGenoHandle);
	ioContext.setGenotypeIndex(lPrevGenoIndex);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the members from the elements other than `Fitness` and `Genotype`.
 *  \param inIter XML iterator on the first child of the `Individual` element.
 *  \param ioContext Evolutionary context; its system's factory allocates the members.
 *  \throw Beagle::IOException If a member type is unknown to the factory, or if no
 *    type is given and no concept of the member's name is set.
 *
 *  Empties the member map first. Each element is a member whose name is its tag;
 *  it is allocated from its `type` attribute, or from the factory concept of that
 *  name, reads the element, and is stored under the tag name.
 */
void Individual::readMembers(Beagle::XML::ConstIterator inIter, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	mMemberMap.clear();
	const Factory& lFactory = ioContext.getSystem().getFactory();
	for(Beagle::XML::ConstIterator lIter = inIter; lIter; ++lIter) {
		if(lIter->getType() != Beagle::XML::eData) continue;
		if((lIter->getValue() == "Genotype") || (lIter->getValue() == "Fitness")) continue;
		const std::string&    lMemberName = lIter->getValue();
		const std::string&    lMemberType = lIter->getAttribute("type");
		Member::Alloc::Handle lMemberAlloc = NULL;
		if(lMemberType.empty()) {
			lMemberAlloc = castHandleT<Member::Alloc>(lFactory.getConceptAllocator(lMemberName));
			if(lMemberAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "Member of name '" << lMemberName << "' can't be read; ";
				lOSS << "it appears that its type is not given and that there is not ";
				lOSS << "valid concept allocator associated to it!";
				throw Beagle_IOExceptionNodeM(*lIter, lOSS.str());
			}
		} else {
			lMemberAlloc = castHandleT<Member::Alloc>(lFactory.getAllocator(lMemberType));
			if(lMemberAlloc == NULL) {
				std::ostringstream lOSS;
				lOSS << "It seems that type '" << lMemberType << "' associated to member '";
				lOSS << lMemberName << "' is not valid!";
				throw Beagle_IOExceptionNodeM(*lIter, lOSS.str());
			}
		}
		Member::Handle lMember = castHandleT<Member>(lMemberAlloc->allocate());
		lMember->readWithContext(lIter, ioContext);
		mMemberMap[lMemberName] = lMember;
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the individual from an `Individual` element.
 *  \param inIter XML iterator on the element.
 *  \param ioContext Evolutionary context used to read the parts.
 *  \throw Beagle::IOException If the element is not `Individual`, if its `type`
 *    attribute is present and differs from getType(), or if a part cannot be read.
 *
 *  Calls readMembers(), readFitness() and readGenotypes() on the element's
 *  children, in that order.
 */
void Individual::readWithContext(Beagle::XML::ConstIterator inIter, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "Individual")) {
		throw Beagle_IOExceptionNodeM(*inIter, "tag <Individual> expected!");
	}
	// Be sure that the types are corresponding
	const std::string& lIndivType = inIter->getAttribute("type");
	if((lIndivType.empty() == false) && (lIndivType != getType())) {
		std::ostringstream lOSS;
		lOSS << "type given '" << lIndivType << "' mismatch type of the individual '";
		lOSS << getType() << "'!";
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	// Read members
	readMembers(inIter->getFirstChild(), ioContext);
	// Read fitness
	readFitness(inIter->getFirstChild(), ioContext);
	// Read genotypes
	readGenotypes(inIter->getFirstChild(), ioContext);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Removes a member from the individual.
 *  \param inName Name of the member removed.
 *  \return Handle to the removed member, or NULL if the individual had no member of
 *    that name.
 */
Member::Handle Individual::removeMember(const std::string& inName)
{
	Beagle_StackTraceBeginM();
	MemberMap::iterator lIterMap = mMemberMap.find(inName);
	if(lIterMap == mMemberMap.end()) return NULL;
	Member::Handle lMember = castHandleT<Member>(lIterMap->second);
	mMemberMap.erase(lIterMap);
	return lMember;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the individual as an `Individual` element (see the class description).
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the element is indented.
 */
void Individual::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("Individual", inIndent);
	ioStreamer.insertAttribute("type", getType());
	writeContent(ioStreamer, inIndent);
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the members, the fitness and the genotypes, in that order.
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Not used: the parts are always written without indentation.
 */
void Individual::writeContent(Beagle::XML::Streamer& ioStreamer, bool /*inIndent*/) const
{
	Beagle_StackTraceBeginM();
	// Write members of the individual
	writeMembers(ioStreamer, false);
	// Write fitness
	writeFitness(ioStreamer, false);
	// Write genotypes
	writeGenotypes(ioStreamer, false);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the fitness, or `<Fitness valid="no"/>` if it is NULL.
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the fitness element is indented.
 */
void Individual::writeFitness(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	if(mFitness == NULL) {
		ioStreamer.openTag("Fitness", false);
		ioStreamer.insertAttribute("valid", "no");
		ioStreamer.closeTag();
	} else {
		mFitness->write(ioStreamer, inIndent);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes each genotype, in order.
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the genotype elements are indented.
 *
 *  Every genotype handle must be non-NULL (checked in Debug builds).
 */
void Individual::writeGenotypes(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	for(unsigned int i = 0; i < size(); ++i) {
		Beagle_NonNullPointerAssertM((*this)[i]);
		(*this)[i]->write(ioStreamer, inIndent);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes each member as an element named after its key in the member map.
 *  \param ioStreamer XML streamer written into.
 *  \param inIndent Whether the member elements are indented.
 *
 *  Each element has the attribute `type` (the member's getType()) and the content
 *  written by the member's writeContent(). The members come in the map's
 *  iteration order, which is not sorted.
 */
void Individual::writeMembers(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	for(MemberMap::const_iterator lIterMap = mMemberMap.begin();
	    lIterMap != mMemberMap.end(); ++lIterMap) {
		ioStreamer.openTag(lIterMap->first, inIndent);
		Member::Handle lMember = castHandleT<Member>(lIterMap->second);
		ioStreamer.insertAttribute("type", lMember->getType());
		lMember->writeContent(ioStreamer, inIndent);
		ioStreamer.closeTag();
	}
	Beagle_StackTraceEndM();
}
