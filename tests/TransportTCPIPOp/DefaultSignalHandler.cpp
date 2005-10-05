#include "DefaultSignalHandler.hpp"

DefaultSignalHandler::DefaultSignalHandler() 
{
  setAsHandler( eSigInt);
  setAsHandler( eSigTerm);
}

DefaultSignalHandler::~DefaultSignalHandler() 
{}

void 
DefaultSignalHandler::handleSignal(int inSignalNumber)
{
  throw "This is the default signal handler cleaning things up.";
}
