
#include "RPGGameModeBase.h"
#include "RPGPlayerControllerBase.h"

ARPGGameModeBase::ARPGGameModeBase()
{
	
	PlayerControllerClass = ARPGPlayerControllerBase::StaticClass();//引擎自带函数，返回这个类的类对象
	bGameOver = false;
}

void ARPGGameModeBase::ResetLevel() 
{
	K2_DoRestart();
}

bool ARPGGameModeBase::HasMatchEnded() const 
{
	return bGameOver;
}

void ARPGGameModeBase::GameOver()
{
	if (bGameOver == false)
	{
		bGameOver = true;
		K2_OnGameOver();
	}
}