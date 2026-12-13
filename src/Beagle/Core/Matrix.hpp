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
 *  \file   Beagle/Core/Matrix.hpp
 *  \brief  Definition of class Matrix.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *  $Revision: 1.16 $
 *  $Date: 2007/08/08 19:26:44 $
 */


#ifndef Beagle_Core_Matrix_hpp
#define Beagle_Core_Matrix_hpp

#include <string>

#include <Eigen/Core>

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/ContainerT.hpp"

namespace Beagle
{

/*!
 *  \class Matrix Beagle/Core/Matrix.hpp "Beagle/Core/Matrix.hpp"
 *  \brief Matrix of doubles (an Eigen::MatrixXd) with the Beagle Object interface.
 *  \ingroup Core
 *  \ingroup Adapt
 *
 *  The matrix is held as an Eigen::MatrixXd, reached with eigen(); use Eigen for
 *  element access and arithmetic, for example m.eigen()(i,j), m.eigen().rows() or
 *  m.eigen().transpose(). This class adds the XML reading and writing, in the
 *  format of the earlier PACC-based Beagle::Matrix (up to 4.0.0-alpha2), and an
 *  optional name, written as the 'name' attribute by writeElement().
 */
class Matrix : public Object
{

public:

	//! Matrix allocator type.
	typedef AllocatorT< Matrix, Object::Alloc >
	Alloc;
	//! Matrix handle type.
	typedef PointerT< Matrix, Object::Handle >
	Handle;
	//! Matrix bag type.
	typedef ContainerT< Matrix, Object::Bag >
	Bag;

	explicit Matrix(unsigned int inRows=0,
	                unsigned int inCols=0,
	                double inValue=0.0);

	/*!
	 *  \brief Construct a matrix from an Eigen matrix or expression.
	 *  \param inMatrix Eigen matrix or expression to copy.
	 */
	template <typename Derived>
	Matrix(const Eigen::MatrixBase<Derived>& inMatrix) :
		Object(),
		mMatrix(inMatrix)
	{ }

	virtual ~Matrix()
	{ }

	/*!
	 *  \brief Assign an Eigen matrix or expression to this matrix (the name is kept).
	 *  \param inMatrix Eigen matrix or expression to copy.
	 *  \return Reference to this matrix.
	 */
	template <typename Derived>
	Matrix& operator=(const Eigen::MatrixBase<Derived>& inMatrix)
	{
		mMatrix = inMatrix;
		return *this;
	}

	//! Return a reference to the Eigen matrix.
	inline Eigen::MatrixXd& eigen()
	{
		return mMatrix;
	}

	//! Return a const reference to the Eigen matrix.
	inline const Eigen::MatrixXd& eigen() const
	{
		return mMatrix;
	}

	virtual const std::string& getName() const;
	void setName(const std::string& inName);

	virtual bool        isEqual(const Object& inRightObj) const;
	virtual void        read(Beagle::XML::ConstIterator inIter);
	virtual std::string serialize(bool inIndent=false, unsigned int inIndentWidth=0) const;
	virtual void        write(Beagle::XML::Streamer& ioStreamer, bool inIndent=true) const;

	void writeElement(Beagle::XML::Streamer& ioStreamer, const std::string& inTag="Matrix") const;

protected:

	Eigen::MatrixXd mMatrix;  //!< Matrix values.
	std::string     mName;    //!< Matrix name (empty if none).

	void parse(const std::string& inString);
	std::string writeValues() const;

};

}


#endif // Beagle_Core_Matrix_hpp
