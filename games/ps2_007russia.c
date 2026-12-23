//===========================================================
// Mouse Injector for Dolphin
//==========================================================================
// Copyright (C) 2019-2020 Carnivorous
// All rights reserved.
//
// Mouse Injector is free software; you can redistribute it and/or modify it
// under the terms of the GNU General Public License as published by the Free
// Software Foundation; either version 2 of the License, or (at your option)
// any later version.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
// or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License
// for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program; if not, visit http://www.gnu.org/licenses/gpl-2.0.html
//==========================================================================
#include <stdint.h>
#include <math.h>
#include "../main.h"
#include "../memory.h"
#include "../mouse.h"
#include "game.h"

#define PI 3.14159265f // 0x40490FDB
#define TAU 6.2831853f // 0x40C90FDB

//all bases below need 'Mouse Injector Required' PCSX2 patch on
#define FRWL_ONFOOT_BASE 0x1FFF018 
#define FRWL_WALL_BASE 0x1FFF038 
#define FRWL_RETICLE_BASE 0x1FFF058
#define FRWL_SNIPERY_BASE 0x1FFF078 //code cave
//#define FRWL_RAPEL_BASE 0x1FFF0A8

//these doesn't need 'Mouse Injector Required' PCSX2 patch on
#define FRWL_LOCKEDON_FLAG_BASE 0x600280
#define FRWL_FOCUS_FLAG_BASE 0x624A30
//#define FRWL_RETICLE_FLAG_BASE 0x600280
#define FRWL_TURRET_BASE 0x600280
#define FRWL_JETPACKY_BASE 0x6ABA58
#define FRWL_WEAPONS_BASE 0x600280 //Bazooka, Grenade, Sonic, SniperX, JetpackX
//#define FRWL_SNIPER_BASE 0x600280 //pointerfinder app


#define FRWL_LOCKEDON_FLAG 0x288//offset from FRWL_LOCKEDON_FLAG_BASE
#define FRWL_FOCUS_FLAG -0x600 //offset from FRWL_FOCUS_FLAG_BASE
#define FRWL_WALL_FLAG 0xABB58E
#define FRWL_PLAYING_FLAG 0x72CC0C // 5 = menus, 6 = playing/loading, 7 =  cutscenes

#define FRWL_ONFOOT_CAMY 0xF4
#define FRWL_ONFOOT_CAMX 0xF8

#define FRWL_WALL_CAMY 0x90
#define FRWL_WALL_CAMX 0x94

#define FRWL_RETICLE_Y 0xD4
#define FRWL_RETICLE_X 0xD0

#define FRWL_WEAPONS_Y 0xC

#define FRWL_SNIPER_Y 0x5C
#define FRWL_SNIPER_X 0xC4
#define FRWL_SNIPER_ZOOM 0x3E4

#define FRWL_RAPEL_CAMY 0xFC
#define FRWL_RAPEL_CAMX 0x100

#define FRWL_TANK_MG_Y 0x1DA4640
#define FRWL_TANK_CANNON_Y 0x1DA4648
#define FRWL_TANK_X 0x1DA464C


static uint8_t PS2_FRWL_Status(void);
static void PS2_FRWL_Inject(void);

static const GAMEDRIVER GAMEDRIVER_INTERFACE =
{
	"007: From Russia With Love",
	PS2_FRWL_Status,
	PS2_FRWL_Inject,
	1, // 1000 Hz tickrate
	0 // crosshair sway not supported for driver
};

const GAMEDRIVER *GAME_PS2_007FROMRUSSIA = &GAMEDRIVER_INTERFACE;

static uint32_t camBase = 0;
static uint32_t wallBase = 0;
static uint32_t reticleBase = 0;
//static uint32_t reticleFlagBase = 0;
static uint32_t sniperBase = 0;
static uint32_t lockedonBase = 0;
static uint32_t focusBase = 0;
static uint32_t turretBaseY = 0;
static uint32_t turretBaseX = 0;
static uint32_t jetpackBaseY = 0;
static uint32_t sniperBaseY = 0;
static uint32_t sniperZoomBase = 0;
static uint32_t weaponsBaseX = 0;
static uint32_t weaponsBaseY = 0;

