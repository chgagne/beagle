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
 *  \file   Beagle/GP/Module.cpp
 *  \brief  Implementation of GP::Module.
 *  \author Christian Gagne
 *  \author Matthew Walker
 *  \author Marc Parizeau
 */

#include "Beagle/GP.hpp"

using namespace Beagle;


/*!
 *  \brief Constructs a module primitive.
 *  \param inIndex Slot of the called module in the module vector, or
 *    Beagle::GP::Invoker::eGenerator for a generator.
 *  \param inNumberArgs Arity (Beagle::GP::Primitive::eAny for a generator).
 *  \param inName Name of the primitive; it must match `gp.ema.modulename` for the
 *    EMA operators to find it.
 *  \param inArgsName Name of the argument primitives of the module trees.
 *
 *  The primitive super set predefines three generators: `MODULE` with `ARG`,
 *  `MODULEI` with `ARGI` and `MODULEB` with `ARGB`.
 */
GP::Module::Module(unsigned int inIndex,
                   unsigned int inNumberArgs,
                   std::string  inName,
                   std::string  inArgsName) :
	GP::Invoker(inIndex, inNumberArgs, inName, inArgsName)
{ }


/*!
 *  \brief Creates a module primitive bound to a slot of the module vector.
 *  \param inIndex Slot of the module, or Beagle::GP::Invoker::eGenerator when
 *    giveReference() found no module to call.
 *  \param inName Name of the new primitive.
 *  \param inArgsName Argument name of the new primitive.
 *  \param ioContext Evolutionary context; its system gives the module vector.
 *  \return Handle to a new Beagle::GP::Module whose arity is the module tree's
 *    number of arguments; for eGenerator, a new generator of any arity, as
 *    Beagle::GP::ADF::generateInvoker() returns (reading a tree then sets its
 *    index and arity from the file).
 *  \throw Beagle::RunTimeException If the system has no `GP-ModuleVector`
 *    component, or \p inIndex is not eGenerator and names no module of the
 *    vector.
 */
GP::Invoker::Handle GP::Module::generateInvoker(unsigned int inIndex,
                                                std::string  inName,
                                                std::string  inArgsName,
                                                GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	Component::Handle                 lComponent = ioContext.getSystem().getComponent("GP-ModuleVector");
	GP::ModuleVectorComponent::Handle lModVector =
		castHandleT<GP::ModuleVectorComponent>(lComponent);
	if(lModVector == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("GP system is not configured with a module vector. ") +
		                               std::string("Consider adding a GP::ModuleVectorComponent object to the system."));
	}
	if(inIndex == GP::Invoker::eGenerator) return new GP::Module(GP::Invoker::eGenerator, GP::Primitive::eAny, inName, inArgsName);
	if((inIndex >= lModVector->size()) || ((*lModVector)[inIndex] == NULL)) {
		throw Beagle_RunTimeExceptionM(std::string("No module in slot ") + uint2str(inIndex) +
		                               " of the module vector, for the primitive '" + inName + "'");
	}
	GP::Tree::Handle lTree = (*lModVector)[inIndex];
	return new GP::Module(inIndex, lTree->getNumberArguments(), inName, inArgsName);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Lists the modules a module node placed at the context's position may call.
 *  \param outCandidates Receives the slots of the callable modules; cleared first.
 *  \param inNumberArguments Arity asked: a number, Beagle::GP::Primitive::eAny or
 *    eBranch.
 *  \param ioContext GP context; its call stack, read in its genotype, gives the
 *    position and its ancestors.
 *  \throw Beagle::RunTimeException If the system has no `GP-ModuleVector`
 *    component (and no node of the call stack is a module).
 *
 *  Empty when a node of the call stack has this primitive's name; otherwise the
 *  non-empty slots with a matching arity. See the class description.
 */
void GP::Module::getCandidatesToInvoke(std::vector<unsigned int>& outCandidates,
                                       unsigned int               inNumberArguments,
                                       GP::Context&               ioContext) const
{
	Beagle_StackTraceBeginM();
	outCandidates.clear();
	for(unsigned int i = 0; i < ioContext.getCallStackSize(); ++i) {
		if(ioContext.getGenotype()[ioContext.getCallStackElement(i)].mPrimitive->getName() == getName())
			return;
	}
	Component::Handle                 lComponent = ioContext.getSystem().getComponent("GP-ModuleVector");
	GP::ModuleVectorComponent::Handle lModVector =
		castHandleT<GP::ModuleVectorComponent>(lComponent);
	if(lModVector == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("GP system is not configured with a module vector. ") +
		                               std::string("Consider adding a GP::ModuleVectorComponent object to the system."));
	}
	for(unsigned int i = 0; i < lModVector->size(); ++i) {
		if((*lModVector)[i] == NULL) continue;
		const unsigned int lNbArgsTree = (*lModVector)[i]->getNumberArguments();
		if(inNumberArguments == GP::Primitive::eAny)
			outCandidates.push_back(i);
		else if((inNumberArguments == GP::Primitive::eBranch) && (lNbArgsTree > 0))
			outCandidates.push_back(i);
		else if(inNumberArguments == lNbArgsTree)
			outCandidates.push_back(i);
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Returns the module tree this bound module calls.
 *  \param ioContext Evolutionary context; its system gives the module vector.
 *  \return Handle to the module tree of the slot; the slot must exist and hold a
 *    module (checked in Debug builds only).
 *  \throw Beagle::RunTimeException If the system has no `GP-ModuleVector`
 *    component.
 */
GP::Tree::Handle GP::Module::getInvokedTree(GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	Component::Handle                 lComponent = ioContext.getSystem().getComponent("GP-ModuleVector");
	GP::ModuleVectorComponent::Handle lModVector =
		castHandleT<GP::ModuleVectorComponent>(lComponent);
	if(lModVector == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("GP system is not configured with a module vector. ") +
		                               std::string("Consider adding a GP::ModuleVectorComponent object to the system."));
	}
	Beagle_AssertM(mIndex < lModVector->size());
	Beagle_AssertM((*lModVector)[mIndex] != NULL);
	return (*lModVector)[mIndex];
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Executes a module tree and returns its value.
 *  \param outResult Receives the value of the module tree's root.
 *  \param ioTree Module tree to execute.
 *  \param ioContext GP context; its genotype is switched to \p ioTree for the call
 *    and restored.
 *  \throw Beagle::GP::MaxNodesExecutionException If the node count exceeds the
 *    context's limit.
 *  \throw Beagle::GP::MaxTimeExecutionException If the execution time exceeds the
 *    context's limit.
 *
 *  See the class description for the steps.
 */
void GP::Module::invoke(GP::Datum& outResult, GP::Tree::Handle ioTree, GP::Context& ioContext)
{
	Beagle_StackTraceBeginM();
	GP::Tree::Handle lOldGenotypeHandle = ioContext.getGenotypeHandle();
	unsigned int     lOldGenotypeIndex = ioContext.getGenotypeIndex();
	ioContext.setGenotypeHandle(ioTree);
	ioContext.setGenotypeIndex(mIndex);
	ioContext.incrementNodesExecuted();
	ioContext.pushCallStack(0);
	Beagle_LogVerboseM(
		ioContext.getSystem().getLogger(),
		std::string("Interpreting the ") + uint2ordinal(mIndex + 1) + std::string(" module"));
	Beagle_LogDebugM(
		ioContext.getSystem().getLogger(),
		*ioTree);
	(*ioTree)[0].mPrimitive->execute(outResult, ioContext);
	ioContext.popCallStack();
	ioContext.checkExecutionTime();
	ioContext.setGenotypeHandle(lOldGenotypeHandle);
	ioContext.setGenotypeIndex(lOldGenotypeIndex);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Checks that a module node is not nested in another and still matches its
 *    module.
 *  \param ioContext GP context, with the call stack set to this node (on top).
 *  \return False if an ancestor on the call stack has this primitive's name, or the
 *    module tree's number of arguments differs from the node's arity; otherwise
 *    the result of Beagle::GP::Primitive::validate().
 *  \throw Beagle::RunTimeException If the system has no `GP-ModuleVector`
 *    component.
 *
 *  The slot must hold a module (checked in Debug builds only). Before 4.0 the
 *  check included the node itself and so rejected every module node.
 */
bool GP::Module::validate(GP::Context& ioContext) const
{
	Beagle_StackTraceBeginM();
	// The top of the call stack is the module node being validated: check only its
	// ancestors for an enclosing module, as getCandidatesToInvoke does when the node is drawn.
	for(unsigned int i = 0; (i + 1) < ioContext.getCallStackSize(); ++i) {
		if(ioContext.getGenotype()[ioContext.getCallStackElement(i)].mPrimitive->getName() == getName())
			return false;
	}
	Component::Handle                 lComponent = ioContext.getSystem().getComponent("GP-ModuleVector");
	GP::ModuleVectorComponent::Handle lModVector =
		castHandleT<GP::ModuleVectorComponent>(lComponent);
	if(lModVector == NULL) {
		throw Beagle_RunTimeExceptionM(std::string("GP system is not configured with a module vector. ") +
		                               std::string("Consider adding a GP::ModuleVectorComponent object to the system."));
	}
	Beagle_AssertM((*lModVector)[mIndex] != NULL);
	if((*lModVector)[mIndex]->getNumberArguments() != getNumberArguments()) return false;
	return GP::Primitive::validate(ioContext);
	Beagle_StackTraceEndM();
}
