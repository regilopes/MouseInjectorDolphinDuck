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
#include "../main.h"
#include "../memory.h"
#include "../mouse.h"
#include "../joystick.h"
#include "game.h"

#define PI 3.14159265f // 0x40490FDB

// pointers
#define H2_GLOBALBASE 0x4da038	 //pointer to many things
#define H2_CAMBASEX 0x01fe179c	 //camX
#define H2_SCOPEBASE 0x01ff73f0	 //camX


// States
#define H2_PAUSESTATE 0x5108C8 // paused or not
#define H2_MAPSTATE 0x508B70 // map opened or not
#define H2_CUTSCENESTATE 0x5080f0 // in cutscene or not 
#define H2_SCOPESTATE 0x124 //looking into binocular/scope or not (playerBase offset)
#define H2_LEANSTATE 0x1545 //side leaning (globalBase offset)



// cam offsets from playerBase
#define H2_CAMY 0xD54     //third person
#define H2_FPY 0x13E4     //first person
#define H2_SCOPEY 0x1580  //scope/binoculars
#define H2_LADDERY 0xB10  //while climbing ladder
#define H2_LADDERX 0xB0C  //while climbing ladder


// cam offsets from camBaseX
#define H2_CAMXSIN 0x0
#define H2_CAMXCOS 0x8

#define H2_CAMXSINB 0x20 //needed to fix body animation
#define H2_CAMXCOSB 0x18 //needed to fix body animation


#define H2_ZOOM 0x568 //offset from globalBase

static uint8_t PS2_H2_Status(void);
static void PS2_H2_Inject(void);

static const GAMEDRIVER GAMEDRIVER_INTERFACE =
	{
		"Hitman 2: Silent Assassin",
		PS2_H2_Status,
		PS2_H2_Inject,
		1, // 1000 Hz tickrate
		0  // crosshair sway not supported for driver
};

const GAMEDRIVER *GAME_PS2_HITMAN2 = &GAMEDRIVER_INTERFACE;

static uint32_t globalBase = 0;
static uint32_t camBaseX = 0;
static uint32_t playerBase = 0;
static uint8_t leanState = 0;


//==========================================================================
// Purpose: return 1 if game is detected
//==========================================================================
static uint8_t PS2_H2_Status(void)
{
	// SLUS_203.74; (0x93390)
	// STARTUP.ELF; 
	// SCE_DD\SCE_D

	// 53 54 41 52 | 54 55 50 2E | 45 4C 46 3B
	return ((PS2_MEM_ReadWord(0x93390) == 0x53544152&&
			PS2_MEM_ReadWord(0x93394) == 0x5455502E&&
			PS2_MEM_ReadWord(0x93398) == 0x454C463B)||
			
			(PS2_MEM_ReadWord(0x93390) == 0x5343455F&&
			PS2_MEM_ReadWord(0x93394) == 0x44445C53&&
			PS2_MEM_ReadWord(0x93398) == 0x43455F44)||
			
			(PS2_MEM_ReadWord(0x93390) == 0x534C5553&&
			PS2_MEM_ReadWord(0x93394) == 0x5F323033&&
			PS2_MEM_ReadWord(0x93398) == 0x2E37343B));		  
			  
}

