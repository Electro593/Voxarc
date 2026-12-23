/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "renderer.h"
#include "world.h"

#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>
#include <util/vector.h>

typedef struct game_state {
	timestamp LastTime;

	b08 Key1WasDown;
	b08 KeySpaceWasDown;
	b08 TouchingGround;

	heap  *WorldHeap;
	region Region;

	// TODO: Split pos into PosInRegion, PosInChunk, and PosInBlock. The
	// first two should be s32, the last should be r32. That way, no floating
	// point issues crop up
	v3r32 Dir;
	v3r32 Pos;
	v3s32 AimBlock;
	b08	  AimBlockValid;
	u32	  AimBlockObjectIndex;
	u32	  CrosshairObjectIndex;
	v3r32 Velocity;
	v3r32 Acceleration;
	r32	  Mass;
	r32	  Gravity;

	b08	  Flying;
	v2s32 PrevCursorPos;

	u32 TimeOfDay;

	vptr MemoryBase;
	u64	 MemorySize;

} game_state;

extern game_state	  _G;
extern renderer_state _R;
