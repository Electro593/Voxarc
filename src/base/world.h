/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "mesh.h"

#include <shared.h>
#include <util/memory.h>
#include <util/scalar.h>
#include <util/vector.h>
#define BLOCK_TEXTURE_PREFIX "assets/blocks/"

#define BLOCK_TYPES    \
	ENUM(TEST, test)   \
	ENUM(GRASS, grass) \
	ENUM(DIRT, dirt)   \
	ENUM(STONE, stone)

typedef enum block_type {
	BLOCK_NONE,

#define ENUM(EnumName, FileName) BLOCK_##EnumName,
	BLOCK_TYPES
#undef ENUM

		BLOCK_Count
} block_type;

extern c08 *BlockTexturePaths[BLOCK_Count];

typedef struct chunk {
	v3s32 Pos;
	HEAP(block_type) Blocks;
	mesh_object Object;
} chunk;

typedef union region_node {
	u16 Chunks[8];
	u16 Children[8];
} region_node;

typedef struct region {
	v3s32 Pos;
	HEAP(chunk) Chunks;
	HEAP(region_node) Nodes;
} region;

extern v3u32 ChunkDims;
extern v3u32 RegionDims;

b08 GetChunk(region *Region, v3s32 Pos, u32 *ChunkIndexOut);
chunk *AddChunkToRegion(region *Region, v3s32 ChunkPos);
void MakeChunk(
	heap   *Heap,
	region *Region,
	mesh   *Mesh,
	v3s32	ChunkPos,
	u32	   *TextureBytes
);
b08 CollidesWithBlock(
	chunk Chunk,
	v3u32 BlockPos,
	v3r32 PosInChunk,
	v3r32 PlayerSize
);
void MakeNonVoxelChunk(
	heap   *Heap,
	random *Random,
	region *Region,
	mesh   *Mesh,
	v3s32	ChunkPos
);
