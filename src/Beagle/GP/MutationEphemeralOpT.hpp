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
 *  \file   Beagle/GP/MutationEphemeralOpT.hpp
 *  \brief  Definition and implementation of the class template GP::MutationEphemeralOpT.
 *  \author Christian Gagne
 *
 *  Declares Beagle::GP::MutationEphemeralOpT, the mutation that draws a new value
 *  for one ephemeral constant of an individual.
 */

#ifndef Beagle_GP_MutationEphemeralOpT_hpp
#define Beagle_GP_MutationEphemeralOpT_hpp

#include <sstream>
#include <string>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/EC/MutationOp.hpp"
#include "Beagle/Core/UInt.hpp"
#include "Beagle/Core/Float.hpp"
#include "Beagle/Core/Bool.hpp"
#include "Beagle/GP/Context.hpp"
#include "Beagle/GP/Individual.hpp"
#include "Beagle/GP/Primitive.hpp"
#include "Beagle/GP/EphemeralT.hpp"

namespace Beagle
{
namespace GP
{


/*!
 *  \class MutationEphemeralOpT Beagle/GP/MutationEphemeralOpT.hpp "Beagle/GP/MutationEphemeralOpT.hpp"
 *  \brief Ephemeral mutation: replaces one ephemeral constant of an individual by a
 *    newly drawn one.
 *  \tparam T Type of the constants' values; the mutated primitive must derive from
 *    Beagle::GP::EphemeralT<T>.
 *  \ingroup GPF
 *  \ingroup GPOp
 *
 *  An ephemeral random constant (Koza, 1992) gets its value when it is put in a
 *  tree, and keeps it. This operator lets the evolution change such values without
 *  changing the shape of the program. It implements mutate(); choosing the
 *  individuals, invalidating the fitness of the mutated ones and recording the
 *  history are done by Beagle::EC::MutationOp, either as a standard operator (each
 *  individual of the deme is mutated with the mutation probability) or as a
 *  breeder. Use the Double form Beagle::GP::MutationEphemeralDoubleOp
 *  (`GP-MutationEphemeralDoubleOp`), or derive a class for another type.
 *
 *  \par Algorithm
 *  mutate() lists the nodes of all the trees of the individual whose primitive has
 *  the name given by the register parameter (`gp.muteph.primit` by default), draws
 *  one uniformly, and replaces its primitive by the one returned by the old
 *  constant's Beagle::GP::EphemeralT::generate(), which draws a new value
 *  independently of the old one (for Beagle::GP::EphemeralDouble, uniformly in
 *  [-1, 1)). Each mutation changes exactly one constant. An individual without
 *  such a node is not mutated (mutate() returns false). If the drawn node's
 *  primitive is not a Beagle::GP::EphemeralT<T>, the run stops with an error;
 *  the other nodes of that name are not checked.
 *
 *  \par Register parameters
 *  | Key | Type | Default | Meaning |
 *  |---|---|---|---|
 *  | `gp.muteph.indpb` | Double | 0.05 | Probability that an individual is mutated. The key is the constructor's \c inMutationPbName. |
 *  | `gp.muteph.primit` | String | E | Name of the ephemeral primitive whose values are mutated. The key is the constructor's \c inEphemeralNameParamName. |
 *  The class registers the mutation probability before Beagle::EC::MutationOp
 *  does, so its default of 0.05 replaces the base class's 0.1.
 *
 *  \par XML
 *  The element has the operator's name and two optional attributes, the register
 *  keys of the two parameters (`mutationpb`, default `gp.muteph.indpb`;
 *  `primitname`, default `gp.muteph.primit`). With the Double form:
 *  \code{.xml}
 *  <GP-MutationEphemeralDoubleOp/>
 *  <GP-MutationEphemeralDoubleOp mutationpb="gp.mutephdbl.indpb" primitname="gp.mutephdbl.primit"/>
 *  \endcode
 *
 *  \par Threading and life cycle
 *  registerParams() runs once per System, when the evolver is initialized; the
 *  XML attributes, read before it, choose the keys it registers. The parameters
 *  are read from the register at each mutation. Under OpenMP,
 *  Beagle::EC::MutationOp::operate() mutates the individuals in parallel, each
 *  thread with its own context; the system gives each thread its own
 *  randomizer.
 *
 *  \sa Beagle::GP::MutationEphemeralDoubleOp, Beagle::GP::EphemeralT,
 *      Beagle::EC::MutationOp
 */
template <class T>
class MutationEphemeralOpT : public Beagle::EC::MutationOp
{

public:

	//! GP::MutationEphemeralOpT allocator type.
	typedef AllocatorT<Beagle::GP::MutationEphemeralOpT<T>, Beagle::EC::MutationOp::Alloc>
		Alloc;
	//! GP::MutationEphemeralOpT handle type.
	typedef PointerT<Beagle::GP::MutationEphemeralOpT<T>, Beagle::EC::MutationOp::Handle>
		Handle;
	//! GP::MutationEphemeralOpT bag type.
	typedef ContainerT<Beagle::GP::MutationEphemeralOpT<T>, Beagle::EC::MutationOp::Bag>
		Bag;

	explicit MutationEphemeralOpT(std::string inMutationPbName = "gp.muteph.indpb",
	                              std::string inEphemeralNameParamName = "gp.muteph.primit",
	                              std::string inName = "GP-MutationEphemeralOpT");
	//! Destructor.
	virtual ~MutationEphemeralOpT()
	{ }

	virtual void registerParams(Beagle::System& ioSystem);
	virtual bool mutate(Beagle::Individual& ioIndividual, Beagle::Context& ioContext);
	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	String::Handle mEphemeralName;           //!< Name of the ephemeral primitive mutated (register value).
	std::string    mEphemeralNameParamName;  //!< Register key of that name (`gp.muteph.primit` by default).
};

}
}


/*!
 *  \brief Constructs an ephemeral mutation operator.
 *  \param inMutationPbName Register key of the mutation probability; it can also be
 *    set by the XML attribute `mutationpb`.
 *  \param inEphemeralNameParamName Register key of the name of the mutated
 *    ephemeral primitive; it can also be set by the XML attribute `primitname`.
 *  \param inName Name of the operator, used as its XML tag.
 */
template <class T>
Beagle::GP::MutationEphemeralOpT<T>::MutationEphemeralOpT(std::string inMutationPbName,
                                                          std::string inEphemeralNameParamName,
                                                          std::string inName) :
	Beagle::EC::MutationOp(inMutationPbName, inName),
	mEphemeralNameParamName(inEphemeralNameParamName)
{ }


/*!
 *  \brief Registers the mutation probability and the ephemeral name.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Registers the mutation probability (Double, default 0.05), then calls
 *  Beagle::EC::MutationOp::registerParams(), which finds the entry already there,
 *  then registers the ephemeral name (String, default E). Existing entries are
 *  taken as they are.
 */
