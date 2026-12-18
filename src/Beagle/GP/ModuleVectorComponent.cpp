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
 *  \file   Beagle/GP/ModuleVectorComponent.cpp
 *  \brief  Implementation of the class GP::ModuleVectorComponent.
 *  \author Matthew Walker
 *  \author Christian Gagne
 */


#include "Beagle/GP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs an empty module vector, the component named `GP-ModuleVector`.
 */
GP::ModuleVectorComponent::ModuleVectorComponent() :
	Component("GP-ModuleVector")
{ }


/*!
 *  \brief Reads the module vector from a `GP-ModuleVector` element.
 *  \param inIter XML element to read.
 *  \param ioSystem System whose factory, primitive super set and context concept
 *    are used.
 *  \throw Beagle::IOException If the element is not `GP-ModuleVector`.
 *
 *  The module trees hold primitives (ARG, MODULE) that the primitive set of a
 *  configuration adds, and a milestone writes the system components in name order,
 *  so <GP-ModuleVector> comes before <GP-PrimitiveSuperSet>. When a
 *  <GP-PrimitiveSuperSet> sibling follows, it is read first, so that the trees resolve
 *  against the primitive sets of the file; System::read reads it again in its turn,
 *  which gives the same sets.
 *
 *  The previous content is discarded. Each `Genotype` child gives one slot: NULL if
 *  the element has no child node, otherwise a tree allocated with the `Genotype`
 *  concept and read with Beagle::GP::Tree::readWithContext() in a new context of
 *  the `Context` concept, whose genotype index is the slot index (the default of
 *  a missing `primitSetId`). Other children are ignored.
 */
void GP::ModuleVectorComponent::readWithSystem(Beagle::XML::ConstIterator inIter, Beagle::System& ioSystem)
{
	Beagle_StackTraceBeginM();
	if((inIter->getType() != Beagle::XML::eData) || (inIter->getValue() != "GP-ModuleVector"))
		throw Beagle_IOExceptionNodeM(*inIter, "tag <GP-ModuleVector> expected!");

	for(Beagle::XML::ConstIterator lSibling = inIter; lSibling; ++lSibling) {
		if((lSibling->getType() == Beagle::XML::eData) && (lSibling->getValue() == "GP-PrimitiveSuperSet")) {
			GP::PrimitiveSuperSet::Handle lSuperSet =
				castHandleT<GP::PrimitiveSuperSet>(ioSystem.getComponent("GP-PrimitiveSuperSet"));
			if(lSuperSet != NULL) lSuperSet->readWithSystem(lSibling, ioSystem);
			break;
		}
	}

	const Factory&         lFactory = ioSystem.getFactory();
	Context::Alloc::Handle lContextAlloc =
		castHandleT<Context::Alloc>(lFactory.getConceptAllocator("Context"));
	GP::Context::Handle lGPContext =
		castHandleT<GP::Context>(lContextAlloc->allocate());
	lGPContext->setSystemHandle(System::Handle(&ioSystem));
	GP::Tree::Alloc::Handle lTreeAlloc =
		castHandleT<GP::Tree::Alloc>(lFactory.getConceptAllocator("Genotype"));
	mModules.clear();
	for(Beagle::XML::ConstIterator lChild = inIter->getFirstChild(); lChild; ++lChild) {
		if((lChild->getType() == Beagle::XML::eData) && (lChild->getValue() == "Genotype")) {
			if(lChild->getFirstChild() == NULL)
				mModules.push_back(NULL);
			else {
				mModules.push_back(lTreeAlloc->allocate());
				lGPContext->setGenotypeHandle(mModules.back());
				lGPContext->setGenotypeIndex(mModules.size() - 1);
				mModules.back()->readWithContext(lChild, *lGPContext);
			}
		}
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Writes the module vector as a `GP-ModuleVector` element.
 *  \param ioStreamer XML streamer written to.
 *  \param inIndent Whether the output is indented.
 *
 *  Writes each slot in order: a module tree with Beagle::GP::Tree::write(), a free
 *  slot as an empty `Genotype` element. See the class description for an example.
 */
void GP::ModuleVectorComponent::write(Beagle::XML::Streamer& ioStreamer, bool inIndent) const
{
	Beagle_StackTraceBeginM();
	ioStreamer.openTag("GP-ModuleVector", inIndent);
	for(unsigned int i = 0; i < mModules.size(); ++i) {
		if(mModules[i] == NULL) {
			ioStreamer.openTag("Genotype", inIndent);
			ioStreamer.closeTag();
		} else
			mModules[i]->write(ioStreamer, inIndent);
	}
	ioStreamer.closeTag();
	Beagle_StackTraceEndM();
}
