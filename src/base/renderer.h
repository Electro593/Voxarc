/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include "file.h"
#include "mesh.h"
#include "ui.h"

#include <platform/platform.h>
#include <platform/shared.h>
#include <shared.h>
#include <util/memory.h>
#include <util/vector.h>

typedef enum shader_id {
	ShaderID_P3,
	ShaderID_PC2,
	ShaderID_PC3,
	ShaderID_PT3,
	ShaderID_Glyph,
	ShaderID_PNM3,

	Shader_Count
} shader_id;

extern c08 *ShaderPaths[];

typedef struct shader {
	mesh Mesh;

	datetime VertLastModified;
	datetime FragLastModified;

	u32 Program;
	b08 Initialized;
} shader;

typedef struct renderer_state {
	u32 VAO;
	u32 VBO;
	u32 EBO;

	shader Shaders[Shader_Count];

	m4x4r32 OrthographicMatrix;
	m4x4r32 PerspectiveMatrix;
	m4x4r32 ViewMatrix;

	v2u32 WindowSize;

	heap *Heap;

	assetpack Assetpack;

	HEAP(ui_component) Components;

	ui_font Font;
	u32		ObjectIndex;
} renderer_state;

typedef struct game_state	  game_state;
typedef struct renderer_state renderer_state;

void Renderer_Draw(
	struct platform_state *Platform,
	struct game_state	  *Game,
	r32					   FPS
);
void Renderer_Init(struct platform_state *Platform);
void Renderer_Deinit(struct platform_state *Platform);
void Renderer_Resize(
	v2u32	 NewSize,
	m4x4r32 *OrthographicMatrix,
	m4x4r32 *PerspectiveMatrix
);
void Renderer_SetUniform_V3r32(u32 ShaderID, u32 Uniform, v3r32 Value);
void Renderer_SetUniform_M4x4r32(
	u32		ShaderID,
	u32		Uniform,
	u32		Count,
	b08		Transpose,
	m4x4r32 Value
);
