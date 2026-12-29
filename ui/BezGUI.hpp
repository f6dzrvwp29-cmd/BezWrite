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
constexpr int HoveredFlagsDelayNormal = ::ImGuiHoveredFlags_DelayNormal;
constexpr int InputTextFlagsCharsDecimal = ::ImGuiInputTextFlags_CharsDecimal;
constexpr int InputTextFlagsCharsHexadecimal = ::ImGuiInputTextFlags_CharsHexadecimal;
constexpr int InputTextFlagsEnterReturnsTrue = ::ImGuiInputTextFlags_EnterReturnsTrue;
constexpr int ComboFlagsHeightRegular = ::ImGuiComboFlags_HeightRegular;
constexpr int SelectableFlagsNoAutoClosePopups = ::ImGuiSelectableFlags_NoAutoClosePopups;
constexpr int ColorEditFlagsAlphaPreviewHalf = ::ImGuiColorEditFlags_AlphaPreviewHalf;
constexpr int ColorEditFlagsNoTooltip = ::ImGuiColorEditFlags_NoTooltip;
constexpr int ColorEditFlagsAlphaBar = ::ImGuiColorEditFlags_AlphaBar;
constexpr int ColorEditFlagsNoSidePreview = ::ImGuiColorEditFlags_NoSidePreview;
constexpr int ColorEditFlagsNoInputs = ::ImGuiColorEditFlags_NoInputs;
constexpr int ColorEditFlagsNoLabel = ::ImGuiColorEditFlags_NoLabel;
constexpr int ColorEditFlagsNoOptions = ::ImGuiColorEditFlags_NoOptions;
constexpr int ChildFlagsAlwaysUseWindowPadding = ::ImGuiChildFlags_AlwaysUseWindowPadding;
constexpr int PopupFlagsAnyPopup = ::ImGuiPopupFlags_AnyPopup;
constexpr int WindowFlagsNoDecoration = ::ImGuiWindowFlags_NoDecoration;
constexpr int WindowFlagsNoSavedSettings = ::ImGuiWindowFlags_NoSavedSettings;
constexpr int WindowFlagsNoScrollWithMouse = ::ImGuiWindowFlags_NoScrollWithMouse;
constexpr int ConditionAlways = ::ImGuiCond_Always;
constexpr int CondAlways = ::ImGuiCond_Always;
constexpr int StyleVarFramePadding = ::ImGuiStyleVar_FramePadding;
constexpr int StyleVarWindowRounding = ::ImGuiStyleVar_WindowRounding;
constexpr int StyleVarChildRounding = ::ImGuiStyleVar_ChildRounding;
constexpr int StyleVarFrameRounding = ::ImGuiStyleVar_FrameRounding;
constexpr int StyleVarPopupRounding = ::ImGuiStyleVar_PopupRounding;
constexpr int StyleVarWindowBorderSize = ::ImGuiStyleVar_WindowBorderSize;
constexpr int StyleVarWindowPadding = ::ImGuiStyleVar_WindowPadding;
constexpr int StyleVarItemSpacing = ::ImGuiStyleVar_ItemSpacing;
constexpr int StyleVarScrollbarSize = ::ImGuiStyleVar_ScrollbarSize;
constexpr int ColWindowBg = ::ImGuiCol_WindowBg;
constexpr int ColChildBg = ::ImGuiCol_ChildBg;
constexpr int ColPopupBg = ::ImGuiCol_PopupBg;
constexpr int ColText = ::ImGuiCol_Text;
constexpr int ColTextDisabled = ::ImGuiCol_TextDisabled;
constexpr int ColBorder = ::ImGuiCol_Border;
constexpr int ColFrameBg = ::ImGuiCol_FrameBg;
constexpr int ColFrameBgHovered = ::ImGuiCol_FrameBgHovered;
constexpr int ColFrameBgActive = ::ImGuiCol_FrameBgActive;
constexpr int ColButton = ::ImGuiCol_Button;
constexpr int ColButtonHovered = ::ImGuiCol_ButtonHovered;
constexpr int ColButtonActive = ::ImGuiCol_ButtonActive;
constexpr int ColHeader = ::ImGuiCol_Header;
constexpr int ColHeaderHovered = ::ImGuiCol_HeaderHovered;
constexpr int ColHeaderActive = ::ImGuiCol_HeaderActive;
constexpr int ColCheckMark = ::ImGuiCol_CheckMark;
constexpr int ColSliderGrab = ::ImGuiCol_SliderGrab;
constexpr int ColScrollbarBg = ::ImGuiCol_ScrollbarBg;
constexpr int ColScrollbarGrab = ::ImGuiCol_ScrollbarGrab;
constexpr BackendFlags BackendRendererHasVtxOffset = ::ImGuiBackendFlags_RendererHasVtxOffset;
constexpr auto ResetRenderStateCallback = ::ImDrawCallback_ResetRenderState;

using namespace ::ImGui;
}

#define BEZGUI_CHECKVERSION() IMGUI_CHECKVERSION()
