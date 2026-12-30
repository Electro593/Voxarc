/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so     *
*  use it at your own risk.                                                   *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include "renderer.h"

#include "file.h"
#include "mesh.h"
#include "module.h"
#include "ui.h"

#include <os.h>
#include <platform/opengl.h>
#include <platform/platform.h>
#include <platform/shared.h>
#include <shared.h>
#include <util/basic.h>
#include <util/file.h>
#include <util/memory.h>
#include <util/scalar.h>
#include <util/string.h>
#include <util/vector.h>

c08 *ShaderPaths[] = {
	SHADERS_DIR "p.vert",
	SHADERS_DIR "p.frag",
	SHADERS_DIR "pc2.vert",
	SHADERS_DIR "pc2.frag",
	SHADERS_DIR "pc3.vert",
	SHADERS_DIR "pc3.frag",
	SHADERS_DIR "pt.vert",
	SHADERS_DIR "pt.frag",
	SHADERS_DIR "glyph.vert",
	SHADERS_DIR "glyph.frag",
	SHADERS_DIR "pnc3.vert",
	SHADERS_DIR "pnc3.frag",
};

#ifdef _DEBUG
void
OpenGL_DebugCallback(
	opengl_debug_source	  Source,
	opengl_debug_type	  Type,
	u32					  Id,
	opengl_debug_severity Severity,
	s32					  Length,
	const char			 *Message,
	unused void			 *UserParam
)
{
	Stack_Push();
	string Sev = STR("UNKNOWN");
	switch (Severity) {
		case OPENGL_DEBUG_SEVERITY_NOTIFICATION: Sev = STR("DEBUG"); break;
		case OPENGL_DEBUG_SEVERITY_LOW		   : Sev = STR("INFO"); break;
		case OPENGL_DEBUG_SEVERITY_MEDIUM	   : Sev = STR("WARN"); break;
		case OPENGL_DEBUG_SEVERITY_HIGH		   : Sev = STR("ERROR"); break;
	}

	string Src = STR("<unknown source>");
	switch (Source) {
		case OPENGL_DEBUG_SOURCE_API: Src = STR("api"); break;
		case OPENGL_DEBUG_SOURCE_WINDOW_SYSTEM:
			Src = STR("window system");
			break;
		case OPENGL_DEBUG_SOURCE_SHADER_COMPILER:
			Src = STR("shader compiler");
			break;
		case OPENGL_DEBUG_SOURCE_THIRD_PARTY: Src = STR("third party"); break;
		case OPENGL_DEBUG_SOURCE_APPLICATION: Src = STR("application"); break;
		case OPENGL_DEBUG_SOURCE_OTHER		: Src = STR("other"); break;
	}

	string Typ = STR("<unknown type>");
	switch (Type) {
		case OPENGL_DEBUG_TYPE_ERROR: Typ = STR("error"); break;
		case OPENGL_DEBUG_TYPE_DEPRECATED_BEHAVIOR:
			Typ = STR("deprecated behavior");
			break;
		case OPENGL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:
			Typ = STR("undefined behavior");
			break;
		case OPENGL_DEBUG_TYPE_PORTABILITY: Typ = STR("portability"); break;
		case OPENGL_DEBUG_TYPE_PERFORMANCE: Typ = STR("performance"); break;
		case OPENGL_DEBUG_TYPE_OTHER	  : Typ = STR("other"); break;
		case OPENGL_DEBUG_TYPE_MARKER	  : Typ = STR("marker"); break;
		case OPENGL_DEBUG_TYPE_PUSH_GROUP : Typ = STR("push group"); break;
		case OPENGL_DEBUG_TYPE_POP_GROUP  : Typ = STR("pop group"); break;
	}

	string Err = FStringL("#%d", Id);
	if (Type == OPENGL_DEBUG_TYPE_ERROR) {
		switch (Id) {
			case OPENGL_ERROR_INVALID_ENUM : Err = STR("invalid enum"); break;
			case OPENGL_ERROR_INVALID_VALUE: Err = STR("invalid value"); break;
			case OPENGL_ERROR_INVALID_OPERATION:
				Err = STR("invalid operation");
				break;
			case OPENGL_ERROR_STACK_OVERFLOW:
				Err = STR("stack overflow");
				break;
			case OPENGL_ERROR_STACK_UNDERFLOW:
				Err = STR("stack underflow");
				break;
			case OPENGL_ERROR_OUT_OF_MEMORY: Err = STR("out of memory"); break;
		}
	}

	FPrintL(
		"[%s]\t[%d]\t[OpenGL]\t%s %s: %s: %s\n",
		Sev,
		GetOsThreadId(),
		Src,
		Typ,
		Err,
		CLEString((c08 *) Message, Length, STRING_ENCODING_ASCII)
	);
	Stack_Pop();
}
#endif

