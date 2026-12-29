#pragma once

// BezGUI is the project-facing facade. Dear ImGui remains an internal,
// vendored implementation behind this stable project namespace.
#include "imgui.h"

namespace BezGUI {
using Context = ::ImGuiContext;
using IO = ::ImGuiIO;
using Style = ::ImGuiStyle;
using Vec2 = ::ImVec2;
using Vec4 = ::ImVec4;
using U32 = ::ImU32;
using TextureID = ::ImTextureID;
using Font = ::ImFont;
using DrawList = ::ImDrawList;
using DrawData = ::ImDrawData;
using DrawVert = ::ImDrawVert;
using DrawIdx = ::ImDrawIdx;
using BackendFlags = ::ImGuiBackendFlags;
constexpr BackendFlags BackendRendererHasVtxOffset = ::ImGuiBackendFlags_RendererHasVtxOffset;
constexpr auto ResetRenderStateCallback = ::ImDrawCallback_ResetRenderState;

using namespace ::ImGui;
}

#define BEZGUI_CHECKVERSION() IMGUI_CHECKVERSION()
