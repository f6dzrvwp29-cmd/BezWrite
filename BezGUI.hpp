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
using FontAtlas = ::ImFontAtlas;
using FontConfig = ::ImFontConfig;
using DrawList = ::ImDrawList;
using DrawData = ::ImDrawData;
using DrawVert = ::ImDrawVert;
using DrawIdx = ::ImDrawIdx;
using BackendFlags = ::ImGuiBackendFlags;
using Key = ::ImGuiKey;
using StyleVar = ::ImGuiStyleVar;
using ColorSlot = ::ImGuiCol;
using Condition = ::ImGuiCond;
using HoveredFlags = ::ImGuiHoveredFlags;
using InputTextFlags = ::ImGuiInputTextFlags;
using ComboFlags = ::ImGuiComboFlags;
using SelectableFlags = ::ImGuiSelectableFlags;
using ColorEditFlags = ::ImGuiColorEditFlags;
using ChildFlags = ::ImGuiChildFlags;
using PopupFlags = ::ImGuiPopupFlags;
using WindowFlags = ::ImGuiWindowFlags;
constexpr Key KeyNone = ::ImGuiKey_None;
constexpr Key KeyEnter = ::ImGuiKey_Enter;
constexpr Key KeyBackspace = ::ImGuiKey_Backspace;
constexpr Key KeyEscape = ::ImGuiKey_Escape;
constexpr Key KeySpace = ::ImGuiKey_Space;
constexpr Key KeyLeftAlt = ::ImGuiKey_LeftAlt;
constexpr Key KeyMouseX1 = ::ImGuiKey_MouseX1;
constexpr Key KeyMouseX2 = ::ImGuiKey_MouseX2;
constexpr Key KeyMouseMiddle = ::ImGuiKey_MouseMiddle;
constexpr Key KeyF = ::ImGuiKey_F;
constexpr int NamedKeyBegin = ::ImGuiKey_NamedKey_BEGIN;
constexpr int MouseX2 = ::ImGuiKey_MouseX2;
constexpr int MouseButtonRight = ::ImGuiMouseButton_Right;
constexpr auto MouseSourceTouchScreen = ::ImGuiMouseSource_TouchScreen;
constexpr HoveredFlags HoveredFlagsDelayNormal = ::ImGuiHoveredFlags_DelayNormal;
constexpr InputTextFlags InputTextFlagsCharsDecimal = ::ImGuiInputTextFlags_CharsDecimal;
constexpr InputTextFlags InputTextFlagsCharsHexadecimal = ::ImGuiInputTextFlags_CharsHexadecimal;
constexpr InputTextFlags InputTextFlagsEnterReturnsTrue = ::ImGuiInputTextFlags_EnterReturnsTrue;
constexpr ComboFlags ComboFlagsHeightRegular = ::ImGuiComboFlags_HeightRegular;
constexpr SelectableFlags SelectableFlagsNoAutoClosePopups = ::ImGuiSelectableFlags_NoAutoClosePopups;
constexpr ColorEditFlags ColorEditFlagsAlphaPreviewHalf = ::ImGuiColorEditFlags_AlphaPreviewHalf;
constexpr ColorEditFlags ColorEditFlagsNoTooltip = ::ImGuiColorEditFlags_NoTooltip;
constexpr ColorEditFlags ColorEditFlagsAlphaBar = ::ImGuiColorEditFlags_AlphaBar;
constexpr ColorEditFlags ColorEditFlagsNoSidePreview = ::ImGuiColorEditFlags_NoSidePreview;
constexpr ColorEditFlags ColorEditFlagsNoInputs = ::ImGuiColorEditFlags_NoInputs;
constexpr ColorEditFlags ColorEditFlagsNoLabel = ::ImGuiColorEditFlags_NoLabel;
constexpr ColorEditFlags ColorEditFlagsNoOptions = ::ImGuiColorEditFlags_NoOptions;
constexpr ChildFlags ChildFlagsAlwaysUseWindowPadding = ::ImGuiChildFlags_AlwaysUseWindowPadding;
constexpr PopupFlags PopupFlagsAnyPopup = ::ImGuiPopupFlags_AnyPopup;
constexpr WindowFlags WindowFlagsNoDecoration = ::ImGuiWindowFlags_NoDecoration;
constexpr WindowFlags WindowFlagsNoSavedSettings = ::ImGuiWindowFlags_NoSavedSettings;
constexpr WindowFlags WindowFlagsNoScrollWithMouse = ::ImGuiWindowFlags_NoScrollWithMouse;
constexpr Condition ConditionAlways = ::ImGuiCond_Always;
constexpr Condition CondAlways = ::ImGuiCond_Always;
constexpr StyleVar StyleVarFramePadding = ::ImGuiStyleVar_FramePadding;
constexpr StyleVar StyleVarWindowRounding = ::ImGuiStyleVar_WindowRounding;
constexpr StyleVar StyleVarChildRounding = ::ImGuiStyleVar_ChildRounding;
constexpr StyleVar StyleVarFrameRounding = ::ImGuiStyleVar_FrameRounding;
constexpr StyleVar StyleVarPopupRounding = ::ImGuiStyleVar_PopupRounding;
constexpr StyleVar StyleVarWindowBorderSize = ::ImGuiStyleVar_WindowBorderSize;
constexpr StyleVar StyleVarWindowPadding = ::ImGuiStyleVar_WindowPadding;
constexpr StyleVar StyleVarItemSpacing = ::ImGuiStyleVar_ItemSpacing;
constexpr StyleVar StyleVarScrollbarSize = ::ImGuiStyleVar_ScrollbarSize;
constexpr ColorSlot ColWindowBg = ::ImGuiCol_WindowBg;
constexpr ColorSlot ColChildBg = ::ImGuiCol_ChildBg;
constexpr ColorSlot ColPopupBg = ::ImGuiCol_PopupBg;
constexpr ColorSlot ColText = ::ImGuiCol_Text;
constexpr ColorSlot ColTextDisabled = ::ImGuiCol_TextDisabled;
constexpr ColorSlot ColBorder = ::ImGuiCol_Border;
constexpr ColorSlot ColFrameBg = ::ImGuiCol_FrameBg;
constexpr ColorSlot ColFrameBgHovered = ::ImGuiCol_FrameBgHovered;
constexpr ColorSlot ColFrameBgActive = ::ImGuiCol_FrameBgActive;
constexpr ColorSlot ColButton = ::ImGuiCol_Button;
constexpr ColorSlot ColButtonHovered = ::ImGuiCol_ButtonHovered;
constexpr ColorSlot ColButtonActive = ::ImGuiCol_ButtonActive;
constexpr ColorSlot ColHeader = ::ImGuiCol_Header;
constexpr ColorSlot ColHeaderHovered = ::ImGuiCol_HeaderHovered;
constexpr ColorSlot ColHeaderActive = ::ImGuiCol_HeaderActive;
constexpr ColorSlot ColCheckMark = ::ImGuiCol_CheckMark;
constexpr ColorSlot ColSliderGrab = ::ImGuiCol_SliderGrab;
constexpr ColorSlot ColScrollbarBg = ::ImGuiCol_ScrollbarBg;
constexpr ColorSlot ColScrollbarGrab = ::ImGuiCol_ScrollbarGrab;
constexpr BackendFlags BackendRendererHasVtxOffset = ::ImGuiBackendFlags_RendererHasVtxOffset;
constexpr auto ResetRenderStateCallback = ::ImDrawCallback_ResetRenderState;

using namespace ::ImGui;
}

#define BEZGUI_CHECKVERSION() IMGUI_CHECKVERSION()