u32
Renderer_LoadProgram(c08 *VertFileName, c08 *FragFileName)
{
	Stack_Push();

	s32	   Result = FALSE, InfoLogLength;
	u32	   Vert = 0, Frag = 0;
	c08	  *ProgramErrorMessage;
	string VertCode, FragCode;

	u32 Program = OpenGL_CreateProgram();
	if (!Program) {
		FPrintL(
			"Failed to create an OpenGL program for [%s]/[%s]: code %#x\n",
			CString(VertFileName),
			CString(FragFileName),
			OpenGL_GetError()
		);
		return 0;
	}

	if (VertFileName) {
		Vert	 = OpenGL_CreateShader(GL_VERTEX_SHADER);
		VertCode = File_Read(VertFileName, 0, 0);
		OpenGL_ShaderSource(Vert, 1, (const char **) &VertCode.Text, NULL);
		OpenGL_CompileShader(Vert);
		OpenGL_AttachShader(Program, Vert);
	}

	if (FragFileName) {
		Frag	 = OpenGL_CreateShader(GL_FRAGMENT_SHADER);
		FragCode = File_Read(FragFileName, 0, 0);
		OpenGL_ShaderSource(Frag, 1, (const char **) &FragCode.Text, NULL);
		OpenGL_CompileShader(Frag);
		OpenGL_AttachShader(Program, Frag);
	}

	OpenGL_LinkProgram(Program);
	OpenGL_GetProgramiv(Program, GL_LINK_STATUS, &Result);
	if (!Result) {
		OpenGL_GetProgramiv(Program, GL_INFO_LOG_LENGTH, &InfoLogLength);
		ProgramErrorMessage = Stack_Allocate(InfoLogLength);
		OpenGL_GetProgramInfoLog(
			Program,
			InfoLogLength,
			NULL,
			ProgramErrorMessage
		);
		// TODO: Proper LogFatal
		Require(false, "%s", ProgramErrorMessage);
	}

	if (VertFileName) {
		OpenGL_DetachShader(Program, Vert);
		OpenGL_DeleteShader(Vert);
	}
	if (FragFileName) {
		OpenGL_DetachShader(Program, Frag);
		OpenGL_DeleteShader(Frag);
	}

	Stack_Pop();

	return Program;
}