//==========================================================================
// Purpose: return 1 if game is detected
//==========================================================================
static uint8_t PS2_FRWL_Status(void)
{
	//SLUS_212.82;
	//printf("93390: %08X\n", PS2_MEM_ReadWord(0x00093390));

	return (PS2_MEM_ReadWord(0x00093390) == 0x534C5553U && 
			PS2_MEM_ReadWord(0x00093394) == 0x5F323132U &&
			PS2_MEM_ReadWord(0x00093398) == 0x2E38323BU);
}

//==========================================================================
// Purpose: calculate pointers
//==========================================================================
static uint8_t PS2_FRWL_DetectOnfootBase(void)
{
	uint32_t tempCamBase = PS2_MEM_ReadPointer(FRWL_ONFOOT_BASE);
	
	// TODO: sanity check
	if (tempCamBase >= 0x00100000 && 
		tempCamBase < 0x01FFF000){
		PS2_MEM_WriteUInt(FRWL_ONFOOT_BASE, 0x00000000);
	 	camBase = tempCamBase;
	 	return 1;
	}

	return 0;
}
/////////////////////////////////////////////////////////////////////////////////////////////////
static uint8_t PS2_FRWL_DetectReticleBase(void)
{
	uint32_t tempReticleBase = PS2_MEM_ReadPointer(FRWL_RETICLE_BASE);
		
	// TODO: sanity check
	if (tempReticleBase >= 0x00100000 && 
		tempReticleBase < 0x01FFF000){
		PS2_MEM_WriteUInt(FRWL_RETICLE_BASE, 0x00000000);
	 	reticleBase = tempReticleBase;
	 	return 1;
	}

	return 0;
}
/////////////////////////////////////////////////////////////////////////////////////////////////
static uint8_t PS2_FRWL_DetectWallBase(void)
{
	uint32_t tempWallBase = PS2_MEM_ReadPointer(FRWL_WALL_BASE);
	
	// TODO: sanity check
	if (tempWallBase >= 0x00100000 && 
		tempWallBase < 0x01FFF000){
		PS2_MEM_WriteUInt(FRWL_WALL_BASE, 0x00000000);
	 	wallBase = tempWallBase;
	 	return 1;
	}

	return 0;
}
/////////////////////////////////////////////////////////////////////////////////////////////////
static uint8_t PS2_FRWL_DetectTurretBase(void)
{
	uint32_t tempTurretBase = PS2_MEM_ReadPointer(FRWL_TURRET_BASE);
	
	tempTurretBase = PS2_MEM_ReadPointer(tempTurretBase + 0x9F8);
	tempTurretBase = PS2_MEM_ReadPointer(tempTurretBase + 0x18);
	tempTurretBase = PS2_MEM_ReadPointer(tempTurretBase + 0x188);
	tempTurretBase = PS2_MEM_ReadPointer(tempTurretBase + 0x50);
		uint32_t tempTurretYBase = PS2_MEM_ReadPointer(tempTurretBase + 0xC);
		uint32_t tempTurretXBase = PS2_MEM_ReadPointer(tempTurretBase);

	// TODO: sanity check
	if (tempTurretYBase >= 0x00100000 && tempTurretYBase < 0x01FFF000 &&
		tempTurretXBase >= 0x00100000 && tempTurretXBase < 0x01FFF000){

	 	turretBaseY = tempTurretYBase;
		turretBaseX = tempTurretXBase;
	 	return 1;
	}

	return 0;
}
/////////////////////////////////////////////////////////////////////////////////////////////////
static uint8_t PS2_FRWL_DetectWeaponsBaseY(void)
{
	uint32_t tempWeaponsYBase = PS2_MEM_ReadPointer(FRWL_WEAPONS_BASE);
	tempWeaponsYBase = PS2_MEM_ReadPointer(tempWeaponsYBase + 0x140);
	tempWeaponsYBase = PS2_MEM_ReadPointer(tempWeaponsYBase);
	
	// TODO: sanity check
	if (tempWeaponsYBase >= 0x00100000 && tempWeaponsYBase < 0x01FFF000){
	 	weaponsBaseY = tempWeaponsYBase;
	 	return 1;
	}

	return 0;
}
/////////////////////////////////////////////////////////////////////////////////////////////////
//Bazooka,Sniper,Grenade,Jetpack
static uint8_t PS2_FRWL_DetectWeaponsBaseX(void)
{
	uint32_t tempWeaponsBaseX = PS2_MEM_ReadPointer(FRWL_WEAPONS_BASE);
	tempWeaponsBaseX = PS2_MEM_ReadPointer(tempWeaponsBaseX + 0x9F8);
	tempWeaponsBaseX = PS2_MEM_ReadPointer(tempWeaponsBaseX + 0x38);
	tempWeaponsBaseX = PS2_MEM_ReadPointer(tempWeaponsBaseX + 0x4);
	
	
	// printf("tempJetpackXBase: %08X\n", tempJetpackXBase);

	// TODO: sanity check
	if (tempWeaponsBaseX >= 0x00100000 && tempWeaponsBaseX < 0x01FFF000){
	 	weaponsBaseX = tempWeaponsBaseX;
	 	return 1;
	}

	return 0;
}
/////////////////////////////////////////////////////////////////////////////////////////////////
static uint8_t PS2_FRWL_DetectJetpackBase(void)
{
	
	uint32_t tempJetpackYBase = PS2_MEM_ReadPointer(FRWL_JETPACKY_BASE);
	tempJetpackYBase = PS2_MEM_ReadPointer(tempJetpackYBase + 0x414);
	tempJetpackYBase = PS2_MEM_ReadPointer(tempJetpackYBase + 0xC);
	tempJetpackYBase = PS2_MEM_ReadPointer(tempJetpackYBase + 0x28);
	tempJetpackYBase = PS2_MEM_ReadPointer(tempJetpackYBase);
		
	// printf("tempJetpackXBase: %08X\n", tempJetpackXBase);

	// TODO: sanity check
	if (tempJetpackYBase >= 0x00100000 && tempJetpackYBase < 0x01FFF000){
	 	jetpackBaseY = tempJetpackYBase;
	 	return 1;
	}

	return 0;
}
/////////////////////////////////////////////////////////////////////////////////////////////////
static uint8_t PS2_FRWL_DetectSniperBaseY(void)
{
	uint32_t tempSniperBaseY = PS2_MEM_ReadPointer(FRWL_SNIPERY_BASE);

	uint32_t tempSniperZoomBase = PS2_MEM_ReadPointer(0x600280);
 	tempSniperZoomBase = PS2_MEM_ReadPointer(tempSniperZoomBase + 0x140);
		
	// TODO: sanity check
	if (tempSniperBaseY >= 0x00100000 && 
		tempSniperBaseY < 0x01FFF000){
		PS2_MEM_WriteUInt(FRWL_SNIPERY_BASE, 0x00000000);
	 	sniperBaseY = tempSniperBaseY;
		sniperZoomBase = tempSniperZoomBase;
	 	return 1;
	}

	return 0;
}

