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
// #define BF2_CAM_BASE_PTR 0x782B98
#define BF2_SLOT_BASE 0xB6450C
#define BF2_VEHICLE_BASE 0x6244B0
#define BF2_SOLDIER_BASE 0xB295F0
#define BF2_INPUT_BASE 0xB2A020
//#define BF2_CAM_BASE_PTR 0xF0100 // Needs "Mouse Injector Required" patch active.
// offsets from soldierCamBase
#define BF2_CAMX 0x4
#define BF2_CAMY 0x8
#define BF2_SOLDIER_BASE_SANITY1 -0x30
#define BF2_SOLDIER_BASE_SANITY2 -0x20


// offsets from vehicleCamBaseY and vehicleCamBaseX
#define BF2_VEHICLEY 0x50
#define BF2_BARRELY 0x170
#define BF2_VEHICLESINX 0x54
#define BF2_VEHICLECOSX 0x5C

//not offsets
#define BF2_FOV 0x77B3E8
#define BF2_SLOT 0xB6450C
#define BF2_ONVEHICLE 0x75D4EB

//addresses used on the code cave patch for the right analog input injection
#define BF2_CC_INPUTY 0x008D06C4 //most vehicles weapons use this one
#define BF2_CC_INPUTX 0x008D06C8 //most vehicles weapons use this one
#define BF2_CC_HINPUTX 0x008D06CC //humvee machinegun needs this one

static uint8_t PS2_BF2_Status(void);
static uint8_t PS2_BF2_DetectCamBase(void);
static void PS2_BF2_Inject(void);

static const GAMEDRIVER GAMEDRIVER_INTERFACE =
{
	"Battlefield 2: Modern Combat",
	PS2_BF2_Status,
	PS2_BF2_Inject,
	1, // 1000 Hz tickrate
	0 // crosshair sway not supported for driver
};

const GAMEDRIVER *GAME_PS2_BATTLEFIELD2 = &GAMEDRIVER_INTERFACE;

static uint32_t soldierCamBase = 0;
static uint32_t vehicleCamBase = 0;
static uint32_t VehicleYbase = 0;
static uint32_t BarrelYbase = 0;
static uint32_t VehicleXbase = 0;
static uint32_t inputBase = 0;

static float inputY = 0.f;
static float inputX = 0.f;
static float hInputX = 0.f;




//==========================================================================
// Purpose: return 1 if game is detected
//==========================================================================
static uint8_t PS2_BF2_Status(void)
{
	// SLUS_210.26
	return (PS2_MEM_ReadWord(0x00093390) == 0x534C5553U && 
			PS2_MEM_ReadWord(0x00093394) == 0x5F323130U &&
			PS2_MEM_ReadWord(0x00093398) == 0x2E32363BU);
}

static uint8_t PS2_BF2_DetectSoldierCamBase(void)
{
	//read the current slot in use (main, left, lower, right, upper)
	uint32_t slot = PS2_MEM_ReadPointer(BF2_SLOT);
	//printf("slot: %08X\n", slot);
	slot = PS2_MEM_ReadUInt(slot + 0x4F8);


	uint32_t tempSoldierCamBase = PS2_MEM_ReadUInt(BF2_SOLDIER_BASE) + 0x1C8; // 1AD86B0 + 1C8 = 1AD8878
	tempSoldierCamBase = PS2_MEM_ReadUInt(tempSoldierCamBase)+(slot * 4); // 1DDA760
	tempSoldierCamBase = PS2_MEM_ReadUInt(tempSoldierCamBase); // 7F8EF0
	tempSoldierCamBase = PS2_MEM_ReadUInt(tempSoldierCamBase) + 0x1C; // 1B11420 + 1C = 1B1143C
	tempSoldierCamBase = PS2_MEM_ReadUInt(tempSoldierCamBase);

	//printf("tempsoldiercambase: %8x\n", tempSoldierCamBase);

	// TODO: sanity check
	if (tempSoldierCamBase){
	 	soldierCamBase = tempSoldierCamBase;
	 	return 1;
	}

	//return 0;
}

static uint8_t PS2_BF2_DetectInputBase(void)
{
	uint32_t tempInputBase = PS2_MEM_ReadUInt(BF2_INPUT_BASE);
	tempInputBase = PS2_MEM_ReadUInt(tempInputBase + 0x48);

	// TODO: sanity check
	if (tempInputBase){
	 	inputBase = tempInputBase;
	 	return 1;
	}

	return 0;
}

static uint8_t PS2_BF2_DetectVehicleBase(void)
{
	uint32_t tempVehicleBase = PS2_MEM_ReadUInt(BF2_VEHICLE_BASE);
	tempVehicleBase = PS2_MEM_ReadUInt(tempVehicleBase + 0x90);
	tempVehicleBase = PS2_MEM_ReadUInt(tempVehicleBase + 0x4);
	tempVehicleBase = PS2_MEM_ReadUInt(tempVehicleBase + 0x110);
	//printf("vehicleBase %08X\n", tempVehicleBase);
	
		VehicleYbase = PS2_MEM_ReadUInt(tempVehicleBase + 0xC4); //for Y axis
	
		VehicleXbase = PS2_MEM_ReadUInt(tempVehicleBase + 0xE8); //for X axis
			BarrelYbase = PS2_MEM_ReadUInt(VehicleXbase + 0x7C); //for tank barrel Y axis
			BarrelYbase = PS2_MEM_ReadUInt(BarrelYbase + 0x4); //for tank barrel Y axis
		VehicleXbase = PS2_MEM_ReadUInt(VehicleXbase + 0xC4); //for X axis
	//printf("VehicleXbase %08X\n", VehicleXbase);
	//printf("BarrelYbase %08X\n", BarrelYbase);
	

	// TODO: sanity check
	if (tempVehicleBase){
	 	vehicleCamBase = tempVehicleBase;
	 	return 1;
	}

	return 0;
}

static void PS2_BF2_Inject(void)
{
	// TODO: tank barrel
	// TODO: turrets
	//			static
	//			car mounted

	if(xmouse == 0 && ymouse == 0) // if mouse is idle
	 	return;
	
	// if (!PS2_BF2_DetectSoldierCamBase()) // if no camera base detected
	//  	return;

	float looksensitivity = (float)sensitivity / 40.f;
	float scale = 500.f;
	float fov = PS2_MEM_ReadFloat(BF2_FOV) / 54.82500076f;

	

	//--------------------------------------------------------------------------------	
	//changing in-game sensitivity
	//PS2_MEM_WriteUInt(0xB626CC, 768); 

	// const float TAU = 2.0 * acos(-1.0);

	// float sinX = PS2_MEM_ReadFloat(0x1AFBF64);
	// float cosX = PS2_MEM_ReadFloat(0x1AFBF6C);

	
	// float radAngle = atan2(sinX, cosX);

	// if(radAngle < 0.0)
	// 	radAngle += TAU;
	

	//printf("radAngle: %f\n", radAngle);

	
	
	if(PS2_MEM_ReadUInt8(BF2_ONVEHICLE)){
		//if (PS2_BF2_DetectInputBase()){
		if (PS2_BF2_DetectVehicleBase()){

			float vehicleY = PS2_MEM_ReadFloat(VehicleYbase + BF2_VEHICLEY);
			float vehicleSinX = PS2_MEM_ReadFloat(VehicleXbase + BF2_VEHICLESINX);
			//printf("vehicleSinX: %f\n", vehicleSinX);
			float vehicleCosX = PS2_MEM_ReadFloat(VehicleXbase + BF2_VEHICLECOSX);
			//printf("vehicleCosX: %f\n", vehicleCosX);

			float vehicleAngle = atan2f(vehicleSinX, vehicleCosX);

			

			vehicleY += (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / scale * fov / 6.f;
			vehicleAngle -= (float)xmouse * looksensitivity / scale * fov / 6.f;

			PS2_MEM_WriteFloat(VehicleYbase + BF2_VEHICLEY, (float)vehicleY);
			//if(PS2_MEM_ReadUInt16(0x734328) == 0x9999)
				PS2_MEM_WriteFloat(BarrelYbase + BF2_BARRELY, (float)vehicleY); //for tank barrel

			PS2_MEM_WriteFloat(VehicleXbase + BF2_VEHICLESINX, sinf(vehicleAngle));
			PS2_MEM_WriteFloat(VehicleXbase + BF2_VEHICLECOSX, cosf(vehicleAngle));

//--------------------------------------------------------------------------------------------------------------
		    //faking Right Analog input to move camera on vehicles.
			inputY = PS2_MEM_ReadFloat(BF2_CC_INPUTY);
			inputY -= (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / scale * fov;
			inputY *= 0.9f;
			inputY = ClampFloat(inputY, -0.01f, 0.01f);

			inputX = PS2_MEM_ReadFloat(BF2_CC_INPUTX);
			inputX += (float)xmouse * looksensitivity / scale * fov;
			inputX *= 0.9f;
			inputX = ClampFloat(inputX, -0.01f, 0.01f);

			hInputX = PS2_MEM_ReadFloat(BF2_CC_HINPUTX);
			hInputX += (float)xmouse * looksensitivity / scale * fov;
			hInputX *= 0.9f;
			//hInputX += (float)rx * looksensitivity / 32767.f * fov;
			hInputX = ClampFloat(hInputX, -0.01f, 0.01f);

			PS2_MEM_WriteFloat(BF2_CC_INPUTY, (float)inputY);
			PS2_MEM_WriteFloat(BF2_CC_INPUTX, (float)inputX);
			PS2_MEM_WriteFloat(BF2_CC_HINPUTX, (float)hInputX);
		}	
	}

	if (PS2_BF2_DetectSoldierCamBase()){
		//on foot soldier camera update
		float camX = PS2_MEM_ReadFloat(soldierCamBase + BF2_CAMX);
		camX += (float)xmouse * looksensitivity / scale * fov / 2.f;
		float camY = PS2_MEM_ReadFloat(soldierCamBase + BF2_CAMY);
		camY -= (float)(invertpitch ? -ymouse : ymouse) * looksensitivity / scale * fov / 2.f;
	
	
		PS2_MEM_WriteFloat(soldierCamBase + BF2_CAMX, (float)camX);
		PS2_MEM_WriteFloat(soldierCamBase + BF2_CAMY, (float)camY);
	}
}