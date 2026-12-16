/*
 *  Open BEAGLE: A Generic Evolutionary Computation Framework in C++
 *  Copyright (C) 2001-2010 by Christian Gagne and Marc Parizeau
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
 *  \file   Beagle/Core/QuasiRandom.hpp
 *  \brief  Definition of the class QuasiRandom.
 *  \author Christian Gagne
 */

#ifndef Beagle_Core_QuasiRandom_hpp
#define Beagle_Core_QuasiRandom_hpp

#include <Eigen/Core>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Component.hpp"
#include "Beagle/Core/WrapperT.hpp"
#include "Beagle/Core/ULong.hpp"

#include <string>
#include <vector>


namespace Beagle
{

class Randomizer;

/*!
 *  \class QuasiRandom Beagle/Core/QuasiRandom.hpp "Beagle/Core/QuasiRandom.hpp"
 *  \brief Generator of low-discrepancy sequences (scrambled Halton algorithm).
 *
 *  Ported from PACC::QRandSequencer by Christian Gagne, Olivier Teytaud and
 *  Marc Parizeau. The bases and permutations are scrambled with a Beagle::Randomizer.
 *  \ingroup Core
 *  \ingroup Sys
 */
class QuasiRandom : public Component
{

public:

	//! QuasiRandom allocator type.
	typedef AllocatorT<QuasiRandom, Component::Alloc> Alloc;
	//! QuasiRandom handle type.
	typedef PointerT<QuasiRandom, Component::Handle> Handle;
	//! QuasiRandom bag type.
	typedef ContainerT<QuasiRandom, Component::Bag> Bag;

	QuasiRandom();
	QuasiRandom(unsigned int inDimensionality, Randomizer& ioRand);
	virtual ~QuasiRandom()
	{ }

	virtual void readWithSystem(Beagle::XML::ConstIterator inIter, System& ioSystem);
	virtual void writeContent(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	static void computeSqRootCovar(Eigen::MatrixXd& outSqRootCovar, const Eigen::MatrixXd& inCovar);

	void getGaussianVector(Eigen::VectorXd& outVector);
	void getGaussianVector(Eigen::VectorXd& outVector, const Eigen::VectorXd& inCenter, const Eigen::VectorXd& inStDev);
	void getGaussianVector(Eigen::VectorXd& outVector, const Eigen::VectorXd& inCenter, const Eigen::MatrixXd& inSqRootCovar);

	void getIntegerSequence(std::vector<long>& outSequence, long inMinValue, long inMaxValue);
	void getIntegerSequence(std::vector<long>& outSequence, const std::vector<long>& inMinValues, const std::vector<long>& inMaxValues);

	void getUniformVector(Eigen::VectorXd& outVector, double inMinValue = 0., double inMaxValue = 1.);
	void getUniformVector(Eigen::VectorXd& outVector, const Eigen::VectorXd& inMinValues, const Eigen::VectorXd& inMaxValues);

	std::string getState() const;
	void        setState(const std::string& inState);

	//! Return dimensionality of low-discrepancy sequences.
	inline unsigned int getDimensionality() const
	{
		return mDimensionality;
	}

	void reset(unsigned int inDimensionality, Randomizer& ioRand);

protected:

	std::vector<unsigned int>              mBases;          //!< Prime numbers used as bases.
	std::vector<std::vector<unsigned int>> mCounters;       //!< Counter in prime bases.
	std::vector<std::vector<unsigned int>> mPermutations;   //!< Number permutations in given bases.
	unsigned int                           mDimensionality; //!< Dimensionality of the numbers.
	unsigned int                           mCount;          //!< Count generated numbers.

	void generateSequence(std::vector<unsigned long>& outValues, std::vector<unsigned long>& outMaxValues);
};

}

#endif // Beagle_Core_QuasiRandom_hpp
