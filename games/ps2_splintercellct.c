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
#define SC_BASEPOINTER 0x7D5B6C	 //pointer to many things
#define SC_PLAYERBASE 0x50C //offset from playerbase

//offsets from camBase
#define SC_CAMY 0x220
#define SC_CAMX 0x224
#define SC_fov 0x320 //Field of view

static uint8_t PS2_SC_Status(void);
static void PS2_SC_Inject(void);

static const GAMEDRIVER GAMEDRIVER_INTERFACE =
	{
		"Splinter Cell - Chaos Theory",
		PS2_SC_Status,
		PS2_SC_Inject,
		1, // 1000 Hz tickrate
		0  // crosshair sway not supported for driver
};

const GAMEDRIVER *GAME_PS2_SPLINTERCELLCT = &GAMEDRIVER_INTERFACE;

static uint32_t playerBase = 0;
static uint32_t camBase = 0;
static float xAccumulator = 0.f;
static float yAccumulator = 0.f;


//==========================================================================
// Purpose: return 1 if game is detected
//==========================================================================
static uint8_t PS2_SC_Status(void)
{
	// SLUS_211.37; (0x93390)
	// SC3_OFF.ELF;


	return ((PS2_MEM_ReadWord(0x93390) == 0x534C5553&&
			PS2_MEM_ReadWord(0x93394) == 0x535F323131&&
			PS2_MEM_ReadWord(0x93398) == 0x2E33373B)||
					
			(PS2_MEM_ReadWord(0x93390) == 0x5343335F&&
			PS2_MEM_ReadWord(0x93394) == 0x4F46462E&&
			PS2_MEM_ReadWord(0x93398) == 0x454C463B));		  
			  
}

//==========================================================================
// Purpose: calculate mouse look and inject into current game
//==========================================================================
static void PS2_SC_Inject(void)
{

	if(xmouse == 0 && ymouse == 0) // if mouse is idle
		return;

	int16_t scale = 2;
	
	playerBase = PS2_MEM_ReadPointer(SC_BASEPOINTER);
	playerBase = PS2_MEM_ReadPointer(playerBase + SC_PLAYERBASE);
	playerBase = PS2_MEM_ReadPointer(playerBase + 0x8);
	playerBase = PS2_MEM_ReadPointer(playerBase + 0x1E4);

	float looksensitivity = (float)sensitivity;
	float fov = PS2_MEM_ReadFloat(playerBase + SC_fov) / 75.f;

	// while not aiming
	int16_t camY = PS2_MEM_ReadInt16(playerBase + SC_CAMY);
	int16_t camX = PS2_MEM_ReadInt16(playerBase + SC_CAMX);

	float camYf = (float)camY;
	float camXf = (float)camX;

	//update cam
	float ym = (float)(invertpitch ? ymouse : -ymouse);
	float dy = ym * looksensitivity * fov / scale;
	AccumulateAddRemainder(&camYf, &yAccumulator, ym, dy);
	float dx = (float)xmouse * looksensitivity * fov / scale;
	AccumulateAddRemainder(&camXf, &xAccumulator, (float)xmouse, dx);

	//write cam
	PS2_MEM_WriteInt16(playerBase + SC_CAMY, (int16_t)camYf);
	PS2_MEM_WriteInt16(playerBase + SC_CAMX, (int16_t)camXf);

}