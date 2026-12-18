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
 *  \file   Beagle/Core/Vector.hpp
 *  \brief  Definition of class Vector.
 *  \author Christian Gagne
 *  \author Marc Parizeau
 *
 *  Declares Beagle::Vector, a column vector of doubles held in an
 *  Eigen::VectorXd, with the Beagle::Object interface (equality, XML).
 */


#ifndef Beagle_Core_Vector_hpp
#define Beagle_Core_Vector_hpp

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
 *  \class Vector Beagle/Core/Vector.hpp "Beagle/Core/Vector.hpp"
 *  \brief Column vector of doubles (an Eigen::VectorXd) with the Beagle Object interface.
 *  \ingroup Core
 *  \ingroup Adapt
 *
 *  The vector is held as an Eigen::VectorXd, reached with eigen(); use Eigen for
 *  element access and arithmetic, for example v.eigen()[i], v.eigen().size() or
 *  v.eigen().conservativeResize(n). This class adds equality and the XML reading
 *  and writing, in the format of the earlier PACC-based Beagle::Vector (up to
 *  4.0.0-alpha2). Its main users are CMA-ES (the Beagle::CMA::CMAValues of each
 *  deme, kept by Beagle::CMA::CMAHolder, hold the vectors \f$D\f$, \f$p_c\f$,
 *  \f$p_\sigma\f$ and the mean \f$\bar{x}\f$ as Vector objects, saved in
 *  milestones) and the selection weights of Beagle::CMA::MuWCommaLambdaCMAFltVecOp.
 *
 *  \par Text format
 *  write() writes the elements separated by `;`, each with 17 significant digits
 *  (std::numeric_limits<double>::max_digits10), so that they read back exactly:
 *  the vector \f$(1, 0.5, -2)^T\f$ is written `1;0.5;-2`, and an empty vector as
 *  an empty string; a non-finite element is written `nan`, `inf` or `-inf`.
 *  read() accepts any single character between two numbers, so `1,0.5,-2` reads
 *  the same, and blanks around the numbers; an element that is not a number is
 *  an error.
 *
 *  \par XML
 *  write() writes only the text, inside an element opened by the caller; the
 *  CMA-ES milestone writes \f$D\f$ as
 *  \code{.xml}
 *  <D>1;1;1</D>
 *  \endcode
 *  and read() is given the text node, not the element.
 *
 *  \sa Beagle::Matrix, Beagle::CMA::CMAHolder
 */
class Vector : public Object
{

public:

	//! Vector allocator type.
	typedef AllocatorT<Vector, Object::Alloc> Alloc;
	//! Vector handle type.
	typedef PointerT<Vector, Object::Handle> Handle;
	//! Vector bag type.
	typedef ContainerT<Vector, Object::Bag> Bag;

	explicit Vector(unsigned int inSize = 0, double inValue = 0.0);

	/*!
	 *  \brief Constructs a vector from an Eigen vector or expression.
	 *  \tparam Derived Eigen expression type; it must evaluate to a column vector.
	 *  \param inVector Eigen column vector or expression, evaluated and copied.
	 */
	template <typename Derived>
	Vector(const Eigen::MatrixBase<Derived>& inVector) :
		Object(),
		mVector(inVector)
	{ }

	//! Destructor.
	virtual ~Vector()
	{ }

	/*!
	 *  \brief Assigns an Eigen vector or expression to this vector.
	 *  \tparam Derived Eigen expression type; it must evaluate to a column vector.
	 *  \param inVector Eigen column vector or expression, evaluated and copied; the
	 *    size of this vector becomes the size of \p inVector.
	 *  \return Reference to this vector.
	 */
	template <typename Derived>
	Vector& operator=(const Eigen::MatrixBase<Derived>& inVector)
	{
		mVector = inVector;
		return *this;
	}

	/*!
	 *  \brief Returns the Eigen vector that holds the values.
	 *  \return Reference to the Eigen vector, for reading and changing the values.
	 */
	inline Eigen::VectorXd& eigen()
	{
		return mVector;
	}

	/*!
	 *  \brief Returns the Eigen vector that holds the values, read-only.
	 *  \return Const reference to the Eigen vector.
	 */
	inline const Eigen::VectorXd& eigen() const
	{
		return mVector;
	}

	virtual bool        isEqual(const Object& inRightObj) const;
	virtual void        read(Beagle::XML::ConstIterator inIter);
	virtual std::string serialize(bool inIndent = false, unsigned int inIndentWidth = 0) const;
	virtual void        write(Beagle::XML::Streamer& ioStreamer, bool inIndent = true) const;

protected:

	Eigen::VectorXd mVector;  //!< Vector values.
};

}


#endif // Beagle_Core_Vector_hpp
