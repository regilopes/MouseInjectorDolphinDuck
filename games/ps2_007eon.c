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

#define TAU 6.2831853f // 0x40C90FDB

//all bases below need 'Mouse Injector Required' PCSX2 patch on
#define EON_ONFOOT_BASE 0x1FFF018 
#define EON_SNIPER_BASE 0x1FFF038 
#define EON_RAPEL_BASE 0x1FFF058 
#define EON_WALL_BASE 0x1FFF088 
#define EON_RETICLE_BASE 0x1FFF0A8

#define EON_ONFOOT_CAMY 0xB8
#define EON_ONFOOT_CAMX 0xBC

#define EON_WALL_CAMY 0xC4
#define EON_WALL_CAMX 0xC8

#define EON_SNIPER_CAMY 0x1C0
#define EON_SNIPER_CAMX 0xC4

#define EON_RAPEL_CAMY 0xFC
#define EON_RAPEL_CAMX 0x100

#define EON_RETICLE_Y 0x15B4
#define EON_RETICLE_X 0x15B0

#define EON_TANK_MG_Y 0x1DA4640
#define EON_TANK_CANNON_Y 0x1DA4648
#define EON_TANK_X 0x1DA464C


#define EON_SNIPER_ZOOM 0x4D258C


static uint8_t PS2_EON_Status(void);
static void PS2_EON_Inject(void);

static const GAMEDRIVER GAMEDRIVER_INTERFACE =
{
	"007: Everything Or Nothing",
	PS2_EON_Status,
	PS2_EON_Inject,
	1, // 1000 Hz tickrate
	0 // crosshair sway not supported for driver
};

const GAMEDRIVER *GAME_PS2_007EVERYTHINGORNOTHING = &GAMEDRIVER_INTERFACE;

static uint32_t camBase = 0;
static uint32_t sniperBase = 0;
static uint32_t rapelBase = 0;
static uint32_t wallBase = 0;
static uint32_t reticleBase = 0;

//==========================================================================
// Purpose: return 1 if game is detected
//==========================================================================
static uint8_t PS2_EON_Status(void)
{
	//printf("93390: %08X\n", PS2_MEM_ReadWord(0x15B90));
	
	//SLUS_207.51;
	return (PS2_MEM_ReadWord(0x15B90) == 0x534C5553U && 
			PS2_MEM_ReadWord(0x15B94) == 0x5F323037U &&
			PS2_MEM_ReadWord(0x15B98) == 0x2E35313BU);
}
//==========================================================================
// Purpose: calculate mouse look and inject into current game
//==========================================================================

static uint8_t PS2_EON_DetectOnfootBase(void)
{
	uint32_t tempCamBase = PS2_MEM_ReadPointer(EON_ONFOOT_BASE);

	// TODO: sanity check
	if (tempCamBase){
	 	camBase = tempCamBase;
	 	return 1;
	}

	return 0;
}

static uint8_t PS2_EON_DetectSniperBase(void)
{
	uint32_t tempSniperBase = PS2_MEM_ReadPointer(EON_SNIPER_BASE);

	// TODO: sanity check
	if (tempSniperBase){
	 	sniperBase = tempSniperBase;
	 	return 1;
	}

	return 0;
}

static uint8_t PS2_EON_DetectRapelBase(void)
{
	uint32_t tempRapelBase = PS2_MEM_ReadPointer(EON_RAPEL_BASE);

	// TODO: sanity check
	if (tempRapelBase){
	 	rapelBase = tempRapelBase;
	 	return 1;
	}

	return 0;
}

static uint8_t PS2_EON_DetectReticleBase(void)
{
	uint32_t tempReticleBase = PS2_MEM_ReadPointer(EON_RETICLE_BASE);
	//printf("vehicleBase %08X\n", tempVehicleBase);
	
	//printf("VehicleXbase %08X\n", VehicleXbase);
	//printf("BarrelYbase %08X\n", BarrelYbase);
	

	// TODO: sanity check
	if (tempReticleBase){
	 	reticleBase = tempReticleBase;
	 	return 1;
	}

	return 0;
}

static uint8_t PS2_EON_DetectWallBase(void)
{
	uint32_t tempWallBase = PS2_MEM_ReadPointer(EON_WALL_BASE);

	// TODO: sanity check
	if (tempWallBase){
	 	wallBase = tempWallBase;
	 	return 1;
	}

	return 0;
}