//==========================================================================
// Purpose: calculate mouse look and inject into current game
//==========================================================================
static void PS2_H2_Inject(void)
{
	
	if(xmouse == 0 && ymouse == 0) // if mouse is idle
	   		return;

	if(PS2_MEM_ReadUInt8(H2_PAUSESTATE) == 0x01) //paused or inventory
		return;

	if(PS2_MEM_ReadUInt8(H2_CUTSCENESTATE) == 0x01) //in cutscene
		return;

	if(PS2_MEM_ReadUInt8(H2_MAPSTATE) == 0x01) //in map view
		return;

	// //60FPS
	// if(PS2_MEM_ReadUInt8(0x508090) == 0x02)
	// 	PS2_MEM_WriteUInt8(0x508090, 0x01);

	//DISABLE AIM ASSIST
	//if(PS2_MEM_ReadUInt(0x00144E98) == 0x45000002)
	//	PS2_MEM_WriteUInt(0x00144E98, 0x00000000);

	// if(PS2_MEM_ReadUInt(0x00144F98) == 0xAE120010)
	// 	PS2_MEM_WriteUInt(0x00144F98, 0x00000000);
		

	
	globalBase = PS2_MEM_ReadPointer(H2_GLOBALBASE);

	playerBase = PS2_MEM_ReadPointer(globalBase + 0x20);
	playerBase = PS2_MEM_ReadPointer(playerBase + 0x54);
	playerBase = PS2_MEM_ReadPointer(playerBase + 0x654);

	camBaseX = PS2_MEM_ReadPointer(globalBase + 0x1A0);
	camBaseX = PS2_MEM_ReadPointer(camBaseX + 0x8);
	camBaseX = PS2_MEM_ReadPointer(camBaseX + 0x50);

	leanState = PS2_MEM_ReadUInt8(globalBase + H2_LEANSTATE);
	

	float zoom = PS2_MEM_ReadFloat(globalBase + H2_ZOOM);
	float looksensitivity = (float)sensitivity;


	float camY = PS2_MEM_ReadFloat(playerBase + H2_CAMY);

	float scopeY = PS2_MEM_ReadFloat(playerBase + H2_SCOPEY);

	float fpY = PS2_MEM_ReadFloat(playerBase + H2_FPY);

	float ladderY = PS2_MEM_ReadFloat(playerBase + H2_LADDERY);
	float ladderX = PS2_MEM_ReadFloat(playerBase + H2_LADDERX);


	float camXsin = PS2_MEM_ReadFloat(camBaseX + H2_CAMXSIN);
	float camXcos = PS2_MEM_ReadFloat(camBaseX + H2_CAMXCOS);
	float angle = atan2f(camXsin, camXcos);


	//update cam
	scopeY += (float)(!invertpitch ? -ymouse : ymouse) * looksensitivity * zoom / 300.f;
	scopeY = ClampFloat(scopeY, -88.f, 88.f);

	camY += (float)(!invertpitch ? ymouse : -ymouse) * looksensitivity * zoom / 15000.f;
	camY = ClampFloat(camY, -1.04719758f, 1.431169987f);

	fpY += (float)(!invertpitch ? -ymouse : ymouse) * looksensitivity * zoom / 15000.f;
	fpY = ClampFloat(fpY, -1.22173059f, 1.22173059f);


	angle += (float)xmouse * looksensitivity * zoom / 15000.f;

	ladderX -= (float)xmouse * looksensitivity * zoom / 15000.f;
	ladderY = camY;
	
	camXsin = sinf(angle);
	camXcos = cosf(angle);

	if(leanState == 0x20 || leanState == 0x40){ //leaning to left or right
		if(xmouse == 0 && ymouse == 0) // if mouse is idle
	   		return;
		ladderY = ClampFloat(ladderY, -0.785f, 0.785f);
		//camY = ClampFloat(camY, -0.785f, 0.785f);
	}else{
		PS2_MEM_WriteFloat(camBaseX + H2_CAMXSIN, (float)camXsin);
		PS2_MEM_WriteFloat(camBaseX + H2_CAMXCOS, (float)camXcos);
		PS2_MEM_WriteFloat(camBaseX + H2_CAMXSINB, (float)-camXsin);
		PS2_MEM_WriteFloat(camBaseX + H2_CAMXCOSB, (float)camXcos);
	}

	
	PS2_MEM_WriteFloat(playerBase + H2_CAMY, (float)camY);
	
	if(PS2_MEM_ReadUInt8(playerBase + H2_SCOPESTATE) == 0x0)
	PS2_MEM_WriteFloat(globalBase + H2_ZOOM, 1.17f);
	
	
	PS2_MEM_WriteFloat(playerBase + H2_SCOPEY, (float)scopeY);
	
	PS2_MEM_WriteFloat(playerBase + H2_FPY, (float)fpY);

	
	PS2_MEM_WriteFloat(playerBase + H2_LADDERY, (float)ladderY);
	PS2_MEM_WriteFloat(playerBase + H2_LADDERX, (float)ladderX);

}