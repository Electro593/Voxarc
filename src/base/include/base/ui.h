/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
*                                                                             *
*  Author: Aria Seiler                                                        *
*                                                                             *
*  This program is in the public domain. There is no implied warranty, so use *
*  it at your own risk.                                                       *
*                                                                             *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#pragma once

#include <base/file.h>
#include <renderer/renderer.h>
#include <shared.h>
#include <util/memory.h>
#include <util/string.h>
#include <util/vector.h>

typedef struct ui_font {
	assetpack_asset *CharCache[95];

	assetpack Assetpack;
} ui_font;

typedef struct ui_style {
	b08		 Enabled;
	b08		 Visible;
	v2u32	 Size;
	v4u32	 Padding;
	u32		 ZIndex;
	r32		 FontSize;
	r32		 TabSize;
	v4u08	 BackgroundColor;
	v4u08	 BorderColor;
	v4u32	 BorderSize;
	ui_font *Font;
} ui_style;

#define DEFAULT_STYLE                                                     \
	(ui_style)                                                            \
	{                                                                     \
		TRUE, TRUE, {0, 0}, {(u32) - 1, (u32) - 1, (u32) - 1, (u32) - 1}, \
			(u32) - 1, R32_NINF, R32_NINF,                                \
			{(u08) - 1, (u08) - 1, (u08) - 1, 0},                         \
			{(u08) - 1, (u08) - 1, (u08) - 1, 0},                         \
			{(u32) - 1, (u32) - 1, (u32) - 1, (u32) - 1}, NULL            \
	}

typedef struct ui_string {
	ui_style Style;

	string String;
	HEAP(u32) Lines;

	u32 PrintableCount;
	u32 LineCount;

	v2r32 Size;
	r32	  OffsetX;
} ui_string;

typedef struct ui_component {
	struct ui_component *Parent;

	ui_style Style;
	string	 String;

	mesh_object RenderedString;
	mesh_object RenderedComponent;

	b08 DirtyString;
	b08 DirtyComponent;
} ui_component;

#define DEFAULT_COMPONENT                                                   \
	(ui_component) { NULL, DEFAULT_STYLE, EString(), {0}, {0}, TRUE, TRUE }

exported ui_string MakeUIString(heap *Heap, string String, ui_style Style);
exported mesh_object
MakeUIStringObject(heap *Heap, ui_string UIStr, v2u32 Pos, v2u32 ViewSize);
exported void	  FreeUIString(ui_string String);
exported ui_style GetInheritedStyle(ui_component *Component);