template <class T>
void Beagle::GP::MutationEphemeralOpT<T>::registerParams(Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();

	{
		std::ostringstream lOSS;
		lOSS << "Ephemeral mutation probability for an individual. ";
		lOSS << "A ephemeral mutation change the value of a specific primitive.";
		Register::Description lDescription(
			"Ephemeral mutation probability",
			"Double",
			"0.05",
			lOSS.str());
		mMutationProba = castHandleT<Double>(
			ioSystem.getRegister().insertEntry(mMutationPbName, new Double(0.05), lDescription));
	}
	Beagle::EC::MutationOp::registerParams(ioSystem);
	{
		std::ostringstream lOSS;
		lOSS << "Name of the ephemeral primitive for which the values are modified ";
		lOSS << "by the ephemeral mutation operator.";
		Register::Description lDescription(
			"Ephemeral primitive name",
			"String",
			"E",
			lOSS.str());
		mEphemeralName = castHandleT<String>(
			ioSystem.getRegister().insertEntry(mEphemeralNameParamName, new String("E"), lDescription));
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces one ephemeral constant of a GP individual by a new one.
 *  \param ioIndividual Individual to mutate; must be a Beagle::GP::Individual.
 *  \param ioContext Evolutionary context; must be a Beagle::GP::Context. Its
 *    genotype is set to the chosen tree during the call and restored after.
 *  \return True if a constant was replaced, false if the individual has no node
 *    named after the ephemeral primitive.
 *  \throw Beagle::RunTimeException If the chosen node's primitive is not a
 *    Beagle::GP::EphemeralT<T>.
 *
 *  See the class description. The new value can equal the old one; the
 *  individual still counts as mutated.
 */
template <class T>
bool Beagle::GP::MutationEphemeralOpT<T>::mutate(Beagle::Individual& ioIndividual,
                                                 Beagle::Context&    ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_LogDetailedM(
		ioContext.getSystem().getLogger(),
		std::string("Mutating ") + uint2ordinal(ioContext.getIndividualIndex() + 1) +
			std::string(" individual with GP::MutationEphemeralOpT"));

	GP::Individual& lIndividual = castObjectT<GP::Individual&>(ioIndividual);
	GP::Context&    lContext = castObjectT<GP::Context&>(ioContext);

	// Get index of potential primitives with parameters that can be selected for mutation.
	std::vector<std::pair<unsigned int, unsigned int>> lPotentialParam;
	for(unsigned int i = 0; i < lIndividual.size(); ++i) {
		GP::Tree& lTree = *lIndividual[i];
		for(unsigned int j = 0; j < lTree.size(); ++j) {
			if(lTree[j].mPrimitive->getName() == *mEphemeralName) {
				lPotentialParam.push_back(std::make_pair(i, j));
			}
		}
	}

	// Return if there is not potential parameters.
	if(lPotentialParam.empty()) return false;

	// Mutating a primitive
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Individual before GP parameters mutation");
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioIndividual);

	// Store original context values
	unsigned int     lOldGenotypeIndex = lContext.getGenotypeIndex();
	GP::Tree::Handle lOldGenotypeHandle = lContext.getGenotypeHandle();

	// Get reference to primitive to mutate and other objects.
	const unsigned int lSelectedParam =
		lContext.getSystem().getRandomizer().rollInteger(0, lPotentialParam.size() - 1);
	GP::Tree::Handle lSelectedTree = lIndividual[lPotentialParam[lSelectedParam].first];
	lContext.setGenotypeIndex(lPotentialParam[lSelectedParam].first);
	lContext.setGenotypeHandle(lSelectedTree);
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Mutating the parameter of the ") +
			uint2ordinal(lPotentialParam[lSelectedParam].second + 1) +
			std::string(" node in the ") + uint2ordinal(lPotentialParam[lSelectedParam].first + 1) +
			std::string(" tree"));

	// Mutate parameter value.
	GP::Primitive::Handle lSelectedPrimit =
		(*lSelectedTree)[lPotentialParam[lSelectedParam].second].mPrimitive;
	if(dynamic_cast<GP::EphemeralT<T>*>(lSelectedPrimit.getPointer()) == NULL) {
		std::ostringstream lOSS;
		lOSS << "The primitive named '" << mEphemeralName->getWrappedValue() << "' (parameter '";
		lOSS << mEphemeralNameParamName << "') is not an ephemeral constant of the type ";
		lOSS << "mutated by the operator '" << getName() << "'!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	typename GP::EphemeralT<T>::Handle lSelectedEphemeral =
		castHandleT<typename GP::EphemeralT<T>>(lSelectedPrimit);
	GP::Primitive::Handle lGeneratedPrimit =
		lSelectedEphemeral->generate(mEphemeralName->getWrappedValue(), lContext);
	(*lSelectedTree)[lPotentialParam[lSelectedParam].second].mPrimitive = lGeneratedPrimit;

	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Changing the ephemeral from ") + lSelectedPrimit->serialize() +
			std::string(" to ") + lGeneratedPrimit->serialize());

	// Restore original context values
	lContext.setGenotypeIndex(lOldGenotypeIndex);
	lContext.setGenotypeHandle(lOldGenotypeHandle);

	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		"Individual after GP parameters mutation");
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		ioIndividual);

	return true;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Reads the operator's element.
 *  \param inIter XML element to read.
 *  \param ioSystem Unused.
 *  \throw Beagle::IOException If the element is not named after the operator.
 *
 *  Takes the register keys from the optional attributes `mutationpb` and
 *  `primitname`; an absent attribute keeps the current key.
 */
template <class T>
void Beagle::GP::MutationEphemeralOpT<T>::readWithSystem(Beagle::XML::ConstIterator inIter,
                                                         Beagle::System& /*ioSystem*/)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != getName())) {
		std::ostringstream lOSS;
		lOSS << "tag <" << getName() << "> expected!" << std::flush;
		throw Beagle_IOExceptionNodeM(*inIter, lOSS.str());
	}
	std::string lMutationPbReadName = inIter->getAttribute("mutationpb");
	if(lMutationPbReadName.empty() == false) mMutationPbName = lMutationPbReadName;
	std::string lEphemeralNameParamName = inIter->getAttribute("primitname");
	if(lEphemeralNameParamName.empty() == false) mEphemeralNameParamName = lEphemeralNameParamName;
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the operator's attributes.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 *
 *  Writes `mutationpb` (through Beagle::EC::MutationOp::writeContent()) and
 *  `primitname`, the register keys of the two parameters.
 */
template <class T>
void Beagle::GP::MutationEphemeralOpT<T>::writeContent(Beagle::XML::Streamer& ioStreamer,
                                                       bool                   inIndent) const
{
	Beagle_StackTraceBeginM();
	Beagle::EC::MutationOp::writeContent(ioStreamer, inIndent);
	ioStreamer.insertAttribute("primitname", mEphemeralNameParamName);
	Beagle_StackTraceEndM();
}


#endif // Beagle_GP_MutationEphemeralOpT_hpp
