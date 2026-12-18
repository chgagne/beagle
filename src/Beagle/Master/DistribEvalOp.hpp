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
 *  \file   beagle/Distrib/Master/DistribEvalOp.hpp
 *  \brief  Definition of class DistribEvalOp.
 *  \author Christian Gagne <cgagne@gmail.com>
 *  \author Marc Dubreuil <mdubreuil@gmail.com>
 *  $Revision: 1.5 $
 *  $Date: 2007/09/24 20:33:00 $
 */

#ifndef Beagle_Distrib_Master_DistribEvalOp_hpp
#define Beagle_Distrib_Master_DistribEvalOp_hpp

#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/EvaluationOp.hpp"
#include "Beagle/Master/EvolClient.hpp"


namespace Beagle
{
namespace Distrib
{
namespace Master
{

/*!
 *  \class DistribEvalOp beagle/Distrib/DistribEvalOp.hpp "beagle/Distrib/DistribEvalOp.hpp"
 *  \brief Operator for distributing evaluations of fitness to cruncher clients.
 *  \ingroup DBMS
 *
 *  DistribEvalOp is called after either BootStrapBeginOp or MainLoopBeginOp.
 */
class DistribEvalOp : public Beagle::EvaluationOp
{

public:

	//! DistribEvalOp allocator type.
	typedef Beagle::AllocatorT<DistribEvalOp,Beagle::EvaluationOp::Alloc>
	Alloc;
	//! DistribEvalOp handle type.
	typedef Beagle::PointerT<DistribEvalOp,Beagle::EvaluationOp::Handle>
	Handle;
	//! DistribEvalOp bag type.
	typedef Beagle::ContainerT<DistribEvalOp,Beagle::EvaluationOp::Bag>
	Bag;

	explicit DistribEvalOp(std::string inName="DBMS-DistribEvalOp",
	                       std::string inDefaultAppName="dbeagle-app",
	                       std::string inDefaultVersion = "");
	virtual ~DistribEvalOp()
	{ }

	virtual void init(Beagle::System& ioSystem);
	virtual void operate(Beagle::Deme& ioDeme, Beagle::Context& ioContext);
	virtual void registerParams(Beagle::System& ioSystem);

	virtual Fitness::Handle    evaluate(Individual& inIndividual, Context& ioContext);
	virtual Individual::Handle breed(Individual::Bag& inBreedingPool,
	                                 BreederNode::Handle inChild,
	                                 Context& ioContext);
	virtual float              getBreedingProba(BreederNode::Handle inChild);
	virtual Fitness::Handle    test(Individual::Handle inIndividual, System::Handle ioSystem);

protected:

	std::string             mDefaultAppName;   //!< Default application's name.
	Beagle::String::Handle  mAppName;          //!< Handle to the application's name.
	std::string             mDefaultVersion;   //!< Default version value of the client
	Beagle::String::Handle  mVersion;          //!< Handle to the version value of the client
	Beagle::String::Handle  mServerIP;         //!< Handle to the DAGS server's IP address
	Beagle::UInt::Handle    mServerPort;       //!< Handle to the DAGS server's port number
	Beagle::UInt::Handle    mNumberRetry;      //!< Handle to the number of retry before cancelling connections
	Beagle::UInt::Handle    mCompressionLevel; //!< Handle to the to compression level used for send/receive messages
	Beagle::UInt::Handle    mVivaHOFSize;      //!< Handle to the size of the Vivarium Hall-Of-Fame
	Beagle::UInt::Handle    mDemeHOFSize;      //!< Handle to the size of the Deme Hall-Of-Fame
};

}
}
}


#endif // Beagle_Distrib_Master_DistribEvalOp_hpp

