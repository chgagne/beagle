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
 *  \file   beagle/Distrib/Master/EvalClient.hpp
 *  \brief  Definition of class EvalClient.
 *  \author Christian Gagne <cgagne@gmail.com>
 *  \author Marc Dubreuil <mdubreuil@gmail.com>
 *  $Revision: 1.4 $
 *  $Date: 2007/08/08 19:26:33 $
 */

#ifndef Beagle_Distrib_Master_EvalClient_hpp
#define Beagle_Distrib_Master_EvalClient_hpp

#include <string>
#include <iostream>
#include <sstream>
#include <vector>

#include "PACC/Util/SignalHandler.hpp"
#include "PACC/Util/Timer.hpp"
#include "DAGS/Dags.hpp"
#include "Beagle/config.hpp"
#include "Beagle/macros.hpp"
#include "Beagle/Core/Object.hpp"
#include "Beagle/Core/AllocatorT.hpp"
#include "Beagle/Core/PointerT.hpp"
#include "Beagle/Core/ContainerT.hpp"
#include "Beagle/Core/Deme.hpp"
#include "Beagle/Core/Context.hpp"
#include "Beagle/Master/EnvironmentManager.hpp"


namespace Beagle
{
namespace Distrib
{
namespace Master
{

/*!
 *  \class EvalClient beagle/Distrib/EvalClient.hpp "beagle/Distrib/EvalClient.hpp"
 *  \brief Communication's layer of a cruncher client.
 *  \ingroup DBMS
 *
 *  This class interface with the DAGS library.  It translate jobs into
 *  individuals that Beagle can understand.  Received demes are just a sub-group
 *  of the original demes since they don't need every individuals to do
 *  fitness evaluation.
 */
class EvalClient : public DAGS::Client, public SignalHandler
{

public:

	static EvalClient* getSingleton();
	static void        logError(std::string inMessage);
	static void        setSingleton(EvalClient* inSingleton);
	virtual void       main(PACC::SignalHandler::SignalType inSignal);

	explicit EvalClient(std::string inServerIP="127.0.0.1",
	                    int inServerPort=9123,
	                    unsigned int inCompressLevel=0,
	                    std::string inVersion = "");

	void sendAndReceiveDeme();
	void terminate();

	/*!
	 *  \brief Get the current deme.
	 *  \return Handle of the current deme.
	 */
	Beagle::Deme::Handle getDeme() const
	{
		return mDeme;
	}

	/*!
	 *  \brief Get the context of the evolution.
	 *  \return Handle of the evolution's context.
	 */
	Beagle::Context::Handle getContext() const
	{
		return mContext;
	}

	/*!
	 *  \brief Get the jobs/individuals id of the received deme.
	 *  \return vector of job's id.
	 */
	const std::vector<unsigned int>& getIndivID() const
	{
		return mIndivID;
	}

	/*!
	 *  \brief Get the jobs/individuals id of the received deme.
	 *  \return vector of job's id.
	 */
	std::vector<unsigned int>& getIndivID()
	{
		return mIndivID;
	}

	/*!
	 *  \brief Get the received deme's id.
	 *  \return deme's id.
	 */
	unsigned int getDemeID() const
	{
		return mDemeID;
	}

	/*!
	 *  \brief Get the environment manager.
	 *  \return Handle of the environment manager.
	 */
	EnvironmentManager::Handle getEnvManager() const
	{
		return mEnvManager;
	}

	/*!
	 *  \brief Get the received deme's generation number.
	 *  \return deme's generation.
	 */
	unsigned int getGeneration() const
	{
		return mGeneration;
	}

	/*!
	 *  \brief Get if the deme's is valid/stored.
	 *  \return true if it is stored, false otherwise.
	 */
	inline bool isDemeStored() const
	{
		return mDemeStored;
	}

	/*!
	 *  \brief Set the current deme.
	 *  \param inDeme Handle of deme that will be set.
	 */
	void setDeme(Beagle::Deme::Handle inDeme)
	{
		mDeme = inDeme;
	}

	/*!
	 *  \brief Set the context of the evolution.
	 *  \param inContext Handle of the context that will be set.
	 */
	void setContext(Beagle::Context::Handle inContext)
	{
		mContext = inContext;
	}

	/*!
	 *  \brief Set the Environment manager.
	 *  \param inEnvManager Handle of the environment manager.
	 */
	void setEnvManager(EnvironmentManager::Handle inEnvManager)
	{
		mEnvManager = inEnvManager;
	}

protected:

	static EvalClient*          smSingleton; //!< static instance of the EvalClient
	EnvironmentManager::Handle  mEnvManager; //!< Handle to the Environment manager (read/write)
	Beagle::Deme::Handle        mDeme;       //!< Handle to the current deme
	Beagle::Context::Handle     mContext;    //!< Handle to the context of the evolution
	std::vector<unsigned int>   mIndivID;    //!< ID of the received jobs/individuals
	unsigned int                mDemeID;     //!< Deme's id
	unsigned int                mGeneration; //!< Deme's generation
	bool                        mDemeStored; //!< If the deme is valid
	PACC::Timer                 mTimeStart;  //!< Starting time of evaluation (n*Tf)
};

}
}
}


#endif // Beagle_Distrib_Master_EvalClient_hpp