void
Renderer_LoadShader(shader_id ShaderID, mesh_flags Flags)
{
	c08 *VertName = ShaderPaths[2 * ShaderID + 0];
	c08 *FragName = ShaderPaths[2 * ShaderID + 1];

	datetime VertTime, FragTime;
	b08		 HasTime = Platform_GetFileTime(VertName, 0, 0, &VertTime)
					&& Platform_GetFileTime(FragName, 0, 0, &FragTime);

	shader *Shader = &_R.Shaders[ShaderID];
	b32		N	   = Flags & MESH_HAS_NORMALS;
	b32		T	   = Flags & MESH_HAS_TEXTURES;
	b32		C	   = Flags & MESH_HAS_COLORS;
	b32		d3	   = Flags & MESH_HAS_PERSPECTIVE;
	b32		UI	   = Flags & MESH_IS_FOR_UI;

	b08 ShouldReload = !Shader->Initialized;

	if (HasTime) {
		ShouldReload |=
			Platform_CmpFileTime(Shader->VertLastModified, VertTime) == LESS
			|| Platform_CmpFileTime(Shader->FragLastModified, FragTime) == LESS;

		Shader->VertLastModified = VertTime;
		Shader->FragLastModified = FragTime;
	}

	if (ShouldReload) {
		if (Shader->Initialized) OpenGL_DeleteProgram(Shader->Program);

		Shader->Program = Renderer_LoadProgram(VertName, FragName);

		assetpack_atlas Atlas =
			FindFirstAssetFromExactTag(_R.Assetpack, TAG_ATLAS_DESC, &(u32){0})
				->Atlas;
		m4x4r32 VPMatrix = M4x4r32_Mul(_R.PerspectiveMatrix, _R.ViewMatrix);

		if (!Shader->Initialized) {
			if (T) Shader->Mesh.TextureIndex = 0;

			Mesh_Init(&Shader->Mesh, _R.Heap, &Shader->Program, Flags);
			Shader->Initialized = TRUE;

			if (T && !UI) {
				OpenGL_SamplerParameteri(
					Shader->Mesh.SamplerObject,
					GL_TEXTURE_WRAP_T,
					GL_CLAMP_TO_EDGE
				);
				OpenGL_SamplerParameteri(
					Shader->Mesh.SamplerObject,
					GL_TEXTURE_WRAP_S,
					GL_CLAMP_TO_EDGE
				);
				OpenGL_SamplerParameteri(
					Shader->Mesh.SamplerObject,
					GL_TEXTURE_MIN_FILTER,
					GL_NEAREST
				);
				OpenGL_SamplerParameteri(
					Shader->Mesh.SamplerObject,
					GL_TEXTURE_MAG_FILTER,
					GL_NEAREST
				);
				OpenGL_TexImage3D(
					GL_TEXTURE_2D_ARRAY,
					0,
					GL_RGBA,
					Atlas.Size.X,
					Atlas.Size.Y,
					Atlas.Count,
					0,
					GL_RGBA,
					GL_UNSIGNED_BYTE,
					_R.Assetpack.AssetData + Atlas.DataOffset
				);
				OpenGL_BindSampler(0, Shader->Mesh.SamplerObject);

				Heap_Resize(
					Shader->Mesh.Storage,
					_R.Assetpack.Header->AssetsSize
				);
				Mem_Cpy(
					Shader->Mesh.Storage->Data,
					_R.Assetpack.Assets,
					Shader->Mesh.Storage->Size
				);
				Shader->Mesh.Flags |= MESH_GROW_TEXTURE_BUFFER;
			} else if (UI) {
				Shader->Mesh.TextureSSBO =
					_R.Shaders[ShaderID_PT3].Mesh.TextureSSBO;
				Shader->Mesh.Atlases = _R.Shaders[ShaderID_PT3].Mesh.Atlases;
				Shader->Mesh.Storage = _R.Shaders[ShaderID_PT3].Mesh.Storage;

				OpenGL_SamplerParameteri(
					Shader->Mesh.SamplerObject,
					GL_TEXTURE_WRAP_T,
					GL_CLAMP_TO_EDGE
				);
				OpenGL_SamplerParameteri(
					Shader->Mesh.SamplerObject,
					GL_TEXTURE_WRAP_S,
					GL_CLAMP_TO_EDGE
				);
				OpenGL_SamplerParameteri(
					Shader->Mesh.SamplerObject,
					GL_TEXTURE_MIN_FILTER,
					GL_LINEAR
				);
				OpenGL_SamplerParameteri(
					Shader->Mesh.SamplerObject,
					GL_TEXTURE_MAG_FILTER,
					GL_LINEAR
				);
			}

			if (FLAG_SET(Flags, MESH_HAS_MATERIALS)) {
				material Material = {
					.AmbientColor  = V3u08(150, 150, 160),
					.DiffuseColor  = V3u08(170, 170, 170),
					.SpecularColor = V3u08(200, 200, 200),
					.Shininess	   = 2
				};
				// ((Mat0 >> 16) & 0xFF) / 255.0d
				Heap_Resize(Shader->Mesh.Materials, sizeof(material));
				((material *) Shader->Mesh.Materials->Data)[0] = Material;
				OpenGL_BindBuffer(
					GL_SHADER_STORAGE_BUFFER,
					Shader->Mesh.MaterialSSBO
				);
				OpenGL_BufferData(
					GL_SHADER_STORAGE_BUFFER,
					Shader->Mesh.Materials->Size,
					Shader->Mesh.Materials->Data,
					GL_STATIC_DRAW
				);
			}

			if (T) Shader->Mesh.Flags |= MESH_GROW_TEXTURE_BUFFER;
		}

		Shader->Mesh.Color =
			OpenGL_GetUniformLocation(Shader->Program, "Color");
		Shader->Mesh.AtlasesSampler =
			OpenGL_GetUniformLocation(Shader->Program, "Atlases");
		Shader->Mesh.AtlasSize =
			OpenGL_GetUniformLocation(Shader->Program, "AtlasSize");
		Shader->Mesh.VPMatrix =
			OpenGL_GetUniformLocation(Shader->Program, "VPMatrix");
		Shader->Mesh.LightPos =
			OpenGL_GetUniformLocation(Shader->Program, "LightPos");
		Shader->Mesh.CameraPos =
			OpenGL_GetUniformLocation(Shader->Program, "CameraPos");

		if (!N && !T && !C && d3) {
			OpenGL_UniformMatrix4fv(
				Shader->Mesh.VPMatrix,
				1,
				FALSE,
				VPMatrix.E
			);
			OpenGL_Uniform4f(Shader->Mesh.Color, 1, 1, 1, 1);
		} else if (!N && !T && C && !d3) {
			OpenGL_UniformMatrix4fv(
				Shader->Mesh.VPMatrix,
				1,
				FALSE,
				_R.OrthographicMatrix.E
			);
		} else if (!N && !T && C && d3) {
			OpenGL_UniformMatrix4fv(
				Shader->Mesh.VPMatrix,
				1,
				FALSE,
				VPMatrix.E
			);
		} else if (!N && T && !C && d3) {
			OpenGL_Uniform1i(Shader->Mesh.AtlasesSampler, 0);
			OpenGL_Uniform2ui(
				Shader->Mesh.AtlasSize,
				Atlas.Size.X,
				Atlas.Size.Y
			);
			OpenGL_UniformMatrix4fv(
				Shader->Mesh.VPMatrix,
				1,
				FALSE,
				VPMatrix.E
			);
		} else if (N && !T && C && d3) {
			OpenGL_UniformMatrix4fv(
				Shader->Mesh.VPMatrix,
				1,
				FALSE,
				VPMatrix.E
			);
			OpenGL_Uniform3f(Shader->Mesh.CameraPos, 0, 0, 0);
		} else if (UI) {
			OpenGL_Uniform1i(Shader->Mesh.AtlasesSampler, 0);
			OpenGL_Uniform2ui(
				Shader->Mesh.AtlasSize,
				Atlas.Size.X,
				Atlas.Size.Y
			);
		}
	}
}

void
Renderer_Resize(
	v2u32	 NewSize,
	m4x4r32 *OrthographicMatrix,
	m4x4r32 *PerspectiveMatrix
)
{
	v2u32 Pos;
	v2u32 Size;
	v2u32 Res = NewSize;

	if (NewSize.X / Res.X < NewSize.Y / Res.Y) {
		Size.X = NewSize.X;
		Size.Y = (u32) ((r32) Size.X * Res.Y / Res.X);
		Pos.X  = 0;
		Pos.Y  = (NewSize.Y - Size.Y) / 2;
	} else {
		Size.Y = NewSize.Y;
		Size.X = (u32) ((r32) Size.Y * Res.X / Res.Y);
		Pos.X  = (NewSize.X - Size.X) / 2;
		Pos.Y  = 0;
	}

	// CREDIT: https://ogldev.org/www/tutorial12/tutorial12.html

	r32 AspectRatio = (r32) NewSize.X / (r32) NewSize.Y;
	r32 FOV			= R32_PI / 2;
	r32 CotHalfFOV	= R32_cos(FOV / 2) / R32_sin(FOV / 2);
	r32 NearZ		= 0.1f;
	r32 FarZ		= 256;
	r32 ZRange		= NearZ - FarZ;

	*PerspectiveMatrix = (m4x4r32){
		.E = {
			CotHalfFOV / AspectRatio,
			0,
			0,
			0,
			0,
			CotHalfFOV,
			0,
			0,
			0,
			0,
			(-NearZ - FarZ) / ZRange,
			2 * FarZ * NearZ / ZRange,
			0,
			0,
			1,
			0,
		}
	};

	*OrthographicMatrix = (m4x4r32){
		.E = {
			1 / AspectRatio,
			0,
			0,
			0,
			0,
			1,
			0,
			0,
			0,
			0,
			1,
			0,
			0,
			0,
			0,
			1,
		}
	};

	OpenGL_Viewport(Pos.X, Pos.Y, Size.X, Size.Y);
	OpenGL_Scissor(Pos.X, Pos.Y, Size.X, Size.Y);
}

void
Renderer_SetUniform_V3r32(u32 ShaderID, u32 Uniform, v3r32 Value)
{
	OpenGL_UseProgram(_R.Shaders[ShaderID].Program);
	OpenGL_Uniform3f(Uniform, Value.X, Value.Y, Value.Z);
}

void
Renderer_SetUniform_M4x4r32(
	u32		ShaderID,
	u32		Uniform,
	u32		Count,
	b08		Transpose,
	m4x4r32 Value
)
{
	OpenGL_UseProgram(_R.Shaders[ShaderID].Program);
	OpenGL_UniformMatrix4fv(Uniform, Count, Transpose, Value.E);
}

void
Renderer_Draw(platform_state *Platform, game_state *Game, r32 FPS)
{
	// Hot-reload the shaders
	Renderer_LoadShader(ShaderID_P3, 0);
	Renderer_LoadShader(ShaderID_PC2, 0);
	Renderer_LoadShader(ShaderID_PC3, 0);
	Renderer_LoadShader(ShaderID_PT3, 0);
	Renderer_LoadShader(ShaderID_Glyph, 0);
	Renderer_LoadShader(ShaderID_PNM3, 0);

	Stack_Push();
	string String = FStringL(
		"Position (X, Y, Z): %f, %f, %f\n"
		"Velocity (X, Y, Z): %f, %f, %f\n"
		"Acceleration (X, Y, Z): %f, %f, %f\n"
		"Looking At: %s\n"
		"Direction (Pitch, Yaw): %f, %f\n"
		"Time of Day: %u\n"
		"FPS: %f\n",
		Game->Pos.X,
		Game->Pos.Y,
		Game->Pos.Z,
		Game->Velocity.X,
		Game->Velocity.Y,
		Game->Velocity.Z,
		Game->Acceleration.X,
		Game->Acceleration.Y,
		Game->Acceleration.Z,
		Game->AimBlockValid ? FStringL(
								  "%d, %d, %d",
								  Game->AimBlock.X,
								  Game->AimBlock.Y,
								  Game->AimBlock.Z
							  )
							: STR("None"),
		Game->Dir.X,
		Game->Dir.Y,
		Game->TimeOfDay,
		FPS
	);

	ui_component *Component = (ui_component *) _R.Components->Data + 1;
	Component->String		= String;
	ui_style InheritedStyle = GetInheritedStyle(Component);

	ui_string	UIString = MakeUIString(_R.Heap, String, InheritedStyle);
	mesh_object Object =
		MakeUIStringObject(_R.Heap, UIString, V2u32(10, 0), _R.WindowSize);
	FreeUIString(UIString);

	Object.Index	= _R.ObjectIndex;
	mesh *GlyphMesh = &_R.Shaders[ShaderID_Glyph].Mesh;
	Mesh_Bind(GlyphMesh);
	Mesh_Update(GlyphMesh);

	Mesh_UpdateVertices(GlyphMesh, Object);
	Mesh_UpdateIndices(GlyphMesh, Object);
	Mesh_UpdateMatrix(GlyphMesh, Object);

	Mesh_FreeObject(Object);

	OpenGL_Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	Mesh_Draw(&_R.Shaders[ShaderID_PT3].Mesh, GL_TRIANGLES);
	Mesh_Draw(&_R.Shaders[ShaderID_PC3].Mesh, GL_TRIANGLES);
	Mesh_Draw(&_R.Shaders[ShaderID_PNM3].Mesh, GL_TRIANGLES);

	if (Game->AimBlockValid)
		Mesh_DrawPartial(
			&_R.Shaders[ShaderID_P3].Mesh,
			GL_LINES,
			Game->AimBlockObjectIndex,
			1
		);

	if (Platform->CursorIsDisabled)
		Mesh_DrawPartial(
			&_R.Shaders[ShaderID_PC2].Mesh,
			GL_TRIANGLES,
			Game->CrosshairObjectIndex,
			1
		);

	OpenGL_Disable(GL_DEPTH_TEST);
	Mesh_Draw(GlyphMesh, GL_TRIANGLES);
	OpenGL_Enable(GL_DEPTH_TEST);

	Stack_Pop();
}

void
Renderer_Init(platform_state *Platform)
{
	heap *Heap = _R.Heap;

	Platform_CreateWindow(
		STR("Voxarc"),
		Platform->WindowSize.X,
		Platform->WindowSize.Y
	);

#ifdef _DEBUG
	OpenGL_Enable(GL_DEBUG_OUTPUT);
	OpenGL_DebugMessageCallback(OpenGL_DebugCallback, NULL);
#endif

	OpenGL_Enable(GL_DEPTH_TEST);
	OpenGL_Enable(GL_SCISSOR_TEST);

	OpenGL_Enable(GL_CULL_FACE);
	OpenGL_CullFace(GL_BACK);

	OpenGL_Enable(GL_BLEND);
	OpenGL_BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	OpenGL_ColorMask(TRUE, TRUE, TRUE, TRUE);
	OpenGL_ClearColor(.5, .5, .5, 1);
	OpenGL_PolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	OpenGL_Viewport(0, 0, Platform->WindowSize.X, Platform->WindowSize.Y);
	OpenGL_Scissor(0, 0, Platform->WindowSize.X, Platform->WindowSize.Y);

	_R.OrthographicMatrix = M4x4r32_I;
	_R.PerspectiveMatrix  = M4x4r32_I;
	_R.ViewMatrix		  = M4x4r32_I;
	_R.WindowSize		  = Platform->WindowSize;

	Renderer_LoadShader(ShaderID_P3, 0);
	Renderer_LoadShader(ShaderID_PC2, MESH_HAS_ELEMENTS | MESH_HAS_COLORS);
	Renderer_LoadShader(
		ShaderID_PC3,
		MESH_HAS_ELEMENTS | MESH_HAS_COLORS | MESH_HAS_PERSPECTIVE
	);
	Renderer_LoadShader(
		ShaderID_PT3,
		MESH_HAS_ELEMENTS | MESH_HAS_TEXTURES | MESH_HAS_PERSPECTIVE
	);
	Renderer_LoadShader(
		ShaderID_Glyph,
		MESH_HAS_ELEMENTS
			| MESH_HAS_TEXTURES
			| MESH_IS_FOR_UI
			| MESH_SHARED_TEXTURE_BUFFER
	);
	Renderer_LoadShader(
		ShaderID_PNM3,
		MESH_HAS_ELEMENTS
			| MESH_HAS_NORMALS
			| MESH_HAS_MATERIALS
			| MESH_HAS_PERSPECTIVE
	);

	Mem_Set(&_R.Font, 0, sizeof(ui_font));
	_R.Font.Assetpack = _R.Assetpack;

	_R.Components			 = Heap_Allocate(Heap, sizeof(ui_component) * 2);
	ui_component *Components = _R.Components->Data;

	ui_component *Root			= Components + 0;
	*Root						= DEFAULT_COMPONENT;
	Root->Style.Visible			= FALSE;
	Root->Style.Size			= V2u32(U32_MAX, U32_MAX);
	Root->Style.Padding			= V4u32(20, 20, 20, 20);
	Root->Style.ZIndex			= 0;
	Root->Style.FontSize		= 30;
	Root->Style.TabSize			= 80;
	Root->Style.BackgroundColor = V4u08(100, 100, 100, 255);
	Root->Style.BorderColor		= V4u08(20, 20, 20, 255);
	Root->Style.BorderSize		= V4u32(2, 2, 2, 2);
	Root->Style.Font			= &_R.Font;

	ui_component *DebugText = Components + 1;
	*DebugText				= DEFAULT_COMPONENT;
	DebugText->Parent		= Root;

	_R.ObjectIndex = Mesh_ReserveObject(&_R.Shaders[ShaderID_Glyph].Mesh, 0, 0);
}

void
Renderer_Deinit(unused platform_state *Platform)
{
	for (usize I = 0; I < Shader_Count; I++)
		if (_R.Shaders[I].Initialized) Mesh_Free(&_R.Shaders[I].Mesh);
}
