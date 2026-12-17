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
 *  \file   Beagle/Core/Matrix.hpp
 *  \brief  Definition of the class Matrix.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Matrix, a matrix of doubles held in an Eigen::MatrixXd that
 *  can be compared, read and written as a Beagle::Object.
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
 *  m.eigen().transpose(). This class adds equality, the XML reading and writing,
 *  in the format of the earlier PACC-based Beagle::Matrix (up to 4.0.0-alpha2),
 *  and an optional name, written as the `name` attribute by writeElement(). Its
 *  main user is CMA-ES: the rotation matrix B of Beagle::CMA::CMAValues is a
 *  Matrix, saved in milestones.
 *
 *  \par Text format
 *  The elements are written in row order, rows separated by `;`, elements of a
 *  row by `,`, each with 17 significant digits so that they read back exactly.
 *  The 2 x 3 matrix
 *  \f[ \left( \begin{array}{ccc} 1 & 2 & 3 \\ 4 & 5 & 6 \end{array} \right) \f]
 *  is written `1,2,3;4,5,6`. When reading, commas and white space both separate
 *  elements, so `1 2 3 ; 4 5 6` is the same matrix. A matrix with no element
 *  (zero rows or zero columns) is written as an empty string, which parse()
 *  turns into a 0 x 0 matrix. An element left with no text, however, is not read
 *  as an empty matrix: read() then keeps the matrix's previous values.
 *
 *  \par XML
 *  write() writes only the text, inside an element opened by the caller; the
 *  CMA-ES milestone writes B as
 *  \code{.xml}
 *  <B>1,0;0,1</B>
 *  \endcode
 *  writeElement() writes a whole element with the PACC attributes:
 *  \code{.xml}
 *  <Matrix name="B" rows="2" cols="2">1,0;0,1</Matrix>
 *  \endcode
 *  read() accepts both forms, and the bare text node (see read()).
 *
 *  \sa Beagle::Vector, Beagle::CMA::CMAValues
 */
class Matrix : public Object
{

public:

	//! Matrix allocator type.
	typedef AllocatorT<Matrix, Object::Alloc>
		Alloc;
	//! Matrix handle type.
	typedef PointerT<Matrix, Object::Handle>
		Handle;
	//! Matrix bag type.
	typedef ContainerT<Matrix, Object::Bag>
		Bag;

	explicit Matrix(unsigned int inRows = 0,
	                unsigned int inCols = 0,
	                double       inValue = 0.0);

	/*!
	 *  \brief Constructs a matrix from an Eigen matrix or expression, with no name.
	 *  \param inMatrix Eigen matrix or expression whose value is copied.
	 */
	template <typename Derived>
	Matrix(const Eigen::MatrixBase<Derived>& inMatrix) :
		Object(),
		mMatrix(inMatrix)
	{ }

	//! Destructor.
	virtual ~Matrix()
	{ }

	/*!
	 *  \brief Assigns the value of an Eigen matrix or expression; the name is kept.
	 *  \param inMatrix Eigen matrix or expression whose value is copied; the
	 *    dimensions follow it.
	 *  \return Reference to this matrix.
	 */
	template <typename Derived>
	Matrix& operator=(const Eigen::MatrixBase<Derived>& inMatrix)
	{
		mMatrix = inMatrix;
		return *this;
	}

	/*!
	 *  \brief Returns the Eigen matrix that holds the values.
	 *  \return Reference to the Eigen matrix, which may be resized or modified.
	 */
	inline Eigen::MatrixXd& eigen()
	{
		return mMatrix;
	}

	/*!
	 *  \brief Returns the Eigen matrix that holds the values.
	 *  \return Constant reference to the Eigen matrix.
	 */
	inline const Eigen::MatrixXd& eigen() const
	{
		return mMatrix;
	}

	virtual const std::string& getName() const;
	void                       setName(const std::string& inName);

	virtual bool        isEqual(const Object& inRightObj) const;
	virtual void        read(Beagle::XML::ConstIterator inIter);
	virtual std::string serialize(bool inIndent = false, unsigned int inIndentWidth = 0) const;
	virtual void        write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

	void writeElement(Beagle::XML::Streamer& ioStreamer, const std::string& inTag = "Matrix") const;

protected:

	Eigen::MatrixXd mMatrix;  //!< Matrix values.
	std::string     mName;    //!< Matrix name, written by writeElement() (empty if none).

	void        parse(const std::string& inString);
	std::string writeValues() const;
};

}


#endif // Beagle_Core_Matrix_hpp
