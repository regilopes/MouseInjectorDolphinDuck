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
#include "game.h"

#define PI 3.14159265f // 0x40490FDB
#define TAU 6.2831853f // 0x40C90FDB

#define ACLR_ROTY 0x1D072A0
#define ACLR_ROTX 0x1D052D4

#define ACLR_INGAME_FLAG 0x1270

static uint8_t PS2_ACLR_Status(void);
static void PS2_ACLR_Inject(void);

static const GAMEDRIVER GAMEDRIVER_INTERFACE =
{
	"Armored Core Last Raven",
	PS2_ACLR_Status,
	PS2_ACLR_Inject,
	1, // 1000 Hz tickrate
	0 // crosshair sway not supported for driver
};

const GAMEDRIVER *GAME_PS2_ARMOREDCORELASTRAVEN = &GAMEDRIVER_INTERFACE;

//==========================================================================
// Purpose: return 1 if game is detected
//==========================================================================
static uint8_t PS2_ACLR_Status(void)
{
	//SLUS_213.38;
	return (PS2_MEM_ReadWord(0x00093390) == 0x534C5553U && 
			PS2_MEM_ReadWord(0x00093394) == 0x5F323133U &&
			PS2_MEM_ReadWord(0x00093398) == 0x2E33383BU);
}
//==========================================================================
// Purpose: calculate mouse look and inject into current game
//==========================================================================
static void PS2_ACLR_Inject(void)
{
	if(xmouse == 0 && ymouse == 0) // if mouse is idle
		return;

	float looksensitivity = (float)sensitivity / 40.f;
	float scale = 400.f;

	if (PS2_MEM_ReadUInt(ACLR_INGAME_FLAG) != 0x66)
	 	return;

	float rotX = PS2_MEM_ReadFloat(ACLR_ROTX);
	float rotY = PS2_MEM_ReadFloat(ACLR_ROTY);

	rotX += (float)xmouse * looksensitivity / scale;
	rotY -= (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / scale;

	rotY = ClampFloat(rotY, -1.17809999f, 1.17809999);

	while (rotX > PI)
		rotX -= TAU;
	while (rotX < -PI)
		rotX += TAU;

	PS2_MEM_WriteFloat(ACLR_ROTX, (float)rotX);
	PS2_MEM_WriteFloat(ACLR_ROTY, (float)rotY);
}