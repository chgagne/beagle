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
 *  \file   Beagle/FltVec/InitUniformQROp.cpp
 *  \brief  Source code of class FltVec::InitUniformQROp.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 */

#include "Beagle/FltVec.hpp"

#include <cmath>
#include <sstream>

using namespace std;
using namespace Beagle;


/*!
 *  \brief Constructs the operator.
 *  \param inFloatVectorSize Size of the vectors, passed to
 *    Beagle::FltVec::InitUniformOp (default of `fltvec.init.vectorsize`).
 *  \param inReproProbaName Register key of the reproduction probability.
 *  \param inName Name of the operator, used as its XML tag and in the factory.
 */
FltVec::InitUniformQROp::InitUniformQROp(unsigned int inFloatVectorSize,
                                         std::string  inReproProbaName,
                                         std::string  inName) :
	FltVec::InitUniformOp(inFloatVectorSize, inReproProbaName, inName)
{ }


/*!
 *  \brief Registers the parameters of Beagle::FltVec::InitUniformOp and adds the quasi-random component.
 *  \param ioSystem System whose register receives the parameters.
 *
 *  Adds a Beagle::QuasiRandom component, without dimension, to the System if it
 *  has none named `QuasiRandom`.
 */
void FltVec::InitUniformQROp::registerParams(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	FltVec::InitUniformOp::registerParams(ioSystem);
	Component::Handle lQRComponent = ioSystem.haveComponent("QuasiRandom");
	if(lQRComponent == NULL) ioSystem.addComponent(new QuasiRandom);
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Sets up the quasi-random component if it has no dimension yet.
 *  \param ioSystem System holding the `QuasiRandom` component.
 *
 *  Calls Beagle::FltVec::InitUniformOp::init(); then, if the component's dimension is
 *  0, resets it to the dimension `fltvec.init.vectorsize`, with bases scrambled
 *  by the system's randomizer (which consumes random numbers). A component
 *  already set up, by another operator or from a milestone, is left as is.
 */
void FltVec::InitUniformQROp::init(System& ioSystem)
{
	Beagle_StackTraceBeginM();
	FltVec::InitUniformOp::init(ioSystem);
	QuasiRandom::Handle lQRComponent =
		castHandleT<QuasiRandom>(ioSystem.getComponent("QuasiRandom"));
	if(lQRComponent->getDimensionality() == 0) {
		lQRComponent->reset(mFloatVectorSize->getWrappedValue(), ioSystem.getRandomizer());
	}
	Beagle_StackTraceEndM();
}


/*!
 *  \brief Replaces the genotypes of an individual by one vector from the quasi-random sequence.
 *  \param outIndividual Individual to initialize; its genotypes are removed and
 *    replaced by one vector of `fltvec.init.vectorsize` values.
 *  \param ioContext Evolutionary context; the system's factory, `QuasiRandom`
 *    component and logger are used.
 *  \throw Beagle::ValidationException If `fltvec.init.vectorsize` is 0 or a
 *    bound, increment array is empty.
 *  \throw Beagle::RunTimeException If the dimensionality of the `QuasiRandom`
 *    component differs from the vector size.
 *
 *  The next point of the quasi-random sequence is scaled to the initialization
 *  bounds and rounded to the increment grid; see the class description.
 *  The quasi-random point is taken in the OpenMP critical section
 *  `Beagle_QuasiRandom`; its dimension must equal the vector size.
 */
void FltVec::InitUniformQROp::initIndividual(Beagle::Individual& outIndividual, Context& ioContext)
{
	Beagle_StackTraceBeginM();
	Beagle_ValidateParameterM(mFloatVectorSize->getWrappedValue() > 0, "fltvec.init.vectorsize", "0");
	Beagle_ValidateParameterM(!mMaxInitValue->empty(), "fltvec.initunif.maxvalue", "empty");
	Beagle_ValidateParameterM(!mMinInitValue->empty(), "fltvec.initunif.minvalue", "empty");
	Beagle_ValidateParameterM(!mIncValue->empty(), "fltvec.float.inc", "empty");
	const Factory&                     lFactory = ioContext.getSystem().getFactory();
	FltVec::FloatVector::Alloc::Handle lFloatVectorAlloc =
		castHandleT<FltVec::FloatVector::Alloc>(lFactory.getConceptAllocator("Genotype"));
	FltVec::FloatVector::Handle lFloatVector =
		castHandleT<FltVec::FloatVector>(lFloatVectorAlloc->allocate());
	lFloatVector->resize(mFloatVectorSize->getWrappedValue());
	outIndividual.clear();
	outIndividual.push_back(lFloatVector);
	Eigen::VectorXd     lQRValues(mFloatVectorSize->getWrappedValue());
	QuasiRandom::Handle lQRComponent =
		castHandleT<QuasiRandom>(ioContext.getSystem().getComponent("QuasiRandom"));
#pragma omp critical(Beagle_QuasiRandom)
	lQRComponent->getUniformVector(lQRValues);
	if(mFloatVectorSize->getWrappedValue() != (unsigned int)lQRValues.size()) {
		std::ostringstream lOSS;
		lOSS << "'" << getName() << "' initializes float vectors of " << mFloatVectorSize->getWrappedValue();
		lOSS << " values, but the QuasiRandom component has dimensionality " << lQRValues.size();
		lOSS << " (set up by another operator with another 'fltvec.init.vectorsize')!";
		throw Beagle_RunTimeExceptionM(lOSS.str());
	}
	for(unsigned int j = 0; j < lFloatVector->size(); ++j) {
		const double lMaxVal = j < mMaxInitValue->size() ? (*mMaxInitValue)[j] : mMaxInitValue->back();
		const double lMinVal = j < mMinInitValue->size() ? (*mMinInitValue)[j] : mMinInitValue->back();
		const double lIncVal = j < mIncValue->size() ? (*mIncValue)[j] : mIncValue->back();
		(*lFloatVector)[j] = ((lMaxVal - lMinVal) * lQRValues[j]) + lMinVal;
		if(std::fabs(lIncVal) > 1e-12) {
			(*lFloatVector)[j] = lIncVal * round((*lFloatVector)[j] / lIncVal);
			if((*lFloatVector)[j] > lMaxVal) (*lFloatVector)[j] -= lIncVal;
			if((*lFloatVector)[j] < lMinVal) (*lFloatVector)[j] += lIncVal;
		}
	}
	Beagle_LogDebugM(ioContext.getSystem().getLogger(), *lFloatVector);
	Beagle_StackTraceEndM();
}