//==========================================================================
// Purpose: calculate mouse look and inject into current game
//==========================================================================
static void PS2_FRWL_Inject(void)
{	
	uint8_t isPlaying = PS2_MEM_ReadUInt8(FRWL_PLAYING_FLAG);

	if(isPlaying != 0x6)
		return;

	if(xmouse == 0 && ymouse == 0)
		return;

	float looksensitivity = (float)sensitivity / 180.f;

	float fov = 1.f;

	lockedonBase = PS2_MEM_ReadPointer(FRWL_LOCKEDON_FLAG_BASE);
	focusBase = PS2_MEM_ReadPointer(FRWL_FOCUS_FLAG_BASE);

	uint8_t lockedonFlag = PS2_MEM_ReadUInt8(lockedonBase + FRWL_LOCKEDON_FLAG);
	uint8_t focusFlag = PS2_MEM_ReadUInt8(focusBase + FRWL_FOCUS_FLAG);
	uint32_t currentWeapon = PS2_MEM_ReadInt(0x6AD978);
	uint32_t currentMission = PS2_MEM_ReadInt(0x10FD48);
	uint32_t turretFlag = PS2_MEM_ReadInt(0xCFAC70);
	uint8_t wallFlag = PS2_MEM_ReadInt(FRWL_WALL_FLAG);
	//uint8_t reticleFlag = PS2_MEM_ReadInt(reticleFlagBase);

	// printf("lockedonFlag: %02X\n", lockedonFlag);
	// printf("wallfocusFlag: %02X\n", wallfocusFlag);
	//printf("reticleFlag: %08X\n", reticleFlag);

/////////////////////////////////////////////////////////////////////////////////////////////////
	//if(PS2_FRWL_DetectOnfootBase()){
	if(PS2_FRWL_DetectOnfootBase() &&
	lockedonFlag == 0x0 //&&
	// wallFlag == 0x0 &&//not on a wall
	// focusFlag == 0x0//not locked on, not focus
	){
	//walking, running, crouched
	float camY = PS2_MEM_ReadFloat(camBase + FRWL_ONFOOT_CAMY);
	float camX = PS2_MEM_ReadFloat(camBase + FRWL_ONFOOT_CAMX);

		if (!isnan(camX) && !isnan(camY) && 
			fabsf(camX) <= 0.054f &&
			fabsf(camY) <= 0.054f) {
	
		camY += (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / 2.f * fov / 500.f;
		camX -= (float)xmouse * looksensitivity / 2.f * fov / 500.f;
		
		PS2_MEM_WriteFloat(camBase + FRWL_ONFOOT_CAMY, (float)camY);
		PS2_MEM_WriteFloat(camBase + FRWL_ONFOOT_CAMX, (float)camX);
		}
	}
//////////////////////////////////////////////////////////////////////////////////////////////	
	//if(PS2_FRWL_DetectWallBase()){
	//when pressed against the wall, cover
	if(PS2_FRWL_DetectWallBase() &&
	     wallFlag == 0x1){	  //on wall
			
		float wallY = PS2_MEM_ReadFloat(wallBase + FRWL_WALL_CAMY);
		float wallX = PS2_MEM_ReadFloat(wallBase + FRWL_WALL_CAMX);

		if (!isnan(wallX) && !isnan(wallY) && 
			fabsf(wallX) <= 80.0f &&
			fabsf(wallY) <= 60.0f) {
			
			wallY += (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / 2.f * fov;
			wallX -= (float)xmouse * looksensitivity / 2.f * fov;
			
			PS2_MEM_WriteFloat(wallBase + FRWL_WALL_CAMY, (float)wallY);
			PS2_MEM_WriteFloat(wallBase + FRWL_WALL_CAMX, (float)wallX);
		}
	}
//////////////////////////////////////////////////////////////////////////////////////////////
	//if(PS2_FRWL_DetectReticleBase()){
	//Focus shot
	if(PS2_FRWL_DetectReticleBase() &&
	   //PS2_FRWL_DetectReticleFlagBase() &&
	   (focusFlag == 0x2 || focusFlag == 0x3) //on focus aiming mode
	){ 
	float reticleY = PS2_MEM_ReadFloat(reticleBase + FRWL_RETICLE_Y);
	float reticleX = PS2_MEM_ReadFloat(reticleBase + FRWL_RETICLE_X);

	//printf("reticleBase: %08X\n",reticleBase);

		if (!isnan(reticleX) &&	!isnan(reticleY) //&& 
			//fabsf(reticleX) <= 0.41f &&
			//fabsf(reticleY) <= 2.01f
		){
	
		reticleY -= (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / 100.f;
		reticleX += (float)xmouse * looksensitivity / 100.f;

		PS2_MEM_WriteFloat(reticleBase + FRWL_RETICLE_Y, (float)reticleY);
		PS2_MEM_WriteFloat(reticleBase + FRWL_RETICLE_X, (float)reticleX);
		}
	}

//////////////////////////////////////////////////////////////////////////////////////////////
	if(PS2_FRWL_DetectTurretBase()){
	// if(PS2_FRWL_DetectTurretBase() &&
	//   (turretFlag == 0x1 ||
	//    currentMission == 0x65646E75 ||//mission: underground 
	//    currentMission == 0x64726F62) //mission: border
	// ){ 
	float turretY = PS2_MEM_ReadFloat(turretBaseY);
	float turretSinX = PS2_MEM_ReadFloat(turretBaseX + 0x4);
	float turretCosX = PS2_MEM_ReadFloat(turretBaseX + 0xC);

	//printf("turretBaseY: %08X\n",turretBaseY);
	//printf("turretBaseX: %08X\n",turretBaseX);

	//printf("turretXBase: %08X\n",turretXBase);

		if (!isnan(turretSinX) && !isnan(turretCosX) &&	!isnan(turretY) && 
			//fabsf(turretSinX) <= 1.000000119f && fabsf(turretCosX) <= 1.000000119f &&
			fabsf(turretY) <= 0.39f) {
	
			float turretAngle = atan2f(turretSinX, turretCosX);

			turretY += (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / 500.f * fov;
			turretAngle -= (float)xmouse * looksensitivity / 500.f * fov;
					
		PS2_MEM_WriteFloat(turretBaseY, (float)turretY);
		PS2_MEM_WriteFloat(turretBaseX + 0x4, (float)sinf(turretAngle));
		PS2_MEM_WriteFloat(turretBaseX + 0xC, (float)cosf(turretAngle));
		}
	}



//////////////////////////////////////////////////////////////////////////////////////////////
	if(PS2_FRWL_DetectWeaponsBaseY() &&
	   PS2_FRWL_DetectWeaponsBaseX()&&
	   (currentWeapon == 0x6F7A6142 || //equipping bazooka
		currentWeapon == 0x6E657247 || //equipping grenade
		currentWeapon == 0x696E6F53)&&   //equipping sonic cufflinks
		lockedonFlag == 0x1//is aiming
	){


	float weaponsY = PS2_MEM_ReadFloat(weaponsBaseY + FRWL_WEAPONS_Y);
	float weaponsSinX = PS2_MEM_ReadFloat(weaponsBaseX + 0x10);
	float weaponsCosX = PS2_MEM_ReadFloat(weaponsBaseX + 0x18);

	
	//printf("weaponsBaseY: %08X\n",weaponsBaseY);
	//printf("bazookaBaseX: %08X\n",bazookaBaseX);
	// printf("bazookaBaseY: %08X\n",bazookaBaseY);
	
	weaponsY += (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / 500.f * fov;
	
	float weaponsAngle = atan2f(weaponsSinX, weaponsCosX);
	
	weaponsAngle -= (float)xmouse * looksensitivity / 500.f * fov;
	
	PS2_MEM_WriteFloat(weaponsBaseY + FRWL_WEAPONS_Y, (float)weaponsY);
	
	PS2_MEM_WriteFloat(weaponsBaseX + 0x10, (float)sinf(weaponsAngle));
	PS2_MEM_WriteFloat(weaponsBaseX + 0x18, (float)cosf(weaponsAngle));
	PS2_MEM_WriteFloat(weaponsBaseX + 0x30, (float)-cosf(weaponsAngle));
	PS2_MEM_WriteFloat(weaponsBaseX + 0x38, (float)sinf(weaponsAngle));
	}

 //////////////////////////////////////////////////////////////////////////////////////////////

 	if(PS2_FRWL_DetectJetpackBase() &&
	   PS2_FRWL_DetectWeaponsBaseX() &&
	   PS2_MEM_ReadUInt8(0xABB976) == 1//using jetpack
	   ){ 
		float jetpackY = PS2_MEM_ReadFloat(jetpackBaseY + 0x44);
		float jetpackSinX = PS2_MEM_ReadFloat(weaponsBaseX + 0x10);
		float jetpackCosX = PS2_MEM_ReadFloat(weaponsBaseX + 0x18);

		
		//printf("jetpackBaseX: %08X\n",jetpackBaseX);
		//printf("jetpackBaseY: %08X\n",jetpackBaseY);

		//printf("jetpackY: %f\n",jetpackY);
		
		jetpackY += (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / 10.f * fov;
		
		float jetpackAngle = atan2f(jetpackSinX, jetpackCosX);
		
		jetpackAngle -= (float)xmouse * looksensitivity / 200.f * fov;
		
		PS2_MEM_WriteFloat(jetpackBaseY + 0x44, (float)jetpackY);
		
		PS2_MEM_WriteFloat(weaponsBaseX + 0x10, (float)sinf(jetpackAngle));
		PS2_MEM_WriteFloat(weaponsBaseX + 0x18, (float)cosf(jetpackAngle));
		PS2_MEM_WriteFloat(weaponsBaseX + 0x30, (float)-cosf(jetpackAngle));
		PS2_MEM_WriteFloat(weaponsBaseX + 0x38, (float)sinf(jetpackAngle));
	}
/////////////////////////////////////////////////////////////////////////////////////////////////

	if(PS2_FRWL_DetectSniperBaseY() &&
	   PS2_FRWL_DetectWeaponsBaseX()&&
	   currentWeapon == 0x70696E53  &&//equipping sniper
	   PS2_MEM_ReadUInt8(0x00986B8C) == 0xFF  //aiming w/ scope
	){
		float sniperY = PS2_MEM_ReadFloat(sniperBaseY + FRWL_SNIPER_Y);
		float sniperSinX = PS2_MEM_ReadFloat(weaponsBaseX + 0x10);
		float sniperCosX = PS2_MEM_ReadFloat(weaponsBaseX + 0x18);
		float sniperZoom = PS2_MEM_ReadFloat(sniperZoomBase + FRWL_SNIPER_ZOOM);

		if(
			!isnan(sniperSinX) &&	
			!isnan(sniperY) &&
			!isnan(sniperZoom) &&
			fabsf(sniperSinX) <= 1.01f &&
			fabsf(sniperY) <= 1.05719758f &&
			fabsf(sniperZoom) <= 10.01f &&
			fabsf(sniperZoom) >= 0.09f
		){

		float sniperAngle = atan2f(sniperSinX, sniperCosX);
	
		sniperY += (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / 300.f / sniperZoom;
		sniperAngle -= (float)xmouse * looksensitivity / 300.f / sniperZoom;		
		
		
		PS2_MEM_WriteFloat(sniperBaseY + FRWL_SNIPER_Y, (float)sniperY);
		
		PS2_MEM_WriteFloat(weaponsBaseX + 0x10, (float)sinf(sniperAngle));
		PS2_MEM_WriteFloat(weaponsBaseX + 0x18, (float)cosf(sniperAngle));
		PS2_MEM_WriteFloat(weaponsBaseX + 0x30, (float)-cosf(sniperAngle));
		PS2_MEM_WriteFloat(weaponsBaseX + 0x38, (float)sinf(sniperAngle));
		}
	}

//printf("scope: %08X\n",PS2_MEM_ReadUInt(0x08F56508));



	// if(PS2_MEM_ReadUInt8(0xC3F1F0) == 1 //using jetpack on underground mission
	// 	){
	// //input simulation for jetpack
	// float inputY = PS2_MEM_ReadFloat(0x0986B7C);
	// float inputX = PS2_MEM_ReadFloat(0x0986B78);

	// inputY += (float)(invertpitch ? -ymouse : ymouse) * looksensitivity;
	// inputY *= 0.9f;
	// inputX += (float)xmouse * looksensitivity / 8.f;
	// inputX *= 0.9f;

	// PS2_MEM_WriteFloat(0x0986B7C, (float)inputY);
	// PS2_MEM_WriteFloat(0x0986B78, (float)inputX);
	// }
}