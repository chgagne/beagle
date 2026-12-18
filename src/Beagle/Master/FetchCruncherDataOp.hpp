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
 *  christian.gagne@gel.ulaval.ca
 *
 */

/*!
 *  \file   beagle/Distrib/Master/FetchCruncherDataOp.hpp
 *  \brief  Definition of class FetchCruncherDataOp.
 *  \author Christian Gagne <cgagne@gmail.com>
 *  \author Marc Dubreuil <mdubreuil@gmail.com>
 *  $Revision: 1.5 $
 *  $Date: 2007/09/24 20:33:00 $
 */

#ifndef Beagle_Distrib_Master_FetchCruncherDataOp_hpp
#define Beagle_Distrib_Master_FetchCruncherDataOp_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Operator.hpp"
#include "Beagle/Master/EvalClient.hpp"


namespace Beagle
{
namespace Distrib
{
namespace Master
{

/*!
 *  \class FetchCruncherDataOp beagle/Distrib/FetchCruncherDataOp.hpp "beagle/Distrib/FetchCruncherDataOp.hpp"
 *  \brief Operator that fetch a group of individuals to the DAGS server.
 *  \ingroup DBMS
 */
class FetchCruncherDataOp : public Beagle::Operator
{

public:

	//! FetchCruncherDataOp allocator type.
	typedef Beagle::AllocatorT<FetchCruncherDataOp,Beagle::Operator::Alloc>
	Alloc;
	//! FetchCruncherDataOp handle type.
	typedef Beagle::PointerT<FetchCruncherDataOp,Beagle::Operator::Handle>
	Handle;
	//! FetchCruncherDataOp bag type.
	typedef Beagle::ContainerT<FetchCruncherDataOp,Beagle::Operator::Bag>
	Bag;

	explicit FetchCruncherDataOp(std::string inName="DBMS-FetchCruncherDataOp",
	                             std::string inDefaultAppName="dbeagle-app",
	                             std::string inDefaultVersion = "");
	virtual ~FetchCruncherDataOp()
	{ }

	virtual void init(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);
	virtual void registerParams(Beagle::System& ioSystem);

protected:

	std::string             mDefaultAppName;   //!< Default application's name.
	Beagle::String::Handle  mAppName;          //!< Handle to the application's name.
	std::string             mDefaultVersion;   //!< Default version value of the client
	Beagle::String::Handle  mVersion;          //!< Handle to the version value of the client
	Beagle::String::Handle  mServerIP;         //!< Handle to the DAGS server's IP address
	Beagle::UInt::Handle    mServerPort;       //!< Handle to the DAGS server's port number
	Beagle::UInt::Handle    mCompressionLevel; //!< Handle to the to compression level used for send/receive messages
};

}
}
}


#endif // Beagle_Distrib_Master_FetchCruncherDataOp_hpp