static void PS2_EON_Inject(void)
{

	if(xmouse == 0 && ymouse == 0) // if mouse is idle
		return;

	float looksensitivity = (float)sensitivity / 180.f;

	float fov = 1.f;

	float sniperZoom = (PS2_MEM_ReadFloat(EON_SNIPER_ZOOM)) / (1.100000143f);

	//camBase = PS2_MEM_ReadPointer(EON_ONFOOT_BASE);
	//sniperBase = PS2_MEM_ReadPointer(EON_SNIPER_BASE);
	//reticleBase = PS2_MEM_ReadPointer(EON_RETICLE_BASE);
	
	if(PS2_MEM_ReadUInt16(0x100028) == 0x6473 && // is on tank rail level
	    PS2_MEM_ReadUInt8(0x488a2c) == 0x0 && // is in mission
	    PS2_MEM_ReadUInt8(0x44C5C4) == 0x0){ // is playing (not paused) 

	float tankmgY = PS2_MEM_ReadFloat(EON_TANK_MG_Y);
	float tankcannonY = PS2_MEM_ReadFloat(EON_TANK_CANNON_Y);
	float tankX = PS2_MEM_ReadFloat(EON_TANK_X);
	

	tankmgY += (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / 1600.f * fov;
	tankcannonY += (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / 1000.f * fov;
	tankX += (float)xmouse * looksensitivity / 2.f * fov / 500.f;

	PS2_MEM_WriteFloat(EON_TANK_MG_Y, (float)tankmgY);
	PS2_MEM_WriteFloat(EON_TANK_CANNON_Y, (float)tankcannonY);
	PS2_MEM_WriteFloat(EON_TANK_X, (float)tankX);
	}
	
	if(PS2_EON_DetectOnfootBase()){
	//walking, running, crouched
	float camY = PS2_MEM_ReadFloat(camBase + EON_ONFOOT_CAMY);
	float camX = PS2_MEM_ReadFloat(camBase + EON_ONFOOT_CAMX);
	
	camY += (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / 2.f * fov / 500.f;
	camX -= (float)xmouse * looksensitivity / 2.f * fov / 500.f;
	
	PS2_MEM_WriteFloat(camBase + EON_ONFOOT_CAMY, (float)camY);
	PS2_MEM_WriteFloat(camBase + EON_ONFOOT_CAMX, (float)camX);
	}
	
	if(PS2_EON_DetectSniperBase()){
	float sniperY = PS2_MEM_ReadFloat(sniperBase + EON_SNIPER_CAMY);
	float sniperX = PS2_MEM_ReadFloat(sniperBase + EON_SNIPER_CAMX);

	sniperY += (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / 2.f * fov / 100.f / sniperZoom;
	sniperX -= (float)xmouse * looksensitivity / 2.f * fov / 2.f / sniperZoom;
		
	PS2_MEM_WriteFloat(sniperBase + EON_SNIPER_CAMY, (float)sniperY);
	PS2_MEM_WriteFloat(sniperBase + EON_SNIPER_CAMX, (float)sniperX);
	}

	if(PS2_EON_DetectRapelBase()){
	float rapelY = PS2_MEM_ReadFloat(rapelBase + EON_RAPEL_CAMY);
	float rapelX = PS2_MEM_ReadFloat(rapelBase + EON_RAPEL_CAMX);

	rapelY -= (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / 400.f * fov;
	rapelX += (float)xmouse * looksensitivity / 400.f * fov;
		
	//PS2_MEM_WriteFloat(rapelBase + EON_RAPEL_CAMY, (float)rapelY);
	//PS2_MEM_WriteFloat(rapelBase + EON_RAPEL_CAMX, (float)rapelX);
	}

		
	if(PS2_EON_DetectReticleBase()){
	float reticleY = PS2_MEM_ReadFloat(reticleBase + EON_RETICLE_Y);
	float reticleX = PS2_MEM_ReadFloat(reticleBase + EON_RETICLE_X);
	
	reticleY -= (float)(invertpitch ? -ymouse : ymouse) * looksensitivity * fov;
	reticleX -= (float)xmouse * looksensitivity * fov;

	PS2_MEM_WriteFloat(reticleBase + EON_RETICLE_Y, (float)reticleY);
	PS2_MEM_WriteFloat(reticleBase + EON_RETICLE_X, (float)reticleX);
	}

	//when pressed against the wall, cover
	if(PS2_EON_DetectWallBase()){
	float wallY = PS2_MEM_ReadFloat(wallBase + EON_WALL_CAMY);
	float wallX = PS2_MEM_ReadFloat(wallBase + EON_WALL_CAMX);
	
	wallY += (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / 1000.f * fov;
	wallX -= (float)xmouse * looksensitivity / 1000.f * fov;
	
	PS2_MEM_WriteFloat(wallBase + EON_WALL_CAMY, (float)wallY);
	PS2_MEM_WriteFloat(wallBase + EON_WALL_CAMX, (float)wallX);
	}
}