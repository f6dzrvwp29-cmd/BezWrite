
// ================================================================================
// ================================================================================

#define BEZGUI_VERSION       "1.91.9b"
#define BEZGUI_VERSION_NUM   19191
#define BEZGUI_HAS_TABLE

#pragma once

#ifdef BEZGUI_USER_CONFIG
#include BEZGUI_USER_CONFIG
#endif
#include "bezgui_config.h"

#ifndef BEZGUI_DISABLE

#include <float.h>
#include <stdarg.h>
#include <stddef.h>
#include <string.h>

#ifndef BEZGUI_API
#define BEZGUI_API
#endif
#ifndef BEZGUI_IMPL_API
#define BEZGUI_IMPL_API              BEZGUI_API
#endif

#ifndef IM_ASSERT
#include <assert.h>
#define IM_ASSERT(_EXPR)            assert(_EXPR)
#endif
#define IM_ARRAYSIZE(_ARR)          ((int)(sizeof(_ARR) / sizeof(*(_ARR))))
#define IM_UNUSED(_VAR)             ((void)(_VAR))

#define BEZGUI_CHECKVERSION()        BezGui::DebugCheckVersionAndDataLayout(BEZGUI_VERSION, sizeof(BezGuiIO), sizeof(BezGuiStyle), sizeof(ImVec2), sizeof(ImVec4), sizeof(ImDrawVert), sizeof(ImDrawIdx))

#if !defined(BEZGUI_USE_STB_SPRINTF) && defined(__MINGW32__) && !defined(__clang__)
#define IM_FMTARGS(FMT)             __attribute__((format(gnu_printf, FMT, FMT+1)))
#define IM_FMTLIST(FMT)             __attribute__((format(gnu_printf, FMT, 0)))
#elif !defined(BEZGUI_USE_STB_SPRINTF) && (defined(__clang__) || defined(__GNUC__))
#define IM_FMTARGS(FMT)             __attribute__((format(printf, FMT, FMT+1)))
#define IM_FMTLIST(FMT)             __attribute__((format(printf, FMT, 0)))
#else
#define IM_FMTARGS(FMT)
#define IM_FMTLIST(FMT)
#endif

#if defined(_MSC_VER) && !defined(__clang__)  && !defined(__INTEL_COMPILER) && !defined(BEZGUI_DEBUG_PARANOID)
#define IM_MSVC_RUNTIME_CHECKS_OFF      __pragma(runtime_checks("",off))     __pragma(check_stack(off)) __pragma(strict_gs_check(push,off))
#define IM_MSVC_RUNTIME_CHECKS_RESTORE  __pragma(runtime_checks("",restore)) __pragma(check_stack())    __pragma(strict_gs_check(pop))
#else
#define IM_MSVC_RUNTIME_CHECKS_OFF
#define IM_MSVC_RUNTIME_CHECKS_RESTORE
#endif

#ifdef _MSC_VER
#pragma warning (push)
#pragma warning (disable: 26495)
#endif
#if defined(__clang__)
#pragma clang diagnostic push
#if __has_warning("-Wunknown-warning-option")
#pragma clang diagnostic ignored "-Wunknown-warning-option"
#endif
#pragma clang diagnostic ignored "-Wunknown-pragmas"
#pragma clang diagnostic ignored "-Wold-style-cast"
#pragma clang diagnostic ignored "-Wfloat-equal"
#pragma clang diagnostic ignored "-Wzero-as-null-pointer-constant"
#pragma clang diagnostic ignored "-Wreserved-identifier"
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#pragma clang diagnostic ignored "-Wnontrivial-memaccess"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpragmas"
#pragma GCC diagnostic ignored "-Wfloat-equal"
#pragma GCC diagnostic ignored "-Wclass-memaccess"
#endif

typedef unsigned int        BezGuiID;
typedef signed char         ImS8;
typedef unsigned char       ImU8;
typedef signed short        ImS16;
typedef unsigned short      ImU16;
typedef signed int          ImS32;
typedef unsigned int        ImU32;
typedef signed   long long  ImS64;
typedef unsigned long long  ImU64;

struct ImDrawChannel;
struct ImDrawCmd;
struct ImDrawData;
struct ImDrawList;
struct ImDrawListSharedData;
struct ImDrawListSplitter;
struct ImDrawVert;
struct ImFont;
struct ImFontAtlas;
struct ImFontBuilderIO;
struct ImFontConfig;
struct ImFontGlyph;
struct ImFontGlyphRangesBuilder;
struct ImColor;

struct BezGuiContext;
struct BezGuiIO;
struct BezGuiInputTextCallbackData;
struct BezGuiKeyData;
struct BezGuiListClipper;
struct BezGuiMultiSelectIO;
struct BezGuiOnceUponAFrame;
struct BezGuiPayload;
struct BezGuiPlatformIO;
struct BezGuiPlatformImeData;
struct BezGuiSelectionBasicStorage;
struct BezGuiSelectionExternalStorage;
struct BezGuiSelectionRequest;
struct BezGuiSizeCallbackData;
struct BezGuiStorage;
struct BezGuiStoragePair;
struct BezGuiStyle;
struct BezGuiTableSortSpecs;
struct BezGuiTableColumnSortSpecs;
struct BezGuiTextBuffer;
struct BezGuiTextFilter;
struct BezGuiViewport;

enum BezGuiDir : int;
enum BezGuiKey : int;
enum BezGuiMouseSource : int;
enum BezGuiSortDirection : ImU8;
typedef int BezGuiCol;
typedef int BezGuiCond;
typedef int BezGuiDataType;
typedef int BezGuiMouseButton;
typedef int BezGuiMouseCursor;
typedef int BezGuiStyleVar;
typedef int BezGuiTableBgTarget;

typedef int ImDrawFlags;
typedef int ImDrawListFlags;
typedef int ImFontAtlasFlags;
typedef int BezGuiBackendFlags;
typedef int BezGuiButtonFlags;
typedef int BezGuiChildFlags;
typedef int BezGuiColorEditFlags;
typedef int BezGuiConfigFlags;
typedef int BezGuiComboFlags;
typedef int BezGuiDragDropFlags;
typedef int BezGuiFocusedFlags;
typedef int BezGuiHoveredFlags;
typedef int BezGuiInputFlags;
typedef int BezGuiInputTextFlags;
typedef int BezGuiItemFlags;
typedef int BezGuiKeyChord;
typedef int BezGuiPopupFlags;
typedef int BezGuiMultiSelectFlags;
typedef int BezGuiSelectableFlags;
typedef int BezGuiSliderFlags;
typedef int BezGuiTabBarFlags;
typedef int BezGuiTabItemFlags;
typedef int BezGuiTableFlags;
typedef int BezGuiTableColumnFlags;
typedef int BezGuiTableRowFlags;
typedef int BezGuiTreeNodeFlags;
typedef int BezGuiViewportFlags;
typedef int BezGuiWindowFlags;

typedef unsigned int ImWchar32;
typedef unsigned short ImWchar16;
#ifdef BEZGUI_USE_WCHAR32
typedef ImWchar32 ImWchar;
#else
typedef ImWchar16 ImWchar;
#endif

typedef ImS64 BezGuiSelectionUserData;

typedef int     (*BezGuiInputTextCallback)(BezGuiInputTextCallbackData* data);
typedef void    (*BezGuiSizeCallback)(BezGuiSizeCallbackData* data);
typedef void*   (*BezGuiMemAllocFunc)(size_t sz, void* user_data);
typedef void    (*BezGuiMemFreeFunc)(void* ptr, void* user_data);

IM_MSVC_RUNTIME_CHECKS_OFF
struct ImVec2
{
    float                                   x, y;
    constexpr ImVec2()                      : x(0.0f), y(0.0f) { }
    constexpr ImVec2(float _x, float _y)    : x(_x), y(_y) { }
    float& operator[] (size_t idx)          { IM_ASSERT(idx == 0 || idx == 1); return ((float*)(void*)(char*)this)[idx]; }
    float  operator[] (size_t idx) const    { IM_ASSERT(idx == 0 || idx == 1); return ((const float*)(const void*)(const char*)this)[idx]; }
#ifdef IM_VEC2_CLASS_EXTRA
    IM_VEC2_CLASS_EXTRA
#endif
};

struct ImVec4
{
    float                                                     x, y, z, w;
    constexpr ImVec4()                                        : x(0.0f), y(0.0f), z(0.0f), w(0.0f) { }
    constexpr ImVec4(float _x, float _y, float _z, float _w)  : x(_x), y(_y), z(_z), w(_w) { }
#ifdef IM_VEC4_CLASS_EXTRA
    IM_VEC4_CLASS_EXTRA
#endif
};
IM_MSVC_RUNTIME_CHECKS_RESTORE

#ifndef ImTextureID
typedef ImU64 ImTextureID;
#endif

namespace BezGui
{

    BEZGUI_API BezGuiContext* CreateContext(ImFontAtlas* shared_font_atlas = NULL);
    BEZGUI_API void          DestroyContext(BezGuiContext* ctx = NULL);
    BEZGUI_API BezGuiContext* GetCurrentContext();
    BEZGUI_API void          SetCurrentContext(BezGuiContext* ctx);

    BEZGUI_API BezGuiIO&      GetIO();
    BEZGUI_API BezGuiPlatformIO& GetPlatformIO();
    BEZGUI_API BezGuiStyle&   GetStyle();
    BEZGUI_API void          NewFrame();
    BEZGUI_API void          EndFrame();
    BEZGUI_API void          Render();
    BEZGUI_API ImDrawData*   GetDrawData();

    BEZGUI_API void          ShowDemoWindow(bool* p_open = NULL);
    BEZGUI_API void          ShowMetricsWindow(bool* p_open = NULL);
    BEZGUI_API void          ShowDebugLogWindow(bool* p_open = NULL);
    BEZGUI_API void          ShowIDStackToolWindow(bool* p_open = NULL);
    BEZGUI_API void          ShowAboutWindow(bool* p_open = NULL);
    BEZGUI_API void          ShowStyleEditor(BezGuiStyle* ref = NULL);
    BEZGUI_API bool          ShowStyleSelector(const char* label);
    BEZGUI_API void          ShowFontSelector(const char* label);
    BEZGUI_API void          ShowUserGuide();
    BEZGUI_API const char*   GetVersion();

    BEZGUI_API void          StyleColorsDark(BezGuiStyle* dst = NULL);
    BEZGUI_API void          StyleColorsLight(BezGuiStyle* dst = NULL);
    BEZGUI_API void          StyleColorsClassic(BezGuiStyle* dst = NULL);

    BEZGUI_API bool          Begin(const char* name, bool* p_open = NULL, BezGuiWindowFlags flags = 0);
    BEZGUI_API void          End();

    BEZGUI_API bool          BeginChild(const char* str_id, const ImVec2& size = ImVec2(0, 0), BezGuiChildFlags child_flags = 0, BezGuiWindowFlags window_flags = 0);
    BEZGUI_API bool          BeginChild(BezGuiID id, const ImVec2& size = ImVec2(0, 0), BezGuiChildFlags child_flags = 0, BezGuiWindowFlags window_flags = 0);
    BEZGUI_API void          EndChild();

    BEZGUI_API bool          IsWindowAppearing();
    BEZGUI_API bool          IsWindowCollapsed();
    BEZGUI_API bool          IsWindowFocused(BezGuiFocusedFlags flags=0);
    BEZGUI_API bool          IsWindowHovered(BezGuiHoveredFlags flags=0);
    BEZGUI_API ImDrawList*   GetWindowDrawList();
    BEZGUI_API ImVec2        GetWindowPos();
    BEZGUI_API ImVec2        GetWindowSize();
    BEZGUI_API float         GetWindowWidth();
    BEZGUI_API float         GetWindowHeight();

    BEZGUI_API void          SetNextWindowPos(const ImVec2& pos, BezGuiCond cond = 0, const ImVec2& pivot = ImVec2(0, 0));
    BEZGUI_API void          SetNextWindowSize(const ImVec2& size, BezGuiCond cond = 0);
    BEZGUI_API void          SetNextWindowSizeConstraints(const ImVec2& size_min, const ImVec2& size_max, BezGuiSizeCallback custom_callback = NULL, void* custom_callback_data = NULL);
    BEZGUI_API void          SetNextWindowContentSize(const ImVec2& size);
    BEZGUI_API void          SetNextWindowCollapsed(bool collapsed, BezGuiCond cond = 0);
    BEZGUI_API void          SetNextWindowFocus();
    BEZGUI_API void          SetNextWindowScroll(const ImVec2& scroll);
    BEZGUI_API void          SetNextWindowBgAlpha(float alpha);
    BEZGUI_API void          SetWindowPos(const ImVec2& pos, BezGuiCond cond = 0);
    BEZGUI_API void          SetWindowSize(const ImVec2& size, BezGuiCond cond = 0);
    BEZGUI_API void          SetWindowCollapsed(bool collapsed, BezGuiCond cond = 0);
    BEZGUI_API void          SetWindowFocus();
    BEZGUI_API void          SetWindowFontScale(float scale);
    BEZGUI_API void          SetWindowPos(const char* name, const ImVec2& pos, BezGuiCond cond = 0);
    BEZGUI_API void          SetWindowSize(const char* name, const ImVec2& size, BezGuiCond cond = 0);
    BEZGUI_API void          SetWindowCollapsed(const char* name, bool collapsed, BezGuiCond cond = 0);
    BEZGUI_API void          SetWindowFocus(const char* name);

    BEZGUI_API float         GetScrollX();
    BEZGUI_API float         GetScrollY();
    BEZGUI_API void          SetScrollX(float scroll_x);
    BEZGUI_API void          SetScrollY(float scroll_y);
    BEZGUI_API float         GetScrollMaxX();
    BEZGUI_API float         GetScrollMaxY();
    BEZGUI_API void          SetScrollHereX(float center_x_ratio = 0.5f);
    BEZGUI_API void          SetScrollHereY(float center_y_ratio = 0.5f);
    BEZGUI_API void          SetScrollFromPosX(float local_x, float center_x_ratio = 0.5f);
    BEZGUI_API void          SetScrollFromPosY(float local_y, float center_y_ratio = 0.5f);

    BEZGUI_API void          PushFont(ImFont* font);
    BEZGUI_API void          PopFont();
    BEZGUI_API void          PushStyleColor(BezGuiCol idx, ImU32 col);
    BEZGUI_API void          PushStyleColor(BezGuiCol idx, const ImVec4& col);
    BEZGUI_API void          PopStyleColor(int count = 1);
    BEZGUI_API void          PushStyleVar(BezGuiStyleVar idx, float val);
    BEZGUI_API void          PushStyleVar(BezGuiStyleVar idx, const ImVec2& val);
    BEZGUI_API void          PushStyleVarX(BezGuiStyleVar idx, float val_x);
    BEZGUI_API void          PushStyleVarY(BezGuiStyleVar idx, float val_y);
    BEZGUI_API void          PopStyleVar(int count = 1);
    BEZGUI_API void          PushItemFlag(BezGuiItemFlags option, bool enabled);
    BEZGUI_API void          PopItemFlag();

    BEZGUI_API void          PushItemWidth(float item_width);
    BEZGUI_API void          PopItemWidth();
    BEZGUI_API void          SetNextItemWidth(float item_width);
    BEZGUI_API float         CalcItemWidth();
    BEZGUI_API void          PushTextWrapPos(float wrap_local_pos_x = 0.0f);
    BEZGUI_API void          PopTextWrapPos();

    BEZGUI_API ImFont*       GetFont();
    BEZGUI_API float         GetFontSize();
    BEZGUI_API ImVec2        GetFontTexUvWhitePixel();
    BEZGUI_API ImU32         GetColorU32(BezGuiCol idx, float alpha_mul = 1.0f);
    BEZGUI_API ImU32         GetColorU32(const ImVec4& col);
    BEZGUI_API ImU32         GetColorU32(ImU32 col, float alpha_mul = 1.0f);
    BEZGUI_API const ImVec4& GetStyleColorVec4(BezGuiCol idx);

    BEZGUI_API ImVec2        GetCursorScreenPos();
    BEZGUI_API void          SetCursorScreenPos(const ImVec2& pos);
    BEZGUI_API ImVec2        GetContentRegionAvail();
    BEZGUI_API ImVec2        GetCursorPos();
    BEZGUI_API float         GetCursorPosX();
    BEZGUI_API float         GetCursorPosY();
    BEZGUI_API void          SetCursorPos(const ImVec2& local_pos);
    BEZGUI_API void          SetCursorPosX(float local_x);
    BEZGUI_API void          SetCursorPosY(float local_y);
    BEZGUI_API ImVec2        GetCursorStartPos();

    BEZGUI_API void          Separator();
    BEZGUI_API void          SameLine(float offset_from_start_x=0.0f, float spacing=-1.0f);
    BEZGUI_API void          NewLine();
    BEZGUI_API void          Spacing();
    BEZGUI_API void          Dummy(const ImVec2& size);
    BEZGUI_API void          Indent(float indent_w = 0.0f);
    BEZGUI_API void          Unindent(float indent_w = 0.0f);
    BEZGUI_API void          BeginGroup();
    BEZGUI_API void          EndGroup();
    BEZGUI_API void          AlignTextToFramePadding();
    BEZGUI_API float         GetTextLineHeight();
    BEZGUI_API float         GetTextLineHeightWithSpacing();
    BEZGUI_API float         GetFrameHeight();
    BEZGUI_API float         GetFrameHeightWithSpacing();

    BEZGUI_API void          PushID(const char* str_id);
    BEZGUI_API void          PushID(const char* str_id_begin, const char* str_id_end);
    BEZGUI_API void          PushID(const void* ptr_id);
    BEZGUI_API void          PushID(int int_id);
    BEZGUI_API void          PopID();
    BEZGUI_API BezGuiID       GetID(const char* str_id);
    BEZGUI_API BezGuiID       GetID(const char* str_id_begin, const char* str_id_end);
    BEZGUI_API BezGuiID       GetID(const void* ptr_id);
    BEZGUI_API BezGuiID       GetID(int int_id);

    BEZGUI_API void          TextUnformatted(const char* text, const char* text_end = NULL);
    BEZGUI_API void          Text(const char* fmt, ...)                                      IM_FMTARGS(1);
    BEZGUI_API void          TextV(const char* fmt, va_list args)                            IM_FMTLIST(1);
    BEZGUI_API void          TextColored(const ImVec4& col, const char* fmt, ...)            IM_FMTARGS(2);
    BEZGUI_API void          TextColoredV(const ImVec4& col, const char* fmt, va_list args)  IM_FMTLIST(2);
    BEZGUI_API void          TextDisabled(const char* fmt, ...)                              IM_FMTARGS(1);
    BEZGUI_API void          TextDisabledV(const char* fmt, va_list args)                    IM_FMTLIST(1);
    BEZGUI_API void          TextWrapped(const char* fmt, ...)                               IM_FMTARGS(1);
    BEZGUI_API void          TextWrappedV(const char* fmt, va_list args)                     IM_FMTLIST(1);
    BEZGUI_API void          LabelText(const char* label, const char* fmt, ...)              IM_FMTARGS(2);
    BEZGUI_API void          LabelTextV(const char* label, const char* fmt, va_list args)    IM_FMTLIST(2);
    BEZGUI_API void          BulletText(const char* fmt, ...)                                IM_FMTARGS(1);
    BEZGUI_API void          BulletTextV(const char* fmt, va_list args)                      IM_FMTLIST(1);
    BEZGUI_API void          SeparatorText(const char* label);

    BEZGUI_API bool          Button(const char* label, const ImVec2& size = ImVec2(0, 0));
    BEZGUI_API bool          SmallButton(const char* label);
    BEZGUI_API bool          InvisibleButton(const char* str_id, const ImVec2& size, BezGuiButtonFlags flags = 0);
    BEZGUI_API bool          ArrowButton(const char* str_id, BezGuiDir dir);
    BEZGUI_API bool          Checkbox(const char* label, bool* v);
    BEZGUI_API bool          CheckboxFlags(const char* label, int* flags, int flags_value);
    BEZGUI_API bool          CheckboxFlags(const char* label, unsigned int* flags, unsigned int flags_value);
    BEZGUI_API bool          RadioButton(const char* label, bool active);
    BEZGUI_API bool          RadioButton(const char* label, int* v, int v_button);
    BEZGUI_API void          ProgressBar(float fraction, const ImVec2& size_arg = ImVec2(-FLT_MIN, 0), const char* overlay = NULL);
    BEZGUI_API void          Bullet();
    BEZGUI_API bool          TextLink(const char* label);
    BEZGUI_API void          TextLinkOpenURL(const char* label, const char* url = NULL);

    BEZGUI_API void          Image(ImTextureID user_texture_id, const ImVec2& image_size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1));
    BEZGUI_API void          ImageWithBg(ImTextureID user_texture_id, const ImVec2& image_size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), const ImVec4& bg_col = ImVec4(0, 0, 0, 0), const ImVec4& tint_col = ImVec4(1, 1, 1, 1));
    BEZGUI_API bool          ImageButton(const char* str_id, ImTextureID user_texture_id, const ImVec2& image_size, const ImVec2& uv0 = ImVec2(0, 0), const ImVec2& uv1 = ImVec2(1, 1), const ImVec4& bg_col = ImVec4(0, 0, 0, 0), const ImVec4& tint_col = ImVec4(1, 1, 1, 1));

    BEZGUI_API bool          BeginCombo(const char* label, const char* preview_value, BezGuiComboFlags flags = 0);
    BEZGUI_API void          EndCombo();
    BEZGUI_API bool          Combo(const char* label, int* current_item, const char* const items[], int items_count, int popup_max_height_in_items = -1);
    BEZGUI_API bool          Combo(const char* label, int* current_item, const char* items_separated_by_zeros, int popup_max_height_in_items = -1);
    BEZGUI_API bool          Combo(const char* label, int* current_item, const char* (*getter)(void* user_data, int idx), void* user_data, int items_count, int popup_max_height_in_items = -1);

    BEZGUI_API bool          DragFloat(const char* label, float* v, float v_speed = 1.0f, float v_min = 0.0f, float v_max = 0.0f, const char* format = "%.3f", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          DragFloat2(const char* label, float v[2], float v_speed = 1.0f, float v_min = 0.0f, float v_max = 0.0f, const char* format = "%.3f", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          DragFloat3(const char* label, float v[3], float v_speed = 1.0f, float v_min = 0.0f, float v_max = 0.0f, const char* format = "%.3f", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          DragFloat4(const char* label, float v[4], float v_speed = 1.0f, float v_min = 0.0f, float v_max = 0.0f, const char* format = "%.3f", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          DragFloatRange2(const char* label, float* v_current_min, float* v_current_max, float v_speed = 1.0f, float v_min = 0.0f, float v_max = 0.0f, const char* format = "%.3f", const char* format_max = NULL, BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          DragInt(const char* label, int* v, float v_speed = 1.0f, int v_min = 0, int v_max = 0, const char* format = "%d", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          DragInt2(const char* label, int v[2], float v_speed = 1.0f, int v_min = 0, int v_max = 0, const char* format = "%d", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          DragInt3(const char* label, int v[3], float v_speed = 1.0f, int v_min = 0, int v_max = 0, const char* format = "%d", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          DragInt4(const char* label, int v[4], float v_speed = 1.0f, int v_min = 0, int v_max = 0, const char* format = "%d", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          DragIntRange2(const char* label, int* v_current_min, int* v_current_max, float v_speed = 1.0f, int v_min = 0, int v_max = 0, const char* format = "%d", const char* format_max = NULL, BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          DragScalar(const char* label, BezGuiDataType data_type, void* p_data, float v_speed = 1.0f, const void* p_min = NULL, const void* p_max = NULL, const char* format = NULL, BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          DragScalarN(const char* label, BezGuiDataType data_type, void* p_data, int components, float v_speed = 1.0f, const void* p_min = NULL, const void* p_max = NULL, const char* format = NULL, BezGuiSliderFlags flags = 0);

    BEZGUI_API bool          SliderFloat(const char* label, float* v, float v_min, float v_max, const char* format = "%.3f", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          SliderFloat2(const char* label, float v[2], float v_min, float v_max, const char* format = "%.3f", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          SliderFloat3(const char* label, float v[3], float v_min, float v_max, const char* format = "%.3f", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          SliderFloat4(const char* label, float v[4], float v_min, float v_max, const char* format = "%.3f", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          SliderAngle(const char* label, float* v_rad, float v_degrees_min = -360.0f, float v_degrees_max = +360.0f, const char* format = "%.0f deg", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          SliderInt(const char* label, int* v, int v_min, int v_max, const char* format = "%d", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          SliderInt2(const char* label, int v[2], int v_min, int v_max, const char* format = "%d", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          SliderInt3(const char* label, int v[3], int v_min, int v_max, const char* format = "%d", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          SliderInt4(const char* label, int v[4], int v_min, int v_max, const char* format = "%d", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          SliderScalar(const char* label, BezGuiDataType data_type, void* p_data, const void* p_min, const void* p_max, const char* format = NULL, BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          SliderScalarN(const char* label, BezGuiDataType data_type, void* p_data, int components, const void* p_min, const void* p_max, const char* format = NULL, BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          VSliderFloat(const char* label, const ImVec2& size, float* v, float v_min, float v_max, const char* format = "%.3f", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          VSliderInt(const char* label, const ImVec2& size, int* v, int v_min, int v_max, const char* format = "%d", BezGuiSliderFlags flags = 0);
    BEZGUI_API bool          VSliderScalar(const char* label, const ImVec2& size, BezGuiDataType data_type, void* p_data, const void* p_min, const void* p_max, const char* format = NULL, BezGuiSliderFlags flags = 0);

    BEZGUI_API bool          InputText(const char* label, char* buf, size_t buf_size, BezGuiInputTextFlags flags = 0, BezGuiInputTextCallback callback = NULL, void* user_data = NULL);
    BEZGUI_API bool          InputTextMultiline(const char* label, char* buf, size_t buf_size, const ImVec2& size = ImVec2(0, 0), BezGuiInputTextFlags flags = 0, BezGuiInputTextCallback callback = NULL, void* user_data = NULL);
    BEZGUI_API bool          InputTextWithHint(const char* label, const char* hint, char* buf, size_t buf_size, BezGuiInputTextFlags flags = 0, BezGuiInputTextCallback callback = NULL, void* user_data = NULL);
    BEZGUI_API bool          InputFloat(const char* label, float* v, float step = 0.0f, float step_fast = 0.0f, const char* format = "%.3f", BezGuiInputTextFlags flags = 0);
    BEZGUI_API bool          InputFloat2(const char* label, float v[2], const char* format = "%.3f", BezGuiInputTextFlags flags = 0);
    BEZGUI_API bool          InputFloat3(const char* label, float v[3], const char* format = "%.3f", BezGuiInputTextFlags flags = 0);
    BEZGUI_API bool          InputFloat4(const char* label, float v[4], const char* format = "%.3f", BezGuiInputTextFlags flags = 0);
    BEZGUI_API bool          InputInt(const char* label, int* v, int step = 1, int step_fast = 100, BezGuiInputTextFlags flags = 0);
    BEZGUI_API bool          InputInt2(const char* label, int v[2], BezGuiInputTextFlags flags = 0);
    BEZGUI_API bool          InputInt3(const char* label, int v[3], BezGuiInputTextFlags flags = 0);
    BEZGUI_API bool          InputInt4(const char* label, int v[4], BezGuiInputTextFlags flags = 0);
    BEZGUI_API bool          InputDouble(const char* label, double* v, double step = 0.0, double step_fast = 0.0, const char* format = "%.6f", BezGuiInputTextFlags flags = 0);
    BEZGUI_API bool          InputScalar(const char* label, BezGuiDataType data_type, void* p_data, const void* p_step = NULL, const void* p_step_fast = NULL, const char* format = NULL, BezGuiInputTextFlags flags = 0);
    BEZGUI_API bool          InputScalarN(const char* label, BezGuiDataType data_type, void* p_data, int components, const void* p_step = NULL, const void* p_step_fast = NULL, const char* format = NULL, BezGuiInputTextFlags flags = 0);

    BEZGUI_API bool          ColorEdit3(const char* label, float col[3], BezGuiColorEditFlags flags = 0);
    BEZGUI_API bool          ColorEdit4(const char* label, float col[4], BezGuiColorEditFlags flags = 0);
    BEZGUI_API bool          ColorPicker3(const char* label, float col[3], BezGuiColorEditFlags flags = 0);
    BEZGUI_API bool          ColorPicker4(const char* label, float col[4], BezGuiColorEditFlags flags = 0, const float* ref_col = NULL);
    BEZGUI_API bool          ColorButton(const char* desc_id, const ImVec4& col, BezGuiColorEditFlags flags = 0, const ImVec2& size = ImVec2(0, 0));
    BEZGUI_API void          SetColorEditOptions(BezGuiColorEditFlags flags);

    BEZGUI_API bool          TreeNode(const char* label);
    BEZGUI_API bool          TreeNode(const char* str_id, const char* fmt, ...) IM_FMTARGS(2);
    BEZGUI_API bool          TreeNode(const void* ptr_id, const char* fmt, ...) IM_FMTARGS(2);
    BEZGUI_API bool          TreeNodeV(const char* str_id, const char* fmt, va_list args) IM_FMTLIST(2);
    BEZGUI_API bool          TreeNodeV(const void* ptr_id, const char* fmt, va_list args) IM_FMTLIST(2);
    BEZGUI_API bool          TreeNodeEx(const char* label, BezGuiTreeNodeFlags flags = 0);
    BEZGUI_API bool          TreeNodeEx(const char* str_id, BezGuiTreeNodeFlags flags, const char* fmt, ...) IM_FMTARGS(3);
    BEZGUI_API bool          TreeNodeEx(const void* ptr_id, BezGuiTreeNodeFlags flags, const char* fmt, ...) IM_FMTARGS(3);
    BEZGUI_API bool          TreeNodeExV(const char* str_id, BezGuiTreeNodeFlags flags, const char* fmt, va_list args) IM_FMTLIST(3);
    BEZGUI_API bool          TreeNodeExV(const void* ptr_id, BezGuiTreeNodeFlags flags, const char* fmt, va_list args) IM_FMTLIST(3);
    BEZGUI_API void          TreePush(const char* str_id);
    BEZGUI_API void          TreePush(const void* ptr_id);
    BEZGUI_API void          TreePop();
    BEZGUI_API float         GetTreeNodeToLabelSpacing();
    BEZGUI_API bool          CollapsingHeader(const char* label, BezGuiTreeNodeFlags flags = 0);
    BEZGUI_API bool          CollapsingHeader(const char* label, bool* p_visible, BezGuiTreeNodeFlags flags = 0);
    BEZGUI_API void          SetNextItemOpen(bool is_open, BezGuiCond cond = 0);
    BEZGUI_API void          SetNextItemStorageID(BezGuiID storage_id);

    BEZGUI_API bool          Selectable(const char* label, bool selected = false, BezGuiSelectableFlags flags = 0, const ImVec2& size = ImVec2(0, 0));
    BEZGUI_API bool          Selectable(const char* label, bool* p_selected, BezGuiSelectableFlags flags = 0, const ImVec2& size = ImVec2(0, 0));

    BEZGUI_API BezGuiMultiSelectIO*   BeginMultiSelect(BezGuiMultiSelectFlags flags, int selection_size = -1, int items_count = -1);
    BEZGUI_API BezGuiMultiSelectIO*   EndMultiSelect();
    BEZGUI_API void                  SetNextItemSelectionUserData(BezGuiSelectionUserData selection_user_data);
    BEZGUI_API bool                  IsItemToggledSelection();

    BEZGUI_API bool          BeginListBox(const char* label, const ImVec2& size = ImVec2(0, 0));
    BEZGUI_API void          EndListBox();
    BEZGUI_API bool          ListBox(const char* label, int* current_item, const char* const items[], int items_count, int height_in_items = -1);
    BEZGUI_API bool          ListBox(const char* label, int* current_item, const char* (*getter)(void* user_data, int idx), void* user_data, int items_count, int height_in_items = -1);

    BEZGUI_API void          PlotLines(const char* label, const float* values, int values_count, int values_offset = 0, const char* overlay_text = NULL, float scale_min = FLT_MAX, float scale_max = FLT_MAX, ImVec2 graph_size = ImVec2(0, 0), int stride = sizeof(float));
    BEZGUI_API void          PlotLines(const char* label, float(*values_getter)(void* data, int idx), void* data, int values_count, int values_offset = 0, const char* overlay_text = NULL, float scale_min = FLT_MAX, float scale_max = FLT_MAX, ImVec2 graph_size = ImVec2(0, 0));
    BEZGUI_API void          PlotHistogram(const char* label, const float* values, int values_count, int values_offset = 0, const char* overlay_text = NULL, float scale_min = FLT_MAX, float scale_max = FLT_MAX, ImVec2 graph_size = ImVec2(0, 0), int stride = sizeof(float));
    BEZGUI_API void          PlotHistogram(const char* label, float (*values_getter)(void* data, int idx), void* data, int values_count, int values_offset = 0, const char* overlay_text = NULL, float scale_min = FLT_MAX, float scale_max = FLT_MAX, ImVec2 graph_size = ImVec2(0, 0));

    BEZGUI_API void          Value(const char* prefix, bool b);
    BEZGUI_API void          Value(const char* prefix, int v);
    BEZGUI_API void          Value(const char* prefix, unsigned int v);
    BEZGUI_API void          Value(const char* prefix, float v, const char* float_format = NULL);

    BEZGUI_API bool          BeginMenuBar();
    BEZGUI_API void          EndMenuBar();
    BEZGUI_API bool          BeginMainMenuBar();
    BEZGUI_API void          EndMainMenuBar();
    BEZGUI_API bool          BeginMenu(const char* label, bool enabled = true);
    BEZGUI_API void          EndMenu();
    BEZGUI_API bool          MenuItem(const char* label, const char* shortcut = NULL, bool selected = false, bool enabled = true);
    BEZGUI_API bool          MenuItem(const char* label, const char* shortcut, bool* p_selected, bool enabled = true);

    BEZGUI_API bool          BeginTooltip();
    BEZGUI_API void          EndTooltip();
    BEZGUI_API void          SetTooltip(const char* fmt, ...) IM_FMTARGS(1);
    BEZGUI_API void          SetTooltipV(const char* fmt, va_list args) IM_FMTLIST(1);

    BEZGUI_API bool          BeginItemTooltip();
    BEZGUI_API void          SetItemTooltip(const char* fmt, ...) IM_FMTARGS(1);
    BEZGUI_API void          SetItemTooltipV(const char* fmt, va_list args) IM_FMTLIST(1);

    BEZGUI_API bool          BeginPopup(const char* str_id, BezGuiWindowFlags flags = 0);
    BEZGUI_API bool          BeginPopupModal(const char* name, bool* p_open = NULL, BezGuiWindowFlags flags = 0);
    BEZGUI_API void          EndPopup();

    BEZGUI_API void          OpenPopup(const char* str_id, BezGuiPopupFlags popup_flags = 0);
    BEZGUI_API void          OpenPopup(BezGuiID id, BezGuiPopupFlags popup_flags = 0);
    BEZGUI_API void          OpenPopupOnItemClick(const char* str_id = NULL, BezGuiPopupFlags popup_flags = 1);
    BEZGUI_API void          CloseCurrentPopup();

    BEZGUI_API bool          BeginPopupContextItem(const char* str_id = NULL, BezGuiPopupFlags popup_flags = 1);
    BEZGUI_API bool          BeginPopupContextWindow(const char* str_id = NULL, BezGuiPopupFlags popup_flags = 1);
    BEZGUI_API bool          BeginPopupContextVoid(const char* str_id = NULL, BezGuiPopupFlags popup_flags = 1);

    BEZGUI_API bool          IsPopupOpen(const char* str_id, BezGuiPopupFlags flags = 0);

    BEZGUI_API bool          BeginTable(const char* str_id, int columns, BezGuiTableFlags flags = 0, const ImVec2& outer_size = ImVec2(0.0f, 0.0f), float inner_width = 0.0f);
    BEZGUI_API void          EndTable();
    BEZGUI_API void          TableNextRow(BezGuiTableRowFlags row_flags = 0, float min_row_height = 0.0f);
    BEZGUI_API bool          TableNextColumn();
    BEZGUI_API bool          TableSetColumnIndex(int column_n);

    BEZGUI_API void          TableSetupColumn(const char* label, BezGuiTableColumnFlags flags = 0, float init_width_or_weight = 0.0f, BezGuiID user_id = 0);
    BEZGUI_API void          TableSetupScrollFreeze(int cols, int rows);
    BEZGUI_API void          TableHeader(const char* label);
    BEZGUI_API void          TableHeadersRow();
    BEZGUI_API void          TableAngledHeadersRow();

    BEZGUI_API BezGuiTableSortSpecs*  TableGetSortSpecs();
    BEZGUI_API int                   TableGetColumnCount();
    BEZGUI_API int                   TableGetColumnIndex();
    BEZGUI_API int                   TableGetRowIndex();
    BEZGUI_API const char*           TableGetColumnName(int column_n = -1);
    BEZGUI_API BezGuiTableColumnFlags TableGetColumnFlags(int column_n = -1);
    BEZGUI_API void                  TableSetColumnEnabled(int column_n, bool v);
    BEZGUI_API int                   TableGetHoveredColumn();
    BEZGUI_API void                  TableSetBgColor(BezGuiTableBgTarget target, ImU32 color, int column_n = -1);

    BEZGUI_API void          Columns(int count = 1, const char* id = NULL, bool borders = true);
    BEZGUI_API void          NextColumn();
    BEZGUI_API int           GetColumnIndex();
    BEZGUI_API float         GetColumnWidth(int column_index = -1);
    BEZGUI_API void          SetColumnWidth(int column_index, float width);
    BEZGUI_API float         GetColumnOffset(int column_index = -1);
    BEZGUI_API void          SetColumnOffset(int column_index, float offset_x);
    BEZGUI_API int           GetColumnsCount();

    BEZGUI_API bool          BeginTabBar(const char* str_id, BezGuiTabBarFlags flags = 0);
    BEZGUI_API void          EndTabBar();
    BEZGUI_API bool          BeginTabItem(const char* label, bool* p_open = NULL, BezGuiTabItemFlags flags = 0);
    BEZGUI_API void          EndTabItem();
    BEZGUI_API bool          TabItemButton(const char* label, BezGuiTabItemFlags flags = 0);
    BEZGUI_API void          SetTabItemClosed(const char* tab_or_docked_window_label);

    BEZGUI_API void          LogToTTY(int auto_open_depth = -1);
    BEZGUI_API void          LogToFile(int auto_open_depth = -1, const char* filename = NULL);
    BEZGUI_API void          LogToClipboard(int auto_open_depth = -1);
    BEZGUI_API void          LogFinish();
    BEZGUI_API void          LogButtons();
    BEZGUI_API void          LogText(const char* fmt, ...) IM_FMTARGS(1);
    BEZGUI_API void          LogTextV(const char* fmt, va_list args) IM_FMTLIST(1);

    BEZGUI_API bool          BeginDragDropSource(BezGuiDragDropFlags flags = 0);
    BEZGUI_API bool          SetDragDropPayload(const char* type, const void* data, size_t sz, BezGuiCond cond = 0);
    BEZGUI_API void          EndDragDropSource();
    BEZGUI_API bool                  BeginDragDropTarget();
    BEZGUI_API const BezGuiPayload*   AcceptDragDropPayload(const char* type, BezGuiDragDropFlags flags = 0);
    BEZGUI_API void                  EndDragDropTarget();
    BEZGUI_API const BezGuiPayload*   GetDragDropPayload();

    BEZGUI_API void          BeginDisabled(bool disabled = true);
    BEZGUI_API void          EndDisabled();

    BEZGUI_API void          PushClipRect(const ImVec2& clip_rect_min, const ImVec2& clip_rect_max, bool intersect_with_current_clip_rect);
    BEZGUI_API void          PopClipRect();

    BEZGUI_API void          SetItemDefaultFocus();
    BEZGUI_API void          SetKeyboardFocusHere(int offset = 0);

    BEZGUI_API void          SetNavCursorVisible(bool visible);

    BEZGUI_API void          SetNextItemAllowOverlap();

    BEZGUI_API bool          IsItemHovered(BezGuiHoveredFlags flags = 0);
    BEZGUI_API bool          IsItemActive();
    BEZGUI_API bool          IsItemFocused();
    BEZGUI_API bool          IsItemClicked(BezGuiMouseButton mouse_button = 0);
    BEZGUI_API bool          IsItemVisible();
    BEZGUI_API bool          IsItemEdited();
    BEZGUI_API bool          IsItemActivated();
    BEZGUI_API bool          IsItemDeactivated();
    BEZGUI_API bool          IsItemDeactivatedAfterEdit();
    BEZGUI_API bool          IsItemToggledOpen();
    BEZGUI_API bool          IsAnyItemHovered();
    BEZGUI_API bool          IsAnyItemActive();
    BEZGUI_API bool          IsAnyItemFocused();
    BEZGUI_API BezGuiID       GetItemID();
    BEZGUI_API ImVec2        GetItemRectMin();
    BEZGUI_API ImVec2        GetItemRectMax();
    BEZGUI_API ImVec2        GetItemRectSize();

    BEZGUI_API BezGuiViewport* GetMainViewport();

    BEZGUI_API ImDrawList*   GetBackgroundDrawList();
    BEZGUI_API ImDrawList*   GetForegroundDrawList();

    BEZGUI_API bool          IsRectVisible(const ImVec2& size);
    BEZGUI_API bool          IsRectVisible(const ImVec2& rect_min, const ImVec2& rect_max);
    BEZGUI_API double        GetTime();
    BEZGUI_API int           GetFrameCount();
    BEZGUI_API ImDrawListSharedData* GetDrawListSharedData();
    BEZGUI_API const char*   GetStyleColorName(BezGuiCol idx);
    BEZGUI_API void          SetStateStorage(BezGuiStorage* storage);
    BEZGUI_API BezGuiStorage* GetStateStorage();

    BEZGUI_API ImVec2        CalcTextSize(const char* text, const char* text_end = NULL, bool hide_text_after_double_hash = false, float wrap_width = -1.0f);

    BEZGUI_API ImVec4        ColorConvertU32ToFloat4(ImU32 in);
    BEZGUI_API ImU32         ColorConvertFloat4ToU32(const ImVec4& in);
    BEZGUI_API void          ColorConvertRGBtoHSV(float r, float g, float b, float& out_h, float& out_s, float& out_v);
    BEZGUI_API void          ColorConvertHSVtoRGB(float h, float s, float v, float& out_r, float& out_g, float& out_b);

    BEZGUI_API bool          IsKeyDown(BezGuiKey key);
    BEZGUI_API bool          IsKeyPressed(BezGuiKey key, bool repeat = true);
    BEZGUI_API bool          IsKeyReleased(BezGuiKey key);
    BEZGUI_API bool          IsKeyChordPressed(BezGuiKeyChord key_chord);
    BEZGUI_API int           GetKeyPressedAmount(BezGuiKey key, float repeat_delay, float rate);
    BEZGUI_API const char*   GetKeyName(BezGuiKey key);
    BEZGUI_API void          SetNextFrameWantCaptureKeyboard(bool want_capture_keyboard);

    BEZGUI_API bool          Shortcut(BezGuiKeyChord key_chord, BezGuiInputFlags flags = 0);
    BEZGUI_API void          SetNextItemShortcut(BezGuiKeyChord key_chord, BezGuiInputFlags flags = 0);

    BEZGUI_API void          SetItemKeyOwner(BezGuiKey key);

    BEZGUI_API bool          IsMouseDown(BezGuiMouseButton button);
    BEZGUI_API bool          IsMouseClicked(BezGuiMouseButton button, bool repeat = false);
    BEZGUI_API bool          IsMouseReleased(BezGuiMouseButton button);
    BEZGUI_API bool          IsMouseDoubleClicked(BezGuiMouseButton button);
    BEZGUI_API bool          IsMouseReleasedWithDelay(BezGuiMouseButton button, float delay);
    BEZGUI_API int           GetMouseClickedCount(BezGuiMouseButton button);
    BEZGUI_API bool          IsMouseHoveringRect(const ImVec2& r_min, const ImVec2& r_max, bool clip = true);
    BEZGUI_API bool          IsMousePosValid(const ImVec2* mouse_pos = NULL);
    BEZGUI_API bool          IsAnyMouseDown();
    BEZGUI_API ImVec2        GetMousePos();
    BEZGUI_API ImVec2        GetMousePosOnOpeningCurrentPopup();
    BEZGUI_API bool          IsMouseDragging(BezGuiMouseButton button, float lock_threshold = -1.0f);
    BEZGUI_API ImVec2        GetMouseDragDelta(BezGuiMouseButton button = 0, float lock_threshold = -1.0f);
    BEZGUI_API void          ResetMouseDragDelta(BezGuiMouseButton button = 0);
    BEZGUI_API BezGuiMouseCursor GetMouseCursor();
    BEZGUI_API void          SetMouseCursor(BezGuiMouseCursor cursor_type);
    BEZGUI_API void          SetNextFrameWantCaptureMouse(bool want_capture_mouse);

    BEZGUI_API const char*   GetClipboardText();
    BEZGUI_API void          SetClipboardText(const char* text);

    BEZGUI_API void          LoadIniSettingsFromDisk(const char* ini_filename);
    BEZGUI_API void          LoadIniSettingsFromMemory(const char* ini_data, size_t ini_size=0);
    BEZGUI_API void          SaveIniSettingsToDisk(const char* ini_filename);
    BEZGUI_API const char*   SaveIniSettingsToMemory(size_t* out_ini_size = NULL);

    BEZGUI_API void          DebugTextEncoding(const char* text);
    BEZGUI_API void          DebugFlashStyleColor(BezGuiCol idx);
    BEZGUI_API void          DebugStartItemPicker();
    BEZGUI_API bool          DebugCheckVersionAndDataLayout(const char* version_str, size_t sz_io, size_t sz_style, size_t sz_vec2, size_t sz_vec4, size_t sz_drawvert, size_t sz_drawidx);
#ifndef BEZGUI_DISABLE_DEBUG_TOOLS
    BEZGUI_API void          DebugLog(const char* fmt, ...)           IM_FMTARGS(1);
    BEZGUI_API void          DebugLogV(const char* fmt, va_list args) IM_FMTLIST(1);
#endif

    BEZGUI_API void          SetAllocatorFunctions(BezGuiMemAllocFunc alloc_func, BezGuiMemFreeFunc free_func, void* user_data = NULL);
    BEZGUI_API void          GetAllocatorFunctions(BezGuiMemAllocFunc* p_alloc_func, BezGuiMemFreeFunc* p_free_func, void** p_user_data);
    BEZGUI_API void*         MemAlloc(size_t size);
    BEZGUI_API void          MemFree(void* ptr);

}

enum BezGuiWindowFlags_
{
    BezGuiWindowFlags_None                   = 0,
    BezGuiWindowFlags_NoTitleBar             = 1 << 0,
    BezGuiWindowFlags_NoResize               = 1 << 1,
    BezGuiWindowFlags_NoMove                 = 1 << 2,
    BezGuiWindowFlags_NoScrollbar            = 1 << 3,
    BezGuiWindowFlags_NoScrollWithMouse      = 1 << 4,
    BezGuiWindowFlags_NoCollapse             = 1 << 5,
    BezGuiWindowFlags_AlwaysAutoResize       = 1 << 6,
    BezGuiWindowFlags_NoBackground           = 1 << 7,
    BezGuiWindowFlags_NoSavedSettings        = 1 << 8,
    BezGuiWindowFlags_NoMouseInputs          = 1 << 9,
    BezGuiWindowFlags_MenuBar                = 1 << 10,
    BezGuiWindowFlags_HorizontalScrollbar    = 1 << 11,
    BezGuiWindowFlags_NoFocusOnAppearing     = 1 << 12,
    BezGuiWindowFlags_NoBringToFrontOnFocus  = 1 << 13,
    BezGuiWindowFlags_AlwaysVerticalScrollbar= 1 << 14,
    BezGuiWindowFlags_AlwaysHorizontalScrollbar=1<< 15,
    BezGuiWindowFlags_NoNavInputs            = 1 << 16,
    BezGuiWindowFlags_NoNavFocus             = 1 << 17,
    BezGuiWindowFlags_UnsavedDocument        = 1 << 18,
    BezGuiWindowFlags_NoNav                  = BezGuiWindowFlags_NoNavInputs | BezGuiWindowFlags_NoNavFocus,
    BezGuiWindowFlags_NoDecoration           = BezGuiWindowFlags_NoTitleBar | BezGuiWindowFlags_NoResize | BezGuiWindowFlags_NoScrollbar | BezGuiWindowFlags_NoCollapse,
    BezGuiWindowFlags_NoInputs               = BezGuiWindowFlags_NoMouseInputs | BezGuiWindowFlags_NoNavInputs | BezGuiWindowFlags_NoNavFocus,

    BezGuiWindowFlags_ChildWindow            = 1 << 24,
    BezGuiWindowFlags_Tooltip                = 1 << 25,
    BezGuiWindowFlags_Popup                  = 1 << 26,
    BezGuiWindowFlags_Modal                  = 1 << 27,
    BezGuiWindowFlags_ChildMenu              = 1 << 28,

#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS
    BezGuiWindowFlags_NavFlattened           = 1 << 29,
    BezGuiWindowFlags_AlwaysUseWindowPadding = 1 << 30,
#endif
};

enum BezGuiChildFlags_
{
    BezGuiChildFlags_None                    = 0,
    BezGuiChildFlags_Borders                 = 1 << 0,
    BezGuiChildFlags_AlwaysUseWindowPadding  = 1 << 1,
    BezGuiChildFlags_ResizeX                 = 1 << 2,
    BezGuiChildFlags_ResizeY                 = 1 << 3,
    BezGuiChildFlags_AutoResizeX             = 1 << 4,
    BezGuiChildFlags_AutoResizeY             = 1 << 5,
    BezGuiChildFlags_AlwaysAutoResize        = 1 << 6,
    BezGuiChildFlags_FrameStyle              = 1 << 7,
    BezGuiChildFlags_NavFlattened            = 1 << 8,

#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS
    BezGuiChildFlags_Border                  = BezGuiChildFlags_Borders,
#endif
};

enum BezGuiItemFlags_
{
    BezGuiItemFlags_None                     = 0,
    BezGuiItemFlags_NoTabStop                = 1 << 0,
    BezGuiItemFlags_NoNav                    = 1 << 1,
    BezGuiItemFlags_NoNavDefaultFocus        = 1 << 2,
    BezGuiItemFlags_ButtonRepeat             = 1 << 3,
    BezGuiItemFlags_AutoClosePopups          = 1 << 4,
    BezGuiItemFlags_AllowDuplicateId         = 1 << 5,
};

enum BezGuiInputTextFlags_
{

    BezGuiInputTextFlags_None                = 0,
    BezGuiInputTextFlags_CharsDecimal        = 1 << 0,
    BezGuiInputTextFlags_CharsHexadecimal    = 1 << 1,
    BezGuiInputTextFlags_CharsScientific     = 1 << 2,
    BezGuiInputTextFlags_CharsUppercase      = 1 << 3,
    BezGuiInputTextFlags_CharsNoBlank        = 1 << 4,

    BezGuiInputTextFlags_AllowTabInput       = 1 << 5,
    BezGuiInputTextFlags_EnterReturnsTrue    = 1 << 6,
    BezGuiInputTextFlags_EscapeClearsAll     = 1 << 7,
    BezGuiInputTextFlags_CtrlEnterForNewLine = 1 << 8,

    BezGuiInputTextFlags_ReadOnly            = 1 << 9,
    BezGuiInputTextFlags_Password            = 1 << 10,
    BezGuiInputTextFlags_AlwaysOverwrite     = 1 << 11,
    BezGuiInputTextFlags_AutoSelectAll       = 1 << 12,
    BezGuiInputTextFlags_ParseEmptyRefVal    = 1 << 13,
    BezGuiInputTextFlags_DisplayEmptyRefVal  = 1 << 14,
    BezGuiInputTextFlags_NoHorizontalScroll  = 1 << 15,
    BezGuiInputTextFlags_NoUndoRedo          = 1 << 16,

    BezGuiInputTextFlags_ElideLeft           = 1 << 17,

    BezGuiInputTextFlags_CallbackCompletion  = 1 << 18,
    BezGuiInputTextFlags_CallbackHistory     = 1 << 19,
    BezGuiInputTextFlags_CallbackAlways      = 1 << 20,
    BezGuiInputTextFlags_CallbackCharFilter  = 1 << 21,
    BezGuiInputTextFlags_CallbackResize      = 1 << 22,
    BezGuiInputTextFlags_CallbackEdit        = 1 << 23,

};

enum BezGuiTreeNodeFlags_
{
    BezGuiTreeNodeFlags_None                 = 0,
    BezGuiTreeNodeFlags_Selected             = 1 << 0,
    BezGuiTreeNodeFlags_Framed               = 1 << 1,
    BezGuiTreeNodeFlags_AllowOverlap         = 1 << 2,
    BezGuiTreeNodeFlags_NoTreePushOnOpen     = 1 << 3,
    BezGuiTreeNodeFlags_NoAutoOpenOnLog      = 1 << 4,
    BezGuiTreeNodeFlags_DefaultOpen          = 1 << 5,
    BezGuiTreeNodeFlags_OpenOnDoubleClick    = 1 << 6,
    BezGuiTreeNodeFlags_OpenOnArrow          = 1 << 7,
    BezGuiTreeNodeFlags_Leaf                 = 1 << 8,
    BezGuiTreeNodeFlags_Bullet               = 1 << 9,
    BezGuiTreeNodeFlags_FramePadding         = 1 << 10,
    BezGuiTreeNodeFlags_SpanAvailWidth       = 1 << 11,
    BezGuiTreeNodeFlags_SpanFullWidth        = 1 << 12,
    BezGuiTreeNodeFlags_SpanLabelWidth       = 1 << 13,
    BezGuiTreeNodeFlags_SpanAllColumns       = 1 << 14,
    BezGuiTreeNodeFlags_LabelSpanAllColumns  = 1 << 15,

    BezGuiTreeNodeFlags_NavLeftJumpsBackHere = 1 << 17,
    BezGuiTreeNodeFlags_CollapsingHeader     = BezGuiTreeNodeFlags_Framed | BezGuiTreeNodeFlags_NoTreePushOnOpen | BezGuiTreeNodeFlags_NoAutoOpenOnLog,

#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS
    BezGuiTreeNodeFlags_AllowItemOverlap     = BezGuiTreeNodeFlags_AllowOverlap,
    BezGuiTreeNodeFlags_SpanTextWidth        = BezGuiTreeNodeFlags_SpanLabelWidth,
#endif
};

enum BezGuiPopupFlags_
{
    BezGuiPopupFlags_None                    = 0,
    BezGuiPopupFlags_MouseButtonLeft         = 0,
    BezGuiPopupFlags_MouseButtonRight        = 1,
    BezGuiPopupFlags_MouseButtonMiddle       = 2,
    BezGuiPopupFlags_MouseButtonMask_        = 0x1F,
    BezGuiPopupFlags_MouseButtonDefault_     = 1,
    BezGuiPopupFlags_NoReopen                = 1 << 5,

    BezGuiPopupFlags_NoOpenOverExistingPopup = 1 << 7,
    BezGuiPopupFlags_NoOpenOverItems         = 1 << 8,
    BezGuiPopupFlags_AnyPopupId              = 1 << 10,
    BezGuiPopupFlags_AnyPopupLevel           = 1 << 11,
    BezGuiPopupFlags_AnyPopup                = BezGuiPopupFlags_AnyPopupId | BezGuiPopupFlags_AnyPopupLevel,
};

enum BezGuiSelectableFlags_
{
    BezGuiSelectableFlags_None               = 0,
    BezGuiSelectableFlags_NoAutoClosePopups  = 1 << 0,
    BezGuiSelectableFlags_SpanAllColumns     = 1 << 1,
    BezGuiSelectableFlags_AllowDoubleClick   = 1 << 2,
    BezGuiSelectableFlags_Disabled           = 1 << 3,
    BezGuiSelectableFlags_AllowOverlap       = 1 << 4,
    BezGuiSelectableFlags_Highlight          = 1 << 5,

#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS
    BezGuiSelectableFlags_DontClosePopups    = BezGuiSelectableFlags_NoAutoClosePopups,
    BezGuiSelectableFlags_AllowItemOverlap   = BezGuiSelectableFlags_AllowOverlap,
#endif
};

enum BezGuiComboFlags_
{
    BezGuiComboFlags_None                    = 0,
    BezGuiComboFlags_PopupAlignLeft          = 1 << 0,
    BezGuiComboFlags_HeightSmall             = 1 << 1,
    BezGuiComboFlags_HeightRegular           = 1 << 2,
    BezGuiComboFlags_HeightLarge             = 1 << 3,
    BezGuiComboFlags_HeightLargest           = 1 << 4,
    BezGuiComboFlags_NoArrowButton           = 1 << 5,
    BezGuiComboFlags_NoPreview               = 1 << 6,
    BezGuiComboFlags_WidthFitPreview         = 1 << 7,
    BezGuiComboFlags_HeightMask_             = BezGuiComboFlags_HeightSmall | BezGuiComboFlags_HeightRegular | BezGuiComboFlags_HeightLarge | BezGuiComboFlags_HeightLargest,
};

enum BezGuiTabBarFlags_
{
    BezGuiTabBarFlags_None                           = 0,
    BezGuiTabBarFlags_Reorderable                    = 1 << 0,
    BezGuiTabBarFlags_AutoSelectNewTabs              = 1 << 1,
    BezGuiTabBarFlags_TabListPopupButton             = 1 << 2,
    BezGuiTabBarFlags_NoCloseWithMiddleMouseButton   = 1 << 3,
    BezGuiTabBarFlags_NoTabListScrollingButtons      = 1 << 4,
    BezGuiTabBarFlags_NoTooltip                      = 1 << 5,
    BezGuiTabBarFlags_DrawSelectedOverline           = 1 << 6,
    BezGuiTabBarFlags_FittingPolicyResizeDown        = 1 << 7,
    BezGuiTabBarFlags_FittingPolicyScroll            = 1 << 8,
    BezGuiTabBarFlags_FittingPolicyMask_             = BezGuiTabBarFlags_FittingPolicyResizeDown | BezGuiTabBarFlags_FittingPolicyScroll,
    BezGuiTabBarFlags_FittingPolicyDefault_          = BezGuiTabBarFlags_FittingPolicyResizeDown,
};

enum BezGuiTabItemFlags_
{
    BezGuiTabItemFlags_None                          = 0,
    BezGuiTabItemFlags_UnsavedDocument               = 1 << 0,
    BezGuiTabItemFlags_SetSelected                   = 1 << 1,
    BezGuiTabItemFlags_NoCloseWithMiddleMouseButton  = 1 << 2,
    BezGuiTabItemFlags_NoPushId                      = 1 << 3,
    BezGuiTabItemFlags_NoTooltip                     = 1 << 4,
    BezGuiTabItemFlags_NoReorder                     = 1 << 5,
    BezGuiTabItemFlags_Leading                       = 1 << 6,
    BezGuiTabItemFlags_Trailing                      = 1 << 7,
    BezGuiTabItemFlags_NoAssumedClosure              = 1 << 8,
};

enum BezGuiFocusedFlags_
{
    BezGuiFocusedFlags_None                          = 0,
    BezGuiFocusedFlags_ChildWindows                  = 1 << 0,
    BezGuiFocusedFlags_RootWindow                    = 1 << 1,
    BezGuiFocusedFlags_AnyWindow                     = 1 << 2,
    BezGuiFocusedFlags_NoPopupHierarchy              = 1 << 3,

    BezGuiFocusedFlags_RootAndChildWindows           = BezGuiFocusedFlags_RootWindow | BezGuiFocusedFlags_ChildWindows,
};

enum BezGuiHoveredFlags_
{
    BezGuiHoveredFlags_None                          = 0,
    BezGuiHoveredFlags_ChildWindows                  = 1 << 0,
    BezGuiHoveredFlags_RootWindow                    = 1 << 1,
    BezGuiHoveredFlags_AnyWindow                     = 1 << 2,
    BezGuiHoveredFlags_NoPopupHierarchy              = 1 << 3,

    BezGuiHoveredFlags_AllowWhenBlockedByPopup       = 1 << 5,

    BezGuiHoveredFlags_AllowWhenBlockedByActiveItem  = 1 << 7,
    BezGuiHoveredFlags_AllowWhenOverlappedByItem     = 1 << 8,
    BezGuiHoveredFlags_AllowWhenOverlappedByWindow   = 1 << 9,
    BezGuiHoveredFlags_AllowWhenDisabled             = 1 << 10,
    BezGuiHoveredFlags_NoNavOverride                 = 1 << 11,
    BezGuiHoveredFlags_AllowWhenOverlapped           = BezGuiHoveredFlags_AllowWhenOverlappedByItem | BezGuiHoveredFlags_AllowWhenOverlappedByWindow,
    BezGuiHoveredFlags_RectOnly                      = BezGuiHoveredFlags_AllowWhenBlockedByPopup | BezGuiHoveredFlags_AllowWhenBlockedByActiveItem | BezGuiHoveredFlags_AllowWhenOverlapped,
    BezGuiHoveredFlags_RootAndChildWindows           = BezGuiHoveredFlags_RootWindow | BezGuiHoveredFlags_ChildWindows,

    BezGuiHoveredFlags_ForTooltip                    = 1 << 12,

    BezGuiHoveredFlags_Stationary                    = 1 << 13,
    BezGuiHoveredFlags_DelayNone                     = 1 << 14,
    BezGuiHoveredFlags_DelayShort                    = 1 << 15,
    BezGuiHoveredFlags_DelayNormal                   = 1 << 16,
    BezGuiHoveredFlags_NoSharedDelay                 = 1 << 17,
};

enum BezGuiDragDropFlags_
{
    BezGuiDragDropFlags_None                         = 0,

    BezGuiDragDropFlags_SourceNoPreviewTooltip       = 1 << 0,
    BezGuiDragDropFlags_SourceNoDisableHover         = 1 << 1,
    BezGuiDragDropFlags_SourceNoHoldToOpenOthers     = 1 << 2,
    BezGuiDragDropFlags_SourceAllowNullID            = 1 << 3,
    BezGuiDragDropFlags_SourceExtern                 = 1 << 4,
    BezGuiDragDropFlags_PayloadAutoExpire            = 1 << 5,
    BezGuiDragDropFlags_PayloadNoCrossContext        = 1 << 6,
    BezGuiDragDropFlags_PayloadNoCrossProcess        = 1 << 7,

    BezGuiDragDropFlags_AcceptBeforeDelivery         = 1 << 10,
    BezGuiDragDropFlags_AcceptNoDrawDefaultRect      = 1 << 11,
    BezGuiDragDropFlags_AcceptNoPreviewTooltip       = 1 << 12,
    BezGuiDragDropFlags_AcceptPeekOnly               = BezGuiDragDropFlags_AcceptBeforeDelivery | BezGuiDragDropFlags_AcceptNoDrawDefaultRect,

#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS
    BezGuiDragDropFlags_SourceAutoExpirePayload = BezGuiDragDropFlags_PayloadAutoExpire,
#endif
};

#define BEZGUI_PAYLOAD_TYPE_COLOR_3F     "_COL3F"
#define BEZGUI_PAYLOAD_TYPE_COLOR_4F     "_COL4F"

enum BezGuiDataType_
{
    BezGuiDataType_S8,
    BezGuiDataType_U8,
    BezGuiDataType_S16,
    BezGuiDataType_U16,
    BezGuiDataType_S32,
    BezGuiDataType_U32,
    BezGuiDataType_S64,
    BezGuiDataType_U64,
    BezGuiDataType_Float,
    BezGuiDataType_Double,
    BezGuiDataType_Bool,
    BezGuiDataType_String,
    BezGuiDataType_COUNT
};

enum BezGuiDir : int
{
    BezGuiDir_None    = -1,
    BezGuiDir_Left    = 0,
    BezGuiDir_Right   = 1,
    BezGuiDir_Up      = 2,
    BezGuiDir_Down    = 3,
    BezGuiDir_COUNT
};

enum BezGuiSortDirection : ImU8
{
    BezGuiSortDirection_None         = 0,
    BezGuiSortDirection_Ascending    = 1,
    BezGuiSortDirection_Descending   = 2
};

enum BezGuiKey : int
{

    BezGuiKey_None = 0,
    BezGuiKey_NamedKey_BEGIN = 512,

    BezGuiKey_Tab = 512,
    BezGuiKey_LeftArrow,
    BezGuiKey_RightArrow,
    BezGuiKey_UpArrow,
    BezGuiKey_DownArrow,
    BezGuiKey_PageUp,
    BezGuiKey_PageDown,
    BezGuiKey_Home,
    BezGuiKey_End,
    BezGuiKey_Insert,
    BezGuiKey_Delete,
    BezGuiKey_Backspace,
    BezGuiKey_Space,
    BezGuiKey_Enter,
    BezGuiKey_Escape,
    BezGuiKey_LeftCtrl, BezGuiKey_LeftShift, BezGuiKey_LeftAlt, BezGuiKey_LeftSuper,
    BezGuiKey_RightCtrl, BezGuiKey_RightShift, BezGuiKey_RightAlt, BezGuiKey_RightSuper,
    BezGuiKey_Menu,
    BezGuiKey_0, BezGuiKey_1, BezGuiKey_2, BezGuiKey_3, BezGuiKey_4, BezGuiKey_5, BezGuiKey_6, BezGuiKey_7, BezGuiKey_8, BezGuiKey_9,
    BezGuiKey_A, BezGuiKey_B, BezGuiKey_C, BezGuiKey_D, BezGuiKey_E, BezGuiKey_F, BezGuiKey_G, BezGuiKey_H, BezGuiKey_I, BezGuiKey_J,
    BezGuiKey_K, BezGuiKey_L, BezGuiKey_M, BezGuiKey_N, BezGuiKey_O, BezGuiKey_P, BezGuiKey_Q, BezGuiKey_R, BezGuiKey_S, BezGuiKey_T,
    BezGuiKey_U, BezGuiKey_V, BezGuiKey_W, BezGuiKey_X, BezGuiKey_Y, BezGuiKey_Z,
    BezGuiKey_F1, BezGuiKey_F2, BezGuiKey_F3, BezGuiKey_F4, BezGuiKey_F5, BezGuiKey_F6,
    BezGuiKey_F7, BezGuiKey_F8, BezGuiKey_F9, BezGuiKey_F10, BezGuiKey_F11, BezGuiKey_F12,
    BezGuiKey_F13, BezGuiKey_F14, BezGuiKey_F15, BezGuiKey_F16, BezGuiKey_F17, BezGuiKey_F18,
    BezGuiKey_F19, BezGuiKey_F20, BezGuiKey_F21, BezGuiKey_F22, BezGuiKey_F23, BezGuiKey_F24,
    BezGuiKey_Apostrophe,
    BezGuiKey_Comma,
    BezGuiKey_Minus,
    BezGuiKey_Period,
    BezGuiKey_Slash,
    BezGuiKey_Semicolon,
    BezGuiKey_Equal,
    BezGuiKey_LeftBracket,
    BezGuiKey_Backslash,
    BezGuiKey_RightBracket,
    BezGuiKey_GraveAccent,
    BezGuiKey_CapsLock,
    BezGuiKey_ScrollLock,
    BezGuiKey_NumLock,
    BezGuiKey_PrintScreen,
    BezGuiKey_Pause,
    BezGuiKey_Keypad0, BezGuiKey_Keypad1, BezGuiKey_Keypad2, BezGuiKey_Keypad3, BezGuiKey_Keypad4,
    BezGuiKey_Keypad5, BezGuiKey_Keypad6, BezGuiKey_Keypad7, BezGuiKey_Keypad8, BezGuiKey_Keypad9,
    BezGuiKey_KeypadDecimal,
    BezGuiKey_KeypadDivide,
    BezGuiKey_KeypadMultiply,
    BezGuiKey_KeypadSubtract,
    BezGuiKey_KeypadAdd,
    BezGuiKey_KeypadEnter,
    BezGuiKey_KeypadEqual,
    BezGuiKey_AppBack,
    BezGuiKey_AppForward,
    BezGuiKey_Oem102,

    BezGuiKey_GamepadStart,
    BezGuiKey_GamepadBack,
    BezGuiKey_GamepadFaceLeft,
    BezGuiKey_GamepadFaceRight,
    BezGuiKey_GamepadFaceUp,
    BezGuiKey_GamepadFaceDown,
    BezGuiKey_GamepadDpadLeft,
    BezGuiKey_GamepadDpadRight,
    BezGuiKey_GamepadDpadUp,
    BezGuiKey_GamepadDpadDown,
    BezGuiKey_GamepadL1,
    BezGuiKey_GamepadR1,
    BezGuiKey_GamepadL2,
    BezGuiKey_GamepadR2,
    BezGuiKey_GamepadL3,
    BezGuiKey_GamepadR3,
    BezGuiKey_GamepadLStickLeft,
    BezGuiKey_GamepadLStickRight,
    BezGuiKey_GamepadLStickUp,
    BezGuiKey_GamepadLStickDown,
    BezGuiKey_GamepadRStickLeft,
    BezGuiKey_GamepadRStickRight,
    BezGuiKey_GamepadRStickUp,
    BezGuiKey_GamepadRStickDown,

    BezGuiKey_MouseLeft, BezGuiKey_MouseRight, BezGuiKey_MouseMiddle, BezGuiKey_MouseX1, BezGuiKey_MouseX2, BezGuiKey_MouseWheelX, BezGuiKey_MouseWheelY,

    BezGuiKey_ReservedForModCtrl, BezGuiKey_ReservedForModShift, BezGuiKey_ReservedForModAlt, BezGuiKey_ReservedForModSuper,
    BezGuiKey_NamedKey_END,

    BezGuiMod_None                   = 0,
    BezGuiMod_Ctrl                   = 1 << 12,
    BezGuiMod_Shift                  = 1 << 13,
    BezGuiMod_Alt                    = 1 << 14,
    BezGuiMod_Super                  = 1 << 15,
    BezGuiMod_Mask_                  = 0xF000,

    BezGuiKey_NamedKey_COUNT         = BezGuiKey_NamedKey_END - BezGuiKey_NamedKey_BEGIN,

#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS
    BezGuiKey_COUNT                  = BezGuiKey_NamedKey_END,
    BezGuiMod_Shortcut               = BezGuiMod_Ctrl,
    BezGuiKey_ModCtrl = BezGuiMod_Ctrl, BezGuiKey_ModShift = BezGuiMod_Shift, BezGuiKey_ModAlt = BezGuiMod_Alt, BezGuiKey_ModSuper = BezGuiMod_Super,

#endif
};

enum BezGuiInputFlags_
{
    BezGuiInputFlags_None                    = 0,
    BezGuiInputFlags_Repeat                  = 1 << 0,

    BezGuiInputFlags_RouteActive             = 1 << 10,
    BezGuiInputFlags_RouteFocused            = 1 << 11,
    BezGuiInputFlags_RouteGlobal             = 1 << 12,
    BezGuiInputFlags_RouteAlways             = 1 << 13,

    BezGuiInputFlags_RouteOverFocused        = 1 << 14,
    BezGuiInputFlags_RouteOverActive         = 1 << 15,
    BezGuiInputFlags_RouteUnlessBgFocused    = 1 << 16,
    BezGuiInputFlags_RouteFromRootWindow     = 1 << 17,

    BezGuiInputFlags_Tooltip                 = 1 << 18,
};

enum BezGuiConfigFlags_
{
    BezGuiConfigFlags_None                   = 0,
    BezGuiConfigFlags_NavEnableKeyboard      = 1 << 0,
    BezGuiConfigFlags_NavEnableGamepad       = 1 << 1,
    BezGuiConfigFlags_NoMouse                = 1 << 4,
    BezGuiConfigFlags_NoMouseCursorChange    = 1 << 5,
    BezGuiConfigFlags_NoKeyboard             = 1 << 6,

    BezGuiConfigFlags_IsSRGB                 = 1 << 20,
    BezGuiConfigFlags_IsTouchScreen          = 1 << 21,

#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS
    BezGuiConfigFlags_NavEnableSetMousePos   = 1 << 2,
    BezGuiConfigFlags_NavNoCaptureKeyboard   = 1 << 3,
#endif
};

enum BezGuiBackendFlags_
{
    BezGuiBackendFlags_None                  = 0,
    BezGuiBackendFlags_HasGamepad            = 1 << 0,
    BezGuiBackendFlags_HasMouseCursors       = 1 << 1,
    BezGuiBackendFlags_HasSetMousePos        = 1 << 2,
    BezGuiBackendFlags_RendererHasVtxOffset  = 1 << 3,
};

enum BezGuiCol_
{
    BezGuiCol_Text,
    BezGuiCol_TextDisabled,
    BezGuiCol_WindowBg,
    BezGuiCol_ChildBg,
    BezGuiCol_PopupBg,
    BezGuiCol_Border,
    BezGuiCol_BorderShadow,
    BezGuiCol_FrameBg,
    BezGuiCol_FrameBgHovered,
    BezGuiCol_FrameBgActive,
    BezGuiCol_TitleBg,
    BezGuiCol_TitleBgActive,
    BezGuiCol_TitleBgCollapsed,
    BezGuiCol_MenuBarBg,
    BezGuiCol_ScrollbarBg,
    BezGuiCol_ScrollbarGrab,
    BezGuiCol_ScrollbarGrabHovered,
    BezGuiCol_ScrollbarGrabActive,
    BezGuiCol_CheckMark,
    BezGuiCol_SliderGrab,
    BezGuiCol_SliderGrabActive,
    BezGuiCol_Button,
    BezGuiCol_ButtonHovered,
    BezGuiCol_ButtonActive,
    BezGuiCol_Header,
    BezGuiCol_HeaderHovered,
    BezGuiCol_HeaderActive,
    BezGuiCol_Separator,
    BezGuiCol_SeparatorHovered,
    BezGuiCol_SeparatorActive,
    BezGuiCol_ResizeGrip,
    BezGuiCol_ResizeGripHovered,
    BezGuiCol_ResizeGripActive,
    BezGuiCol_TabHovered,
    BezGuiCol_Tab,
    BezGuiCol_TabSelected,
    BezGuiCol_TabSelectedOverline,
    BezGuiCol_TabDimmed,
    BezGuiCol_TabDimmedSelected,
    BezGuiCol_TabDimmedSelectedOverline,
    BezGuiCol_PlotLines,
    BezGuiCol_PlotLinesHovered,
    BezGuiCol_PlotHistogram,
    BezGuiCol_PlotHistogramHovered,
    BezGuiCol_TableHeaderBg,
    BezGuiCol_TableBorderStrong,
    BezGuiCol_TableBorderLight,
    BezGuiCol_TableRowBg,
    BezGuiCol_TableRowBgAlt,
    BezGuiCol_TextLink,
    BezGuiCol_TextSelectedBg,
    BezGuiCol_DragDropTarget,
    BezGuiCol_NavCursor,
    BezGuiCol_NavWindowingHighlight,
    BezGuiCol_NavWindowingDimBg,
    BezGuiCol_ModalWindowDimBg,
    BezGuiCol_COUNT,

#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS
    BezGuiCol_TabActive = BezGuiCol_TabSelected,
    BezGuiCol_TabUnfocused = BezGuiCol_TabDimmed,
    BezGuiCol_TabUnfocusedActive = BezGuiCol_TabDimmedSelected,
    BezGuiCol_NavHighlight = BezGuiCol_NavCursor,
#endif
};

enum BezGuiStyleVar_
{

    BezGuiStyleVar_Alpha,
    BezGuiStyleVar_DisabledAlpha,
    BezGuiStyleVar_WindowPadding,
    BezGuiStyleVar_WindowRounding,
    BezGuiStyleVar_WindowBorderSize,
    BezGuiStyleVar_WindowMinSize,
    BezGuiStyleVar_WindowTitleAlign,
    BezGuiStyleVar_ChildRounding,
    BezGuiStyleVar_ChildBorderSize,
    BezGuiStyleVar_PopupRounding,
    BezGuiStyleVar_PopupBorderSize,
    BezGuiStyleVar_FramePadding,
    BezGuiStyleVar_FrameRounding,
    BezGuiStyleVar_FrameBorderSize,
    BezGuiStyleVar_ItemSpacing,
    BezGuiStyleVar_ItemInnerSpacing,
    BezGuiStyleVar_IndentSpacing,
    BezGuiStyleVar_CellPadding,
    BezGuiStyleVar_ScrollbarSize,
    BezGuiStyleVar_ScrollbarRounding,
    BezGuiStyleVar_GrabMinSize,
    BezGuiStyleVar_GrabRounding,
    BezGuiStyleVar_ImageBorderSize,
    BezGuiStyleVar_TabRounding,
    BezGuiStyleVar_TabBorderSize,
    BezGuiStyleVar_TabBarBorderSize,
    BezGuiStyleVar_TabBarOverlineSize,
    BezGuiStyleVar_TableAngledHeadersAngle,
    BezGuiStyleVar_TableAngledHeadersTextAlign,
    BezGuiStyleVar_ButtonTextAlign,
    BezGuiStyleVar_SelectableTextAlign,
    BezGuiStyleVar_SeparatorTextBorderSize,
    BezGuiStyleVar_SeparatorTextAlign,
    BezGuiStyleVar_SeparatorTextPadding,
    BezGuiStyleVar_COUNT
};

enum BezGuiButtonFlags_
{
    BezGuiButtonFlags_None                   = 0,
    BezGuiButtonFlags_MouseButtonLeft        = 1 << 0,
    BezGuiButtonFlags_MouseButtonRight       = 1 << 1,
    BezGuiButtonFlags_MouseButtonMiddle      = 1 << 2,
    BezGuiButtonFlags_MouseButtonMask_       = BezGuiButtonFlags_MouseButtonLeft | BezGuiButtonFlags_MouseButtonRight | BezGuiButtonFlags_MouseButtonMiddle,
    BezGuiButtonFlags_EnableNav              = 1 << 3,
};

enum BezGuiColorEditFlags_
{
    BezGuiColorEditFlags_None            = 0,
    BezGuiColorEditFlags_NoAlpha         = 1 << 1,
    BezGuiColorEditFlags_NoPicker        = 1 << 2,
    BezGuiColorEditFlags_NoOptions       = 1 << 3,
    BezGuiColorEditFlags_NoSmallPreview  = 1 << 4,
    BezGuiColorEditFlags_NoInputs        = 1 << 5,
    BezGuiColorEditFlags_NoTooltip       = 1 << 6,
    BezGuiColorEditFlags_NoLabel         = 1 << 7,
    BezGuiColorEditFlags_NoSidePreview   = 1 << 8,
    BezGuiColorEditFlags_NoDragDrop      = 1 << 9,
    BezGuiColorEditFlags_NoBorder        = 1 << 10,

    BezGuiColorEditFlags_AlphaOpaque     = 1 << 11,
    BezGuiColorEditFlags_AlphaNoBg       = 1 << 12,
    BezGuiColorEditFlags_AlphaPreviewHalf= 1 << 13,

    BezGuiColorEditFlags_AlphaBar        = 1 << 16,
    BezGuiColorEditFlags_HDR             = 1 << 19,
    BezGuiColorEditFlags_DisplayRGB      = 1 << 20,
    BezGuiColorEditFlags_DisplayHSV      = 1 << 21,
    BezGuiColorEditFlags_DisplayHex      = 1 << 22,
    BezGuiColorEditFlags_Uint8           = 1 << 23,
    BezGuiColorEditFlags_Float           = 1 << 24,
    BezGuiColorEditFlags_PickerHueBar    = 1 << 25,
    BezGuiColorEditFlags_PickerHueWheel  = 1 << 26,
    BezGuiColorEditFlags_InputRGB        = 1 << 27,
    BezGuiColorEditFlags_InputHSV        = 1 << 28,

    BezGuiColorEditFlags_DefaultOptions_ = BezGuiColorEditFlags_Uint8 | BezGuiColorEditFlags_DisplayRGB | BezGuiColorEditFlags_InputRGB | BezGuiColorEditFlags_PickerHueBar,

    BezGuiColorEditFlags_AlphaMask_      = BezGuiColorEditFlags_NoAlpha | BezGuiColorEditFlags_AlphaOpaque | BezGuiColorEditFlags_AlphaNoBg | BezGuiColorEditFlags_AlphaPreviewHalf,
    BezGuiColorEditFlags_DisplayMask_    = BezGuiColorEditFlags_DisplayRGB | BezGuiColorEditFlags_DisplayHSV | BezGuiColorEditFlags_DisplayHex,
    BezGuiColorEditFlags_DataTypeMask_   = BezGuiColorEditFlags_Uint8 | BezGuiColorEditFlags_Float,
    BezGuiColorEditFlags_PickerMask_     = BezGuiColorEditFlags_PickerHueWheel | BezGuiColorEditFlags_PickerHueBar,
    BezGuiColorEditFlags_InputMask_      = BezGuiColorEditFlags_InputRGB | BezGuiColorEditFlags_InputHSV,

#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS
    BezGuiColorEditFlags_AlphaPreview = 0,
#endif

};

enum BezGuiSliderFlags_
{
    BezGuiSliderFlags_None               = 0,
    BezGuiSliderFlags_Logarithmic        = 1 << 5,
    BezGuiSliderFlags_NoRoundToFormat    = 1 << 6,
    BezGuiSliderFlags_NoInput            = 1 << 7,
    BezGuiSliderFlags_WrapAround         = 1 << 8,
    BezGuiSliderFlags_ClampOnInput       = 1 << 9,
    BezGuiSliderFlags_ClampZeroRange     = 1 << 10,
    BezGuiSliderFlags_NoSpeedTweaks      = 1 << 11,
    BezGuiSliderFlags_AlwaysClamp        = BezGuiSliderFlags_ClampOnInput | BezGuiSliderFlags_ClampZeroRange,
    BezGuiSliderFlags_InvalidMask_       = 0x7000000F,
};

enum BezGuiMouseButton_
{
    BezGuiMouseButton_Left = 0,
    BezGuiMouseButton_Right = 1,
    BezGuiMouseButton_Middle = 2,
    BezGuiMouseButton_COUNT = 5
};

enum BezGuiMouseCursor_
{
    BezGuiMouseCursor_None = -1,
    BezGuiMouseCursor_Arrow = 0,
    BezGuiMouseCursor_TextInput,
    BezGuiMouseCursor_ResizeAll,
    BezGuiMouseCursor_ResizeNS,
    BezGuiMouseCursor_ResizeEW,
    BezGuiMouseCursor_ResizeNESW,
    BezGuiMouseCursor_ResizeNWSE,
    BezGuiMouseCursor_Hand,
    BezGuiMouseCursor_Wait,
    BezGuiMouseCursor_Progress,
    BezGuiMouseCursor_NotAllowed,
    BezGuiMouseCursor_COUNT
};

enum BezGuiMouseSource : int
{
    BezGuiMouseSource_Mouse = 0,
    BezGuiMouseSource_TouchScreen,
    BezGuiMouseSource_Pen,
    BezGuiMouseSource_COUNT
};

enum BezGuiCond_
{
    BezGuiCond_None          = 0,
    BezGuiCond_Always        = 1 << 0,
    BezGuiCond_Once          = 1 << 1,
    BezGuiCond_FirstUseEver  = 1 << 2,
    BezGuiCond_Appearing     = 1 << 3,
};

enum BezGuiTableFlags_
{

    BezGuiTableFlags_None                       = 0,
    BezGuiTableFlags_Resizable                  = 1 << 0,
    BezGuiTableFlags_Reorderable                = 1 << 1,
    BezGuiTableFlags_Hideable                   = 1 << 2,
    BezGuiTableFlags_Sortable                   = 1 << 3,
    BezGuiTableFlags_NoSavedSettings            = 1 << 4,
    BezGuiTableFlags_ContextMenuInBody          = 1 << 5,

    BezGuiTableFlags_RowBg                      = 1 << 6,
    BezGuiTableFlags_BordersInnerH              = 1 << 7,
    BezGuiTableFlags_BordersOuterH              = 1 << 8,
    BezGuiTableFlags_BordersInnerV              = 1 << 9,
    BezGuiTableFlags_BordersOuterV              = 1 << 10,
    BezGuiTableFlags_BordersH                   = BezGuiTableFlags_BordersInnerH | BezGuiTableFlags_BordersOuterH,
    BezGuiTableFlags_BordersV                   = BezGuiTableFlags_BordersInnerV | BezGuiTableFlags_BordersOuterV,
    BezGuiTableFlags_BordersInner               = BezGuiTableFlags_BordersInnerV | BezGuiTableFlags_BordersInnerH,
    BezGuiTableFlags_BordersOuter               = BezGuiTableFlags_BordersOuterV | BezGuiTableFlags_BordersOuterH,
    BezGuiTableFlags_Borders                    = BezGuiTableFlags_BordersInner | BezGuiTableFlags_BordersOuter,
    BezGuiTableFlags_NoBordersInBody            = 1 << 11,
    BezGuiTableFlags_NoBordersInBodyUntilResize = 1 << 12,

    BezGuiTableFlags_SizingFixedFit             = 1 << 13,
    BezGuiTableFlags_SizingFixedSame            = 2 << 13,
    BezGuiTableFlags_SizingStretchProp          = 3 << 13,
    BezGuiTableFlags_SizingStretchSame          = 4 << 13,

    BezGuiTableFlags_NoHostExtendX              = 1 << 16,
    BezGuiTableFlags_NoHostExtendY              = 1 << 17,
    BezGuiTableFlags_NoKeepColumnsVisible       = 1 << 18,
    BezGuiTableFlags_PreciseWidths              = 1 << 19,

    BezGuiTableFlags_NoClip                     = 1 << 20,

    BezGuiTableFlags_PadOuterX                  = 1 << 21,
    BezGuiTableFlags_NoPadOuterX                = 1 << 22,
    BezGuiTableFlags_NoPadInnerX                = 1 << 23,

    BezGuiTableFlags_ScrollX                    = 1 << 24,
    BezGuiTableFlags_ScrollY                    = 1 << 25,

    BezGuiTableFlags_SortMulti                  = 1 << 26,
    BezGuiTableFlags_SortTristate               = 1 << 27,

    BezGuiTableFlags_HighlightHoveredColumn     = 1 << 28,

    BezGuiTableFlags_SizingMask_                = BezGuiTableFlags_SizingFixedFit | BezGuiTableFlags_SizingFixedSame | BezGuiTableFlags_SizingStretchProp | BezGuiTableFlags_SizingStretchSame,
};

enum BezGuiTableColumnFlags_
{

    BezGuiTableColumnFlags_None                  = 0,
    BezGuiTableColumnFlags_Disabled              = 1 << 0,
    BezGuiTableColumnFlags_DefaultHide           = 1 << 1,
    BezGuiTableColumnFlags_DefaultSort           = 1 << 2,
    BezGuiTableColumnFlags_WidthStretch          = 1 << 3,
    BezGuiTableColumnFlags_WidthFixed            = 1 << 4,
    BezGuiTableColumnFlags_NoResize              = 1 << 5,
    BezGuiTableColumnFlags_NoReorder             = 1 << 6,
    BezGuiTableColumnFlags_NoHide                = 1 << 7,
    BezGuiTableColumnFlags_NoClip                = 1 << 8,
    BezGuiTableColumnFlags_NoSort                = 1 << 9,
    BezGuiTableColumnFlags_NoSortAscending       = 1 << 10,
    BezGuiTableColumnFlags_NoSortDescending      = 1 << 11,
    BezGuiTableColumnFlags_NoHeaderLabel         = 1 << 12,
    BezGuiTableColumnFlags_NoHeaderWidth         = 1 << 13,
    BezGuiTableColumnFlags_PreferSortAscending   = 1 << 14,
    BezGuiTableColumnFlags_PreferSortDescending  = 1 << 15,
    BezGuiTableColumnFlags_IndentEnable          = 1 << 16,
    BezGuiTableColumnFlags_IndentDisable         = 1 << 17,
    BezGuiTableColumnFlags_AngledHeader          = 1 << 18,

    BezGuiTableColumnFlags_IsEnabled             = 1 << 24,
    BezGuiTableColumnFlags_IsVisible             = 1 << 25,
    BezGuiTableColumnFlags_IsSorted              = 1 << 26,
    BezGuiTableColumnFlags_IsHovered             = 1 << 27,

    BezGuiTableColumnFlags_WidthMask_            = BezGuiTableColumnFlags_WidthStretch | BezGuiTableColumnFlags_WidthFixed,
    BezGuiTableColumnFlags_IndentMask_           = BezGuiTableColumnFlags_IndentEnable | BezGuiTableColumnFlags_IndentDisable,
    BezGuiTableColumnFlags_StatusMask_           = BezGuiTableColumnFlags_IsEnabled | BezGuiTableColumnFlags_IsVisible | BezGuiTableColumnFlags_IsSorted | BezGuiTableColumnFlags_IsHovered,
    BezGuiTableColumnFlags_NoDirectResize_       = 1 << 30,
};

enum BezGuiTableRowFlags_
{
    BezGuiTableRowFlags_None                     = 0,
    BezGuiTableRowFlags_Headers                  = 1 << 0,
};

enum BezGuiTableBgTarget_
{
    BezGuiTableBgTarget_None                     = 0,
    BezGuiTableBgTarget_RowBg0                   = 1,
    BezGuiTableBgTarget_RowBg1                   = 2,
    BezGuiTableBgTarget_CellBg                   = 3,
};

struct BezGuiTableSortSpecs
{
    const BezGuiTableColumnSortSpecs* Specs;
    int                         SpecsCount;
    bool                        SpecsDirty;

    BezGuiTableSortSpecs()       { memset(this, 0, sizeof(*this)); }
};

struct BezGuiTableColumnSortSpecs
{
    BezGuiID                     ColumnUserID;
    ImS16                       ColumnIndex;
    ImS16                       SortOrder;
    BezGuiSortDirection          SortDirection;

    BezGuiTableColumnSortSpecs() { memset(this, 0, sizeof(*this)); }
};

#ifndef BEZGUI_DISABLE_DEBUG_TOOLS
#define BEZGUI_DEBUG_LOG(...)        BezGui::DebugLog(__VA_ARGS__)
#else
#define BEZGUI_DEBUG_LOG(...)        ((void)0)
#endif

struct ImNewWrapper {};
inline void* operator new(size_t, ImNewWrapper, void* ptr) { return ptr; }
inline void  operator delete(void*, ImNewWrapper, void*)   {}
#define IM_ALLOC(_SIZE)                     BezGui::MemAlloc(_SIZE)
#define IM_FREE(_PTR)                       BezGui::MemFree(_PTR)
#define IM_PLACEMENT_NEW(_PTR)              new(ImNewWrapper(), _PTR)
#define IM_NEW(_TYPE)                       new(ImNewWrapper(), BezGui::MemAlloc(sizeof(_TYPE))) _TYPE
template<typename T> void IM_DELETE(T* p)   { if (p) { p->~T(); BezGui::MemFree(p); } }

IM_MSVC_RUNTIME_CHECKS_OFF
template<typename T>
struct ImVector
{
    int                 Size;
    int                 Capacity;
    T*                  Data;

    typedef T                   value_type;
    typedef value_type*         iterator;
    typedef const value_type*   const_iterator;

    inline ImVector()                                       { Size = Capacity = 0; Data = NULL; }
    inline ImVector(const ImVector<T>& src)                 { Size = Capacity = 0; Data = NULL; operator=(src); }
    inline ImVector<T>& operator=(const ImVector<T>& src)   { clear(); resize(src.Size); if (src.Data) memcpy(Data, src.Data, (size_t)Size * sizeof(T)); return *this; }
    inline ~ImVector()                                      { if (Data) IM_FREE(Data); }

    inline void         clear()                             { if (Data) { Size = Capacity = 0; IM_FREE(Data); Data = NULL; } }
    inline void         clear_delete()                      { for (int n = 0; n < Size; n++) IM_DELETE(Data[n]); clear(); }
    inline void         clear_destruct()                    { for (int n = 0; n < Size; n++) Data[n].~T(); clear(); }

    inline bool         empty() const                       { return Size == 0; }
    inline int          size() const                        { return Size; }
    inline int          size_in_bytes() const               { return Size * (int)sizeof(T); }
    inline int          max_size() const                    { return 0x7FFFFFFF / (int)sizeof(T); }
    inline int          capacity() const                    { return Capacity; }
    inline T&           operator[](int i)                   { IM_ASSERT(i >= 0 && i < Size); return Data[i]; }
    inline const T&     operator[](int i) const             { IM_ASSERT(i >= 0 && i < Size); return Data[i]; }

    inline T*           begin()                             { return Data; }
    inline const T*     begin() const                       { return Data; }
    inline T*           end()                               { return Data + Size; }
    inline const T*     end() const                         { return Data + Size; }
    inline T&           front()                             { IM_ASSERT(Size > 0); return Data[0]; }
    inline const T&     front() const                       { IM_ASSERT(Size > 0); return Data[0]; }
    inline T&           back()                              { IM_ASSERT(Size > 0); return Data[Size - 1]; }
    inline const T&     back() const                        { IM_ASSERT(Size > 0); return Data[Size - 1]; }
    inline void         swap(ImVector<T>& rhs)              { int rhs_size = rhs.Size; rhs.Size = Size; Size = rhs_size; int rhs_cap = rhs.Capacity; rhs.Capacity = Capacity; Capacity = rhs_cap; T* rhs_data = rhs.Data; rhs.Data = Data; Data = rhs_data; }

    inline int          _grow_capacity(int sz) const        { int new_capacity = Capacity ? (Capacity + Capacity / 2) : 8; return new_capacity > sz ? new_capacity : sz; }
    inline void         resize(int new_size)                { if (new_size > Capacity) reserve(_grow_capacity(new_size)); Size = new_size; }
    inline void         resize(int new_size, const T& v)    { if (new_size > Capacity) reserve(_grow_capacity(new_size)); if (new_size > Size) for (int n = Size; n < new_size; n++) memcpy(&Data[n], &v, sizeof(v)); Size = new_size; }
    inline void         shrink(int new_size)                { IM_ASSERT(new_size <= Size); Size = new_size; }
    inline void         reserve(int new_capacity)           { if (new_capacity <= Capacity) return; T* new_data = (T*)IM_ALLOC((size_t)new_capacity * sizeof(T)); if (Data) { memcpy(new_data, Data, (size_t)Size * sizeof(T)); IM_FREE(Data); } Data = new_data; Capacity = new_capacity; }
    inline void         reserve_discard(int new_capacity)   { if (new_capacity <= Capacity) return; if (Data) IM_FREE(Data); Data = (T*)IM_ALLOC((size_t)new_capacity * sizeof(T)); Capacity = new_capacity; }

    inline void         push_back(const T& v)               { if (Size == Capacity) reserve(_grow_capacity(Size + 1)); memcpy(&Data[Size], &v, sizeof(v)); Size++; }
    inline void         pop_back()                          { IM_ASSERT(Size > 0); Size--; }
    inline void         push_front(const T& v)              { if (Size == 0) push_back(v); else insert(Data, v); }
    inline T*           erase(const T* it)                  { IM_ASSERT(it >= Data && it < Data + Size); const ptrdiff_t off = it - Data; memmove(Data + off, Data + off + 1, ((size_t)Size - (size_t)off - 1) * sizeof(T)); Size--; return Data + off; }
    inline T*           erase(const T* it, const T* it_last){ IM_ASSERT(it >= Data && it < Data + Size && it_last >= it && it_last <= Data + Size); const ptrdiff_t count = it_last - it; const ptrdiff_t off = it - Data; memmove(Data + off, Data + off + count, ((size_t)Size - (size_t)off - (size_t)count) * sizeof(T)); Size -= (int)count; return Data + off; }
    inline T*           erase_unsorted(const T* it)         { IM_ASSERT(it >= Data && it < Data + Size);  const ptrdiff_t off = it - Data; if (it < Data + Size - 1) memcpy(Data + off, Data + Size - 1, sizeof(T)); Size--; return Data + off; }
    inline T*           insert(const T* it, const T& v)     { IM_ASSERT(it >= Data && it <= Data + Size); const ptrdiff_t off = it - Data; if (Size == Capacity) reserve(_grow_capacity(Size + 1)); if (off < (int)Size) memmove(Data + off + 1, Data + off, ((size_t)Size - (size_t)off) * sizeof(T)); memcpy(&Data[off], &v, sizeof(v)); Size++; return Data + off; }
    inline bool         contains(const T& v) const          { const T* data = Data;  const T* data_end = Data + Size; while (data < data_end) if (*data++ == v) return true; return false; }
    inline T*           find(const T& v)                    { T* data = Data;  const T* data_end = Data + Size; while (data < data_end) if (*data == v) break; else ++data; return data; }
    inline const T*     find(const T& v) const              { const T* data = Data;  const T* data_end = Data + Size; while (data < data_end) if (*data == v) break; else ++data; return data; }
    inline int          find_index(const T& v) const        { const T* data_end = Data + Size; const T* it = find(v); if (it == data_end) return -1; const ptrdiff_t off = it - Data; return (int)off; }
    inline bool         find_erase(const T& v)              { const T* it = find(v); if (it < Data + Size) { erase(it); return true; } return false; }
    inline bool         find_erase_unsorted(const T& v)     { const T* it = find(v); if (it < Data + Size) { erase_unsorted(it); return true; } return false; }
    inline int          index_from_ptr(const T* it) const   { IM_ASSERT(it >= Data && it < Data + Size); const ptrdiff_t off = it - Data; return (int)off; }
};
IM_MSVC_RUNTIME_CHECKS_RESTORE

struct BezGuiStyle
{
    float       Alpha;
    float       DisabledAlpha;
    ImVec2      WindowPadding;
    float       WindowRounding;
    float       WindowBorderSize;
    float       WindowBorderHoverPadding;
    ImVec2      WindowMinSize;
    ImVec2      WindowTitleAlign;
    BezGuiDir    WindowMenuButtonPosition;
    float       ChildRounding;
    float       ChildBorderSize;
    float       PopupRounding;
    float       PopupBorderSize;
    ImVec2      FramePadding;
    float       FrameRounding;
    float       FrameBorderSize;
    ImVec2      ItemSpacing;
    ImVec2      ItemInnerSpacing;
    ImVec2      CellPadding;
    ImVec2      TouchExtraPadding;
    float       IndentSpacing;
    float       ColumnsMinSpacing;
    float       ScrollbarSize;
    float       ScrollbarRounding;
    float       GrabMinSize;
    float       GrabRounding;
    float       LogSliderDeadzone;
    float       ImageBorderSize;
    float       TabRounding;
    float       TabBorderSize;
    float       TabCloseButtonMinWidthSelected;
    float       TabCloseButtonMinWidthUnselected;
    float       TabBarBorderSize;
    float       TabBarOverlineSize;
    float       TableAngledHeadersAngle;
    ImVec2      TableAngledHeadersTextAlign;
    BezGuiDir    ColorButtonPosition;
    ImVec2      ButtonTextAlign;
    ImVec2      SelectableTextAlign;
    float       SeparatorTextBorderSize;
    ImVec2      SeparatorTextAlign;
    ImVec2      SeparatorTextPadding;
    ImVec2      DisplayWindowPadding;
    ImVec2      DisplaySafeAreaPadding;
    float       MouseCursorScale;
    bool        AntiAliasedLines;
    bool        AntiAliasedLinesUseTex;
    bool        AntiAliasedFill;
    float       CurveTessellationTol;
    float       CircleTessellationMaxError;

    ImVec4      Colors[BezGuiCol_COUNT];

    float             HoverStationaryDelay;
    float             HoverDelayShort;
    float             HoverDelayNormal;
    BezGuiHoveredFlags HoverFlagsForTooltipMouse;
    BezGuiHoveredFlags HoverFlagsForTooltipNav;

    BEZGUI_API BezGuiStyle();
    BEZGUI_API void ScaleAllSizes(float scale_factor);

#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS

#endif
};

struct BezGuiKeyData
{
    bool        Down;
    float       DownDuration;
    float       DownDurationPrev;
    float       AnalogValue;
};

struct BezGuiIO
{

    BezGuiConfigFlags   ConfigFlags;
    BezGuiBackendFlags  BackendFlags;
    ImVec2      DisplaySize;
    float       DeltaTime;
    float       IniSavingRate;
    const char* IniFilename;
    const char* LogFilename;
    void*       UserData;

    ImFontAtlas*Fonts;
    float       FontGlobalScale;
    bool        FontAllowUserScaling;
    ImFont*     FontDefault;
    ImVec2      DisplayFramebufferScale;

    bool        ConfigNavSwapGamepadButtons;
    bool        ConfigNavMoveSetMousePos;
    bool        ConfigNavCaptureKeyboard;
    bool        ConfigNavEscapeClearFocusItem;
    bool        ConfigNavEscapeClearFocusWindow;
    bool        ConfigNavCursorVisibleAuto;
    bool        ConfigNavCursorVisibleAlways;

    bool        MouseDrawCursor;
    bool        ConfigMacOSXBehaviors;
    bool        ConfigInputTrickleEventQueue;
    bool        ConfigInputTextCursorBlink;
    bool        ConfigInputTextEnterKeepActive;
    bool        ConfigDragClickToInputText;
    bool        ConfigWindowsResizeFromEdges;
    bool        ConfigWindowsMoveFromTitleBarOnly;
    bool        ConfigWindowsCopyContentsWithCtrlC;
    bool        ConfigScrollbarScrollByPage;
    float       ConfigMemoryCompactTimer;

    float       MouseDoubleClickTime;
    float       MouseDoubleClickMaxDist;
    float       MouseDragThreshold;
    float       KeyRepeatDelay;
    float       KeyRepeatRate;

    bool        ConfigErrorRecovery;
    bool        ConfigErrorRecoveryEnableAssert;
    bool        ConfigErrorRecoveryEnableDebugLog;
    bool        ConfigErrorRecoveryEnableTooltip;

    bool        ConfigDebugIsDebuggerPresent;

    bool        ConfigDebugHighlightIdConflicts;
    bool        ConfigDebugHighlightIdConflictsShowItemPicker;

    bool        ConfigDebugBeginReturnValueOnce;
    bool        ConfigDebugBeginReturnValueLoop;

    bool        ConfigDebugIgnoreFocusLoss;

    bool        ConfigDebugIniSettings;

    const char* BackendPlatformName;
    const char* BackendRendererName;
    void*       BackendPlatformUserData;
    void*       BackendRendererUserData;
    void*       BackendLanguageUserData;

    BEZGUI_API void  AddKeyEvent(BezGuiKey key, bool down);
    BEZGUI_API void  AddKeyAnalogEvent(BezGuiKey key, bool down, float v);
    BEZGUI_API void  AddMousePosEvent(float x, float y);
    BEZGUI_API void  AddMouseButtonEvent(int button, bool down);
    BEZGUI_API void  AddMouseWheelEvent(float wheel_x, float wheel_y);
    BEZGUI_API void  AddMouseSourceEvent(BezGuiMouseSource source);
    BEZGUI_API void  AddFocusEvent(bool focused);
    BEZGUI_API void  AddInputCharacter(unsigned int c);
    BEZGUI_API void  AddInputCharacterUTF16(ImWchar16 c);
    BEZGUI_API void  AddInputCharactersUTF8(const char* str);

    BEZGUI_API void  SetKeyEventNativeData(BezGuiKey key, int native_keycode, int native_scancode, int native_legacy_index = -1);
    BEZGUI_API void  SetAppAcceptingEvents(bool accepting_events);
    BEZGUI_API void  ClearEventsQueue();
    BEZGUI_API void  ClearInputKeys();
    BEZGUI_API void  ClearInputMouse();
#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS
    BEZGUI_API void  ClearInputCharacters();
#endif

    bool        WantCaptureMouse;
    bool        WantCaptureKeyboard;
    bool        WantTextInput;
    bool        WantSetMousePos;
    bool        WantSaveIniSettings;
    bool        NavActive;
    bool        NavVisible;
    float       Framerate;
    int         MetricsRenderVertices;
    int         MetricsRenderIndices;
    int         MetricsRenderWindows;
    int         MetricsActiveWindows;
    ImVec2      MouseDelta;

    BezGuiContext* Ctx;

    ImVec2      MousePos;
    bool        MouseDown[5];
    float       MouseWheel;
    float       MouseWheelH;
    BezGuiMouseSource MouseSource;
    bool        KeyCtrl;
    bool        KeyShift;
    bool        KeyAlt;
    bool        KeySuper;

    BezGuiKeyChord KeyMods;
    BezGuiKeyData  KeysData[BezGuiKey_NamedKey_COUNT];
    bool        WantCaptureMouseUnlessPopupClose;
    ImVec2      MousePosPrev;
    ImVec2      MouseClickedPos[5];
    double      MouseClickedTime[5];
    bool        MouseClicked[5];
    bool        MouseDoubleClicked[5];
    ImU16       MouseClickedCount[5];
    ImU16       MouseClickedLastCount[5];
    bool        MouseReleased[5];
    double      MouseReleasedTime[5];
    bool        MouseDownOwned[5];
    bool        MouseDownOwnedUnlessPopupClose[5];
    bool        MouseWheelRequestAxisSwap;
    bool        MouseCtrlLeftAsRightClick;
    float       MouseDownDuration[5];
    float       MouseDownDurationPrev[5];
    float       MouseDragMaxDistanceSqr[5];
    float       PenPressure;
    bool        AppFocusLost;
    bool        AppAcceptingEvents;
    ImWchar16   InputQueueSurrogate;
    ImVector<ImWchar> InputQueueCharacters;

#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS
    const char* (*GetClipboardTextFn)(void* user_data);
    void        (*SetClipboardTextFn)(void* user_data, const char* text);
    void*       ClipboardUserData;
#endif

    BEZGUI_API   BezGuiIO();
};

struct BezGuiInputTextCallbackData
{
    BezGuiContext*       Ctx;
    BezGuiInputTextFlags EventFlag;
    BezGuiInputTextFlags Flags;
    void*               UserData;

    ImWchar             EventChar;
    BezGuiKey            EventKey;
    char*               Buf;
    int                 BufTextLen;
    int                 BufSize;
    bool                BufDirty;
    int                 CursorPos;
    int                 SelectionStart;
    int                 SelectionEnd;

    BEZGUI_API BezGuiInputTextCallbackData();
    BEZGUI_API void      DeleteChars(int pos, int bytes_count);
    BEZGUI_API void      InsertChars(int pos, const char* text, const char* text_end = NULL);
    void                SelectAll()             { SelectionStart = 0; SelectionEnd = BufTextLen; }
    void                ClearSelection()        { SelectionStart = SelectionEnd = BufTextLen; }
    bool                HasSelection() const    { return SelectionStart != SelectionEnd; }
};

struct BezGuiSizeCallbackData
{
    void*   UserData;
    ImVec2  Pos;
    ImVec2  CurrentSize;
    ImVec2  DesiredSize;
};

struct BezGuiPayload
{

    void*           Data;
    int             DataSize;

    BezGuiID         SourceId;
    BezGuiID         SourceParentId;
    int             DataFrameCount;
    char            DataType[32 + 1];
    bool            Preview;
    bool            Delivery;

    BezGuiPayload()  { Clear(); }
    void Clear()    { SourceId = SourceParentId = 0; Data = NULL; DataSize = 0; memset(DataType, 0, sizeof(DataType)); DataFrameCount = -1; Preview = Delivery = false; }
    bool IsDataType(const char* type) const { return DataFrameCount != -1 && strcmp(type, DataType) == 0; }
    bool IsPreview() const                  { return Preview; }
    bool IsDelivery() const                 { return Delivery; }
};

#define IM_UNICODE_CODEPOINT_INVALID 0xFFFD
#ifdef BEZGUI_USE_WCHAR32
#define IM_UNICODE_CODEPOINT_MAX     0x10FFFF
#else
#define IM_UNICODE_CODEPOINT_MAX     0xFFFF
#endif

struct BezGuiOnceUponAFrame
{
    BezGuiOnceUponAFrame() { RefFrame = -1; }
    mutable int RefFrame;
    operator bool() const { int current_frame = BezGui::GetFrameCount(); if (RefFrame == current_frame) return false; RefFrame = current_frame; return true; }
};

struct BezGuiTextFilter
{
    BEZGUI_API           BezGuiTextFilter(const char* default_filter = "");
    BEZGUI_API bool      Draw(const char* label = "Filter (inc,-exc)", float width = 0.0f);
    BEZGUI_API bool      PassFilter(const char* text, const char* text_end = NULL) const;
    BEZGUI_API void      Build();
    void                Clear()          { InputBuf[0] = 0; Build(); }
    bool                IsActive() const { return !Filters.empty(); }

    struct BezGuiTextRange
    {
        const char*     b;
        const char*     e;

        BezGuiTextRange()                                { b = e = NULL; }
        BezGuiTextRange(const char* _b, const char* _e)  { b = _b; e = _e; }
        bool            empty() const                   { return b == e; }
        BEZGUI_API void  split(char separator, ImVector<BezGuiTextRange>* out) const;
    };
    char                    InputBuf[256];
    ImVector<BezGuiTextRange>Filters;
    int                     CountGrep;
};

struct BezGuiTextBuffer
{
    ImVector<char>      Buf;
    BEZGUI_API static char EmptyString[1];

    BezGuiTextBuffer()   { }
    inline char         operator[](int i) const { IM_ASSERT(Buf.Data != NULL); return Buf.Data[i]; }
    const char*         begin() const           { return Buf.Data ? &Buf.front() : EmptyString; }
    const char*         end() const             { return Buf.Data ? &Buf.back() : EmptyString; }
    int                 size() const            { return Buf.Size ? Buf.Size - 1 : 0; }
    bool                empty() const           { return Buf.Size <= 1; }
    void                clear()                 { Buf.clear(); }
    void                resize(int size)        { if (Buf.Size > size) Buf.Data[size] = 0; Buf.resize(size ? size + 1 : 0, 0); }
    void                reserve(int capacity)   { Buf.reserve(capacity); }
    const char*         c_str() const           { return Buf.Data ? Buf.Data : EmptyString; }
    BEZGUI_API void      append(const char* str, const char* str_end = NULL);
    BEZGUI_API void      appendf(const char* fmt, ...) IM_FMTARGS(2);
    BEZGUI_API void      appendfv(const char* fmt, va_list args) IM_FMTLIST(2);
};

struct BezGuiStoragePair
{
    BezGuiID     key;
    union       { int val_i; float val_f; void* val_p; };
    BezGuiStoragePair(BezGuiID _key, int _val)    { key = _key; val_i = _val; }
    BezGuiStoragePair(BezGuiID _key, float _val)  { key = _key; val_f = _val; }
    BezGuiStoragePair(BezGuiID _key, void* _val)  { key = _key; val_p = _val; }
};

struct BezGuiStorage
{

    ImVector<BezGuiStoragePair>      Data;

    void                Clear() { Data.clear(); }
    BEZGUI_API int       GetInt(BezGuiID key, int default_val = 0) const;
    BEZGUI_API void      SetInt(BezGuiID key, int val);
    BEZGUI_API bool      GetBool(BezGuiID key, bool default_val = false) const;
    BEZGUI_API void      SetBool(BezGuiID key, bool val);
    BEZGUI_API float     GetFloat(BezGuiID key, float default_val = 0.0f) const;
    BEZGUI_API void      SetFloat(BezGuiID key, float val);
    BEZGUI_API void*     GetVoidPtr(BezGuiID key) const;
    BEZGUI_API void      SetVoidPtr(BezGuiID key, void* val);

    BEZGUI_API int*      GetIntRef(BezGuiID key, int default_val = 0);
    BEZGUI_API bool*     GetBoolRef(BezGuiID key, bool default_val = false);
    BEZGUI_API float*    GetFloatRef(BezGuiID key, float default_val = 0.0f);
    BEZGUI_API void**    GetVoidPtrRef(BezGuiID key, void* default_val = NULL);

    BEZGUI_API void      BuildSortByKey();

    BEZGUI_API void      SetAllInt(int val);

#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS

#endif
};

struct BezGuiListClipper
{
    BezGuiContext*   Ctx;
    int             DisplayStart;
    int             DisplayEnd;
    int             ItemsCount;
    float           ItemsHeight;
    float           StartPosY;
    double          StartSeekOffsetY;
    void*           TempData;

    BEZGUI_API BezGuiListClipper();
    BEZGUI_API ~BezGuiListClipper();
    BEZGUI_API void  Begin(int items_count, float items_height = -1.0f);
    BEZGUI_API void  End();
    BEZGUI_API bool  Step();

    inline void     IncludeItemByIndex(int item_index)                  { IncludeItemsByIndex(item_index, item_index + 1); }
    BEZGUI_API void  IncludeItemsByIndex(int item_begin, int item_end);

    BEZGUI_API void  SeekCursorForItem(int item_index);

#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS
    inline void IncludeRangeByIndices(int item_begin, int item_end)      { IncludeItemsByIndex(item_begin, item_end); }
    inline void ForceDisplayRangeByIndices(int item_begin, int item_end) { IncludeItemsByIndex(item_begin, item_end); }

#endif
};

#ifdef BEZGUI_DEFINE_MATH_OPERATORS
#define BEZGUI_DEFINE_MATH_OPERATORS_IMPLEMENTED
IM_MSVC_RUNTIME_CHECKS_OFF
static inline ImVec2  operator*(const ImVec2& lhs, const float rhs)     { return ImVec2(lhs.x * rhs, lhs.y * rhs); }
static inline ImVec2  operator/(const ImVec2& lhs, const float rhs)     { return ImVec2(lhs.x / rhs, lhs.y / rhs); }
static inline ImVec2  operator+(const ImVec2& lhs, const ImVec2& rhs)   { return ImVec2(lhs.x + rhs.x, lhs.y + rhs.y); }
static inline ImVec2  operator-(const ImVec2& lhs, const ImVec2& rhs)   { return ImVec2(lhs.x - rhs.x, lhs.y - rhs.y); }
static inline ImVec2  operator*(const ImVec2& lhs, const ImVec2& rhs)   { return ImVec2(lhs.x * rhs.x, lhs.y * rhs.y); }
static inline ImVec2  operator/(const ImVec2& lhs, const ImVec2& rhs)   { return ImVec2(lhs.x / rhs.x, lhs.y / rhs.y); }
static inline ImVec2  operator-(const ImVec2& lhs)                      { return ImVec2(-lhs.x, -lhs.y); }
static inline ImVec2& operator*=(ImVec2& lhs, const float rhs)          { lhs.x *= rhs; lhs.y *= rhs; return lhs; }
static inline ImVec2& operator/=(ImVec2& lhs, const float rhs)          { lhs.x /= rhs; lhs.y /= rhs; return lhs; }
static inline ImVec2& operator+=(ImVec2& lhs, const ImVec2& rhs)        { lhs.x += rhs.x; lhs.y += rhs.y; return lhs; }
static inline ImVec2& operator-=(ImVec2& lhs, const ImVec2& rhs)        { lhs.x -= rhs.x; lhs.y -= rhs.y; return lhs; }
static inline ImVec2& operator*=(ImVec2& lhs, const ImVec2& rhs)        { lhs.x *= rhs.x; lhs.y *= rhs.y; return lhs; }
static inline ImVec2& operator/=(ImVec2& lhs, const ImVec2& rhs)        { lhs.x /= rhs.x; lhs.y /= rhs.y; return lhs; }
static inline bool    operator==(const ImVec2& lhs, const ImVec2& rhs)  { return lhs.x == rhs.x && lhs.y == rhs.y; }
static inline bool    operator!=(const ImVec2& lhs, const ImVec2& rhs)  { return lhs.x != rhs.x || lhs.y != rhs.y; }
static inline ImVec4  operator+(const ImVec4& lhs, const ImVec4& rhs)   { return ImVec4(lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z, lhs.w + rhs.w); }
static inline ImVec4  operator-(const ImVec4& lhs, const ImVec4& rhs)   { return ImVec4(lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z, lhs.w - rhs.w); }
static inline ImVec4  operator*(const ImVec4& lhs, const ImVec4& rhs)   { return ImVec4(lhs.x * rhs.x, lhs.y * rhs.y, lhs.z * rhs.z, lhs.w * rhs.w); }
static inline bool    operator==(const ImVec4& lhs, const ImVec4& rhs)  { return lhs.x == rhs.x && lhs.y == rhs.y && lhs.z == rhs.z && lhs.w == rhs.w; }
static inline bool    operator!=(const ImVec4& lhs, const ImVec4& rhs)  { return lhs.x != rhs.x || lhs.y != rhs.y || lhs.z != rhs.z || lhs.w != rhs.w; }
IM_MSVC_RUNTIME_CHECKS_RESTORE
#endif

#ifndef IM_COL32_R_SHIFT
#ifdef BEZGUI_USE_BGRA_PACKED_COLOR
#define IM_COL32_R_SHIFT    16
#define IM_COL32_G_SHIFT    8
#define IM_COL32_B_SHIFT    0
#define IM_COL32_A_SHIFT    24
#define IM_COL32_A_MASK     0xFF000000
#else
#define IM_COL32_R_SHIFT    0
#define IM_COL32_G_SHIFT    8
#define IM_COL32_B_SHIFT    16
#define IM_COL32_A_SHIFT    24
#define IM_COL32_A_MASK     0xFF000000
#endif
#endif
#define IM_COL32(R,G,B,A)    (((ImU32)(A)<<IM_COL32_A_SHIFT) | ((ImU32)(B)<<IM_COL32_B_SHIFT) | ((ImU32)(G)<<IM_COL32_G_SHIFT) | ((ImU32)(R)<<IM_COL32_R_SHIFT))
#define IM_COL32_WHITE       IM_COL32(255,255,255,255)
#define IM_COL32_BLACK       IM_COL32(0,0,0,255)
#define IM_COL32_BLACK_TRANS IM_COL32(0,0,0,0)

struct ImColor
{
    ImVec4          Value;

    constexpr ImColor()                                             { }
    constexpr ImColor(float r, float g, float b, float a = 1.0f)    : Value(r, g, b, a) { }
    constexpr ImColor(const ImVec4& col)                            : Value(col) {}
    constexpr ImColor(int r, int g, int b, int a = 255)             : Value((float)r * (1.0f / 255.0f), (float)g * (1.0f / 255.0f), (float)b * (1.0f / 255.0f), (float)a* (1.0f / 255.0f)) {}
    constexpr ImColor(ImU32 rgba)                                   : Value((float)((rgba >> IM_COL32_R_SHIFT) & 0xFF) * (1.0f / 255.0f), (float)((rgba >> IM_COL32_G_SHIFT) & 0xFF) * (1.0f / 255.0f), (float)((rgba >> IM_COL32_B_SHIFT) & 0xFF) * (1.0f / 255.0f), (float)((rgba >> IM_COL32_A_SHIFT) & 0xFF) * (1.0f / 255.0f)) {}
    inline operator ImU32() const                                   { return BezGui::ColorConvertFloat4ToU32(Value); }
    inline operator ImVec4() const                                  { return Value; }

    inline void    SetHSV(float h, float s, float v, float a = 1.0f){ BezGui::ColorConvertHSVtoRGB(h, s, v, Value.x, Value.y, Value.z); Value.w = a; }
    static ImColor HSV(float h, float s, float v, float a = 1.0f)   { float r, g, b; BezGui::ColorConvertHSVtoRGB(h, s, v, r, g, b); return ImColor(r, g, b, a); }
};

enum BezGuiMultiSelectFlags_
{
    BezGuiMultiSelectFlags_None                  = 0,
    BezGuiMultiSelectFlags_SingleSelect          = 1 << 0,
    BezGuiMultiSelectFlags_NoSelectAll           = 1 << 1,
    BezGuiMultiSelectFlags_NoRangeSelect         = 1 << 2,
    BezGuiMultiSelectFlags_NoAutoSelect          = 1 << 3,
    BezGuiMultiSelectFlags_NoAutoClear           = 1 << 4,
    BezGuiMultiSelectFlags_NoAutoClearOnReselect = 1 << 5,
    BezGuiMultiSelectFlags_BoxSelect1d           = 1 << 6,
    BezGuiMultiSelectFlags_BoxSelect2d           = 1 << 7,
    BezGuiMultiSelectFlags_BoxSelectNoScroll     = 1 << 8,
    BezGuiMultiSelectFlags_ClearOnEscape         = 1 << 9,
    BezGuiMultiSelectFlags_ClearOnClickVoid      = 1 << 10,
    BezGuiMultiSelectFlags_ScopeWindow           = 1 << 11,
    BezGuiMultiSelectFlags_ScopeRect             = 1 << 12,
    BezGuiMultiSelectFlags_SelectOnClick         = 1 << 13,
    BezGuiMultiSelectFlags_SelectOnClickRelease  = 1 << 14,

    BezGuiMultiSelectFlags_NavWrapX              = 1 << 16,
};

struct BezGuiMultiSelectIO
{

    ImVector<BezGuiSelectionRequest> Requests;
    BezGuiSelectionUserData      RangeSrcItem;
    BezGuiSelectionUserData      NavIdItem;
    bool                        NavIdSelected;
    bool                        RangeSrcReset;
    int                         ItemsCount;
};

enum BezGuiSelectionRequestType
{
    BezGuiSelectionRequestType_None = 0,
    BezGuiSelectionRequestType_SetAll,
    BezGuiSelectionRequestType_SetRange,
};

struct BezGuiSelectionRequest
{

    BezGuiSelectionRequestType   Type;
    bool                        Selected;
    ImS8                        RangeDirection;
    BezGuiSelectionUserData      RangeFirstItem;
    BezGuiSelectionUserData      RangeLastItem;
};

struct BezGuiSelectionBasicStorage
{

    int             Size;
    bool            PreserveOrder;
    void*           UserData;
    BezGuiID         (*AdapterIndexToStorageId)(BezGuiSelectionBasicStorage* self, int idx);
    int             _SelectionOrder;
    BezGuiStorage    _Storage;

    BEZGUI_API BezGuiSelectionBasicStorage();
    BEZGUI_API void  ApplyRequests(BezGuiMultiSelectIO* ms_io);
    BEZGUI_API bool  Contains(BezGuiID id) const;
    BEZGUI_API void  Clear();
    BEZGUI_API void  Swap(BezGuiSelectionBasicStorage& r);
    BEZGUI_API void  SetItemSelected(BezGuiID id, bool selected);
    BEZGUI_API bool  GetNextSelectedItem(void** opaque_it, BezGuiID* out_id);
    inline BezGuiID  GetStorageIdFromIndex(int idx)              { return AdapterIndexToStorageId(this, idx); }
};

struct BezGuiSelectionExternalStorage
{

    void*           UserData;
    void            (*AdapterSetItemSelected)(BezGuiSelectionExternalStorage* self, int idx, bool selected);

    BEZGUI_API BezGuiSelectionExternalStorage();
    BEZGUI_API void  ApplyRequests(BezGuiMultiSelectIO* ms_io);
};

#ifndef IM_DRAWLIST_TEX_LINES_WIDTH_MAX
#define IM_DRAWLIST_TEX_LINES_WIDTH_MAX     (32)
#endif

#ifndef ImDrawIdx
typedef unsigned short ImDrawIdx;
#endif

#ifndef ImDrawCallback
typedef void (*ImDrawCallback)(const ImDrawList* parent_list, const ImDrawCmd* cmd);
#endif

#define ImDrawCallback_ResetRenderState     (ImDrawCallback)(-8)

struct ImDrawCmd
{
    ImVec4          ClipRect;
    ImTextureID     TextureId;
    unsigned int    VtxOffset;
    unsigned int    IdxOffset;
    unsigned int    ElemCount;
    ImDrawCallback  UserCallback;
    void*           UserCallbackData;
    int             UserCallbackDataSize;
    int             UserCallbackDataOffset;

    ImDrawCmd()     { memset(this, 0, sizeof(*this)); }

    inline ImTextureID GetTexID() const { return TextureId; }
};

#ifndef BEZGUI_OVERRIDE_DRAWVERT_STRUCT_LAYOUT
struct ImDrawVert
{
    ImVec2  pos;
    ImVec2  uv;
    ImU32   col;
};
#else

BEZGUI_OVERRIDE_DRAWVERT_STRUCT_LAYOUT;
#endif

struct ImDrawCmdHeader
{
    ImVec4          ClipRect;
    ImTextureID     TextureId;
    unsigned int    VtxOffset;
};

struct ImDrawChannel
{
    ImVector<ImDrawCmd>         _CmdBuffer;
    ImVector<ImDrawIdx>         _IdxBuffer;
};

struct ImDrawListSplitter
{
    int                         _Current;
    int                         _Count;
    ImVector<ImDrawChannel>     _Channels;

    inline ImDrawListSplitter()  { memset(this, 0, sizeof(*this)); }
    inline ~ImDrawListSplitter() { ClearFreeMemory(); }
    inline void                 Clear() { _Current = 0; _Count = 1; }
    BEZGUI_API void              ClearFreeMemory();
    BEZGUI_API void              Split(ImDrawList* draw_list, int count);
    BEZGUI_API void              Merge(ImDrawList* draw_list);
    BEZGUI_API void              SetCurrentChannel(ImDrawList* draw_list, int channel_idx);
};

enum ImDrawFlags_
{
    ImDrawFlags_None                        = 0,
    ImDrawFlags_Closed                      = 1 << 0,
    ImDrawFlags_RoundCornersTopLeft         = 1 << 4,
    ImDrawFlags_RoundCornersTopRight        = 1 << 5,
    ImDrawFlags_RoundCornersBottomLeft      = 1 << 6,
    ImDrawFlags_RoundCornersBottomRight     = 1 << 7,
    ImDrawFlags_RoundCornersNone            = 1 << 8,
    ImDrawFlags_RoundCornersTop             = ImDrawFlags_RoundCornersTopLeft | ImDrawFlags_RoundCornersTopRight,
    ImDrawFlags_RoundCornersBottom          = ImDrawFlags_RoundCornersBottomLeft | ImDrawFlags_RoundCornersBottomRight,
    ImDrawFlags_RoundCornersLeft            = ImDrawFlags_RoundCornersBottomLeft | ImDrawFlags_RoundCornersTopLeft,
    ImDrawFlags_RoundCornersRight           = ImDrawFlags_RoundCornersBottomRight | ImDrawFlags_RoundCornersTopRight,
    ImDrawFlags_RoundCornersAll             = ImDrawFlags_RoundCornersTopLeft | ImDrawFlags_RoundCornersTopRight | ImDrawFlags_RoundCornersBottomLeft | ImDrawFlags_RoundCornersBottomRight,
    ImDrawFlags_RoundCornersDefault_        = ImDrawFlags_RoundCornersAll,
    ImDrawFlags_RoundCornersMask_           = ImDrawFlags_RoundCornersAll | ImDrawFlags_RoundCornersNone,
};

enum ImDrawListFlags_
{
    ImDrawListFlags_None                    = 0,
    ImDrawListFlags_AntiAliasedLines        = 1 << 0,
    ImDrawListFlags_AntiAliasedLinesUseTex  = 1 << 1,
    ImDrawListFlags_AntiAliasedFill         = 1 << 2,
    ImDrawListFlags_AllowVtxOffset          = 1 << 3,
};

struct ImDrawList
{

    ImVector<ImDrawCmd>     CmdBuffer;
    ImVector<ImDrawIdx>     IdxBuffer;
    ImVector<ImDrawVert>    VtxBuffer;
    ImDrawListFlags         Flags;

    unsigned int            _VtxCurrentIdx;
    ImDrawListSharedData*   _Data;
    ImDrawVert*             _VtxWritePtr;
    ImDrawIdx*              _IdxWritePtr;
    ImVector<ImVec2>        _Path;
    ImDrawCmdHeader         _CmdHeader;
    ImDrawListSplitter      _Splitter;
    ImVector<ImVec4>        _ClipRectStack;
    ImVector<ImTextureID>   _TextureIdStack;
    ImVector<ImU8>          _CallbacksDataBuf;
    float                   _FringeScale;
    const char*             _OwnerName;

    BEZGUI_API ImDrawList(ImDrawListSharedData* shared_data);
    BEZGUI_API ~ImDrawList();

    BEZGUI_API void  PushClipRect(const ImVec2& clip_rect_min, const ImVec2& clip_rect_max, bool intersect_with_current_clip_rect = false);
    BEZGUI_API void  PushClipRectFullScreen();
    BEZGUI_API void  PopClipRect();
    BEZGUI_API void  PushTextureID(ImTextureID texture_id);
    BEZGUI_API void  PopTextureID();
    inline ImVec2   GetClipRectMin() const { const ImVec4& cr = _ClipRectStack.back(); return ImVec2(cr.x, cr.y); }
    inline ImVec2   GetClipRectMax() const { const ImVec4& cr = _ClipRectStack.back(); return ImVec2(cr.z, cr.w); }

    BEZGUI_API void  AddLine(const ImVec2& p1, const ImVec2& p2, ImU32 col, float thickness = 1.0f);
    BEZGUI_API void  AddRect(const ImVec2& p_min, const ImVec2& p_max, ImU32 col, float rounding = 0.0f, ImDrawFlags flags = 0, float thickness = 1.0f);
    BEZGUI_API void  AddRectFilled(const ImVec2& p_min, const ImVec2& p_max, ImU32 col, float rounding = 0.0f, ImDrawFlags flags = 0);
    BEZGUI_API void  AddRectFilledMultiColor(const ImVec2& p_min, const ImVec2& p_max, ImU32 col_upr_left, ImU32 col_upr_right, ImU32 col_bot_right, ImU32 col_bot_left);
    BEZGUI_API void  AddQuad(const ImVec2& p1, const ImVec2& p2, const ImVec2& p3, const ImVec2& p4, ImU32 col, float thickness = 1.0f);
    BEZGUI_API void  AddQuadFilled(const ImVec2& p1, const ImVec2& p2, const ImVec2& p3, const ImVec2& p4, ImU32 col);
    BEZGUI_API void  AddTriangle(const ImVec2& p1, const ImVec2& p2, const ImVec2& p3, ImU32 col, float thickness = 1.0f);
    BEZGUI_API void  AddTriangleFilled(const ImVec2& p1, const ImVec2& p2, const ImVec2& p3, ImU32 col);
    BEZGUI_API void  AddCircle(const ImVec2& center, float radius, ImU32 col, int num_segments = 0, float thickness = 1.0f);
    BEZGUI_API void  AddCircleFilled(const ImVec2& center, float radius, ImU32 col, int num_segments = 0);
    BEZGUI_API void  AddNgon(const ImVec2& center, float radius, ImU32 col, int num_segments, float thickness = 1.0f);
    BEZGUI_API void  AddNgonFilled(const ImVec2& center, float radius, ImU32 col, int num_segments);
    BEZGUI_API void  AddEllipse(const ImVec2& center, const ImVec2& radius, ImU32 col, float rot = 0.0f, int num_segments = 0, float thickness = 1.0f);
    BEZGUI_API void  AddEllipseFilled(const ImVec2& center, const ImVec2& radius, ImU32 col, float rot = 0.0f, int num_segments = 0);
    BEZGUI_API void  AddText(const ImVec2& pos, ImU32 col, const char* text_begin, const char* text_end = NULL);
    BEZGUI_API void  AddText(ImFont* font, float font_size, const ImVec2& pos, ImU32 col, const char* text_begin, const char* text_end = NULL, float wrap_width = 0.0f, const ImVec4* cpu_fine_clip_rect = NULL);
    BEZGUI_API void  AddBezierCubic(const ImVec2& p1, const ImVec2& p2, const ImVec2& p3, const ImVec2& p4, ImU32 col, float thickness, int num_segments = 0);
    BEZGUI_API void  AddBezierQuadratic(const ImVec2& p1, const ImVec2& p2, const ImVec2& p3, ImU32 col, float thickness, int num_segments = 0);

    BEZGUI_API void  AddPolyline(const ImVec2* points, int num_points, ImU32 col, ImDrawFlags flags, float thickness);
    BEZGUI_API void  AddConvexPolyFilled(const ImVec2* points, int num_points, ImU32 col);
    BEZGUI_API void  AddConcavePolyFilled(const ImVec2* points, int num_points, ImU32 col);

    BEZGUI_API void  AddImage(ImTextureID user_texture_id, const ImVec2& p_min, const ImVec2& p_max, const ImVec2& uv_min = ImVec2(0, 0), const ImVec2& uv_max = ImVec2(1, 1), ImU32 col = IM_COL32_WHITE);
    BEZGUI_API void  AddImageQuad(ImTextureID user_texture_id, const ImVec2& p1, const ImVec2& p2, const ImVec2& p3, const ImVec2& p4, const ImVec2& uv1 = ImVec2(0, 0), const ImVec2& uv2 = ImVec2(1, 0), const ImVec2& uv3 = ImVec2(1, 1), const ImVec2& uv4 = ImVec2(0, 1), ImU32 col = IM_COL32_WHITE);
    BEZGUI_API void  AddImageRounded(ImTextureID user_texture_id, const ImVec2& p_min, const ImVec2& p_max, const ImVec2& uv_min, const ImVec2& uv_max, ImU32 col, float rounding, ImDrawFlags flags = 0);

    inline    void  PathClear()                                                 { _Path.Size = 0; }
    inline    void  PathLineTo(const ImVec2& pos)                               { _Path.push_back(pos); }
    inline    void  PathLineToMergeDuplicate(const ImVec2& pos)                 { if (_Path.Size == 0 || memcmp(&_Path.Data[_Path.Size - 1], &pos, 8) != 0) _Path.push_back(pos); }
    inline    void  PathFillConvex(ImU32 col)                                   { AddConvexPolyFilled(_Path.Data, _Path.Size, col); _Path.Size = 0; }
    inline    void  PathFillConcave(ImU32 col)                                  { AddConcavePolyFilled(_Path.Data, _Path.Size, col); _Path.Size = 0; }
    inline    void  PathStroke(ImU32 col, ImDrawFlags flags = 0, float thickness = 1.0f) { AddPolyline(_Path.Data, _Path.Size, col, flags, thickness); _Path.Size = 0; }
    BEZGUI_API void  PathArcTo(const ImVec2& center, float radius, float a_min, float a_max, int num_segments = 0);
    BEZGUI_API void  PathArcToFast(const ImVec2& center, float radius, int a_min_of_12, int a_max_of_12);
    BEZGUI_API void  PathEllipticalArcTo(const ImVec2& center, const ImVec2& radius, float rot, float a_min, float a_max, int num_segments = 0);
    BEZGUI_API void  PathBezierCubicCurveTo(const ImVec2& p2, const ImVec2& p3, const ImVec2& p4, int num_segments = 0);
    BEZGUI_API void  PathBezierQuadraticCurveTo(const ImVec2& p2, const ImVec2& p3, int num_segments = 0);
    BEZGUI_API void  PathRect(const ImVec2& rect_min, const ImVec2& rect_max, float rounding = 0.0f, ImDrawFlags flags = 0);

    BEZGUI_API void  AddCallback(ImDrawCallback callback, void* userdata, size_t userdata_size = 0);

    BEZGUI_API void  AddDrawCmd();
    BEZGUI_API ImDrawList* CloneOutput() const;

    inline void     ChannelsSplit(int count)    { _Splitter.Split(this, count); }
    inline void     ChannelsMerge()             { _Splitter.Merge(this); }
    inline void     ChannelsSetCurrent(int n)   { _Splitter.SetCurrentChannel(this, n); }

    BEZGUI_API void  PrimReserve(int idx_count, int vtx_count);
    BEZGUI_API void  PrimUnreserve(int idx_count, int vtx_count);
    BEZGUI_API void  PrimRect(const ImVec2& a, const ImVec2& b, ImU32 col);
    BEZGUI_API void  PrimRectUV(const ImVec2& a, const ImVec2& b, const ImVec2& uv_a, const ImVec2& uv_b, ImU32 col);
    BEZGUI_API void  PrimQuadUV(const ImVec2& a, const ImVec2& b, const ImVec2& c, const ImVec2& d, const ImVec2& uv_a, const ImVec2& uv_b, const ImVec2& uv_c, const ImVec2& uv_d, ImU32 col);
    inline    void  PrimWriteVtx(const ImVec2& pos, const ImVec2& uv, ImU32 col)    { _VtxWritePtr->pos = pos; _VtxWritePtr->uv = uv; _VtxWritePtr->col = col; _VtxWritePtr++; _VtxCurrentIdx++; }
    inline    void  PrimWriteIdx(ImDrawIdx idx)                                     { *_IdxWritePtr = idx; _IdxWritePtr++; }
    inline    void  PrimVtx(const ImVec2& pos, const ImVec2& uv, ImU32 col)         { PrimWriteIdx((ImDrawIdx)_VtxCurrentIdx); PrimWriteVtx(pos, uv, col); }

    BEZGUI_API void  _ResetForNewFrame();
    BEZGUI_API void  _ClearFreeMemory();
    BEZGUI_API void  _PopUnusedDrawCmd();
    BEZGUI_API void  _TryMergeDrawCmds();
    BEZGUI_API void  _OnChangedClipRect();
    BEZGUI_API void  _OnChangedTextureID();
    BEZGUI_API void  _OnChangedVtxOffset();
    BEZGUI_API void  _SetTextureID(ImTextureID texture_id);
    BEZGUI_API int   _CalcCircleAutoSegmentCount(float radius) const;
    BEZGUI_API void  _PathArcToFastEx(const ImVec2& center, float radius, int a_min_sample, int a_max_sample, int a_step);
    BEZGUI_API void  _PathArcToN(const ImVec2& center, float radius, float a_min, float a_max, int num_segments);
};

struct ImDrawData
{
    bool                Valid;
    int                 CmdListsCount;
    int                 TotalIdxCount;
    int                 TotalVtxCount;
    ImVector<ImDrawList*> CmdLists;
    ImVec2              DisplayPos;
    ImVec2              DisplaySize;
    ImVec2              FramebufferScale;
    BezGuiViewport*      OwnerViewport;

    ImDrawData()    { Clear(); }
    BEZGUI_API void  Clear();
    BEZGUI_API void  AddDrawList(ImDrawList* draw_list);
    BEZGUI_API void  DeIndexAllBuffers();
    BEZGUI_API void  ScaleClipRects(const ImVec2& fb_scale);
};

struct ImFontConfig
{
    void*           FontData;
    int             FontDataSize;
    bool            FontDataOwnedByAtlas;
    bool            MergeMode;
    bool            PixelSnapH;
    int             FontNo;
    int             OversampleH;
    int             OversampleV;
    float           SizePixels;

    ImVec2          GlyphOffset;
    const ImWchar*  GlyphRanges;
    float           GlyphMinAdvanceX;
    float           GlyphMaxAdvanceX;
    float           GlyphExtraAdvanceX;
    unsigned int    FontBuilderFlags;
    float           RasterizerMultiply;
    float           RasterizerDensity;
    ImWchar         EllipsisChar;

    char            Name[40];
    ImFont*         DstFont;

    BEZGUI_API ImFontConfig();
};

struct ImFontGlyph
{
    unsigned int    Colored : 1;
    unsigned int    Visible : 1;
    unsigned int    Codepoint : 30;
    float           AdvanceX;
    float           X0, Y0, X1, Y1;
    float           U0, V0, U1, V1;
};

struct ImFontGlyphRangesBuilder
{
    ImVector<ImU32> UsedChars;

    ImFontGlyphRangesBuilder()              { Clear(); }
    inline void     Clear()                 { int size_in_bytes = (IM_UNICODE_CODEPOINT_MAX + 1) / 8; UsedChars.resize(size_in_bytes / (int)sizeof(ImU32)); memset(UsedChars.Data, 0, (size_t)size_in_bytes); }
    inline bool     GetBit(size_t n) const  { int off = (int)(n >> 5); ImU32 mask = 1u << (n & 31); return (UsedChars[off] & mask) != 0; }
    inline void     SetBit(size_t n)        { int off = (int)(n >> 5); ImU32 mask = 1u << (n & 31); UsedChars[off] |= mask; }
    inline void     AddChar(ImWchar c)      { SetBit(c); }
    BEZGUI_API void  AddText(const char* text, const char* text_end = NULL);
    BEZGUI_API void  AddRanges(const ImWchar* ranges);
    BEZGUI_API void  BuildRanges(ImVector<ImWchar>* out_ranges);
};

struct ImFontAtlasCustomRect
{
    unsigned short  X, Y;

    unsigned short  Width, Height;
    unsigned int    GlyphID : 31;
    unsigned int    GlyphColored : 1;
    float           GlyphAdvanceX;
    ImVec2          GlyphOffset;
    ImFont*         Font;
    ImFontAtlasCustomRect()         { X = Y = 0xFFFF; Width = Height = 0; GlyphID = 0; GlyphColored = 0; GlyphAdvanceX = 0.0f; GlyphOffset = ImVec2(0, 0); Font = NULL; }
    bool IsPacked() const           { return X != 0xFFFF; }
};

enum ImFontAtlasFlags_
{
    ImFontAtlasFlags_None               = 0,
    ImFontAtlasFlags_NoPowerOfTwoHeight = 1 << 0,
    ImFontAtlasFlags_NoMouseCursors     = 1 << 1,
    ImFontAtlasFlags_NoBakedLines       = 1 << 2,
};

struct ImFontAtlas
{
    BEZGUI_API ImFontAtlas();
    BEZGUI_API ~ImFontAtlas();
    BEZGUI_API ImFont*           AddFont(const ImFontConfig* font_cfg);
    BEZGUI_API ImFont*           AddFontDefault(const ImFontConfig* font_cfg = NULL);
    BEZGUI_API ImFont*           AddFontFromFileTTF(const char* filename, float size_pixels, const ImFontConfig* font_cfg = NULL, const ImWchar* glyph_ranges = NULL);
    BEZGUI_API ImFont*           AddFontFromMemoryTTF(void* font_data, int font_data_size, float size_pixels, const ImFontConfig* font_cfg = NULL, const ImWchar* glyph_ranges = NULL);
    BEZGUI_API ImFont*           AddFontFromMemoryCompressedTTF(const void* compressed_font_data, int compressed_font_data_size, float size_pixels, const ImFontConfig* font_cfg = NULL, const ImWchar* glyph_ranges = NULL);
    BEZGUI_API ImFont*           AddFontFromMemoryCompressedBase85TTF(const char* compressed_font_data_base85, float size_pixels, const ImFontConfig* font_cfg = NULL, const ImWchar* glyph_ranges = NULL);
    BEZGUI_API void              ClearInputData();
    BEZGUI_API void              ClearFonts();
    BEZGUI_API void              ClearTexData();
    BEZGUI_API void              Clear();

    BEZGUI_API bool              Build();
    BEZGUI_API void              GetTexDataAsAlpha8(unsigned char** out_pixels, int* out_width, int* out_height, int* out_bytes_per_pixel = NULL);
    BEZGUI_API void              GetTexDataAsRGBA32(unsigned char** out_pixels, int* out_width, int* out_height, int* out_bytes_per_pixel = NULL);
    bool                        IsBuilt() const             { return Fonts.Size > 0 && TexReady; }
    void                        SetTexID(ImTextureID id)    { TexID = id; }

    BEZGUI_API const ImWchar*    GetGlyphRangesDefault();
    BEZGUI_API const ImWchar*    GetGlyphRangesGreek();
    BEZGUI_API const ImWchar*    GetGlyphRangesKorean();
    BEZGUI_API const ImWchar*    GetGlyphRangesJapanese();
    BEZGUI_API const ImWchar*    GetGlyphRangesChineseFull();
    BEZGUI_API const ImWchar*    GetGlyphRangesChineseSimplifiedCommon();
    BEZGUI_API const ImWchar*    GetGlyphRangesCyrillic();
    BEZGUI_API const ImWchar*    GetGlyphRangesThai();
    BEZGUI_API const ImWchar*    GetGlyphRangesVietnamese();

    BEZGUI_API int               AddCustomRectRegular(int width, int height);
    BEZGUI_API int               AddCustomRectFontGlyph(ImFont* font, ImWchar id, int width, int height, float advance_x, const ImVec2& offset = ImVec2(0, 0));
    ImFontAtlasCustomRect*      GetCustomRectByIndex(int index) { IM_ASSERT(index >= 0); return &CustomRects[index]; }

    BEZGUI_API void              CalcCustomRectUV(const ImFontAtlasCustomRect* rect, ImVec2* out_uv_min, ImVec2* out_uv_max) const;

    ImFontAtlasFlags            Flags;
    ImTextureID                 TexID;
    int                         TexDesiredWidth;
    int                         TexGlyphPadding;
    void*                       UserData;

    bool                        Locked;
    bool                        TexReady;
    bool                        TexPixelsUseColors;
    unsigned char*              TexPixelsAlpha8;
    unsigned int*               TexPixelsRGBA32;
    int                         TexWidth;
    int                         TexHeight;
    ImVec2                      TexUvScale;
    ImVec2                      TexUvWhitePixel;
    ImVector<ImFont*>           Fonts;
    ImVector<ImFontAtlasCustomRect> CustomRects;
    ImVector<ImFontConfig>      Sources;
    ImVec4                      TexUvLines[IM_DRAWLIST_TEX_LINES_WIDTH_MAX + 1];

    const ImFontBuilderIO*      FontBuilderIO;
    unsigned int                FontBuilderFlags;

    int                         PackIdMouseCursors;
    int                         PackIdLines;

};

struct ImFont
{

    ImVector<float>             IndexAdvanceX;
    float                       FallbackAdvanceX;
    float                       FontSize;

    ImVector<ImU16>             IndexLookup;
    ImVector<ImFontGlyph>       Glyphs;
    ImFontGlyph*                FallbackGlyph;

    ImFontAtlas*                ContainerAtlas;
    ImFontConfig*               Sources;
    short                       SourcesCount;
    short                       EllipsisCharCount;
    ImWchar                     EllipsisChar;
    ImWchar                     FallbackChar;
    float                       EllipsisWidth;
    float                       EllipsisCharStep;
    float                       Scale;
    float                       Ascent, Descent;
    int                         MetricsTotalSurface;
    bool                        DirtyLookupTables;
    ImU8                        Used8kPagesMap[(IM_UNICODE_CODEPOINT_MAX+1)/8192/8];

    BEZGUI_API ImFont();
    BEZGUI_API ~ImFont();
    BEZGUI_API ImFontGlyph*      FindGlyph(ImWchar c);
    BEZGUI_API ImFontGlyph*      FindGlyphNoFallback(ImWchar c);
    float                       GetCharAdvance(ImWchar c)       { return ((int)c < IndexAdvanceX.Size) ? IndexAdvanceX[(int)c] : FallbackAdvanceX; }
    bool                        IsLoaded() const                { return ContainerAtlas != NULL; }
    const char*                 GetDebugName() const            { return Sources ? Sources->Name : "<unknown>"; }

    BEZGUI_API ImVec2            CalcTextSizeA(float size, float max_width, float wrap_width, const char* text_begin, const char* text_end = NULL, const char** remaining = NULL);
    BEZGUI_API const char*       CalcWordWrapPositionA(float scale, const char* text, const char* text_end, float wrap_width);
    BEZGUI_API void              RenderChar(ImDrawList* draw_list, float size, const ImVec2& pos, ImU32 col, ImWchar c);
    BEZGUI_API void              RenderText(ImDrawList* draw_list, float size, const ImVec2& pos, ImU32 col, const ImVec4& clip_rect, const char* text_begin, const char* text_end, float wrap_width = 0.0f, bool cpu_fine_clip = false);

    BEZGUI_API void              BuildLookupTable();
    BEZGUI_API void              ClearOutputData();
    BEZGUI_API void              GrowIndex(int new_size);
    BEZGUI_API void              AddGlyph(const ImFontConfig* src_cfg, ImWchar c, float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, float advance_x);
    BEZGUI_API void              AddRemapChar(ImWchar dst, ImWchar src, bool overwrite_dst = true);
    BEZGUI_API bool              IsGlyphRangeUnused(unsigned int c_begin, unsigned int c_last);
};

enum BezGuiViewportFlags_
{
    BezGuiViewportFlags_None                     = 0,
    BezGuiViewportFlags_IsPlatformWindow         = 1 << 0,
    BezGuiViewportFlags_IsPlatformMonitor        = 1 << 1,
    BezGuiViewportFlags_OwnedByApp               = 1 << 2,
};

struct BezGuiViewport
{
    BezGuiID             ID;
    BezGuiViewportFlags  Flags;
    ImVec2              Pos;
    ImVec2              Size;
    ImVec2              WorkPos;
    ImVec2              WorkSize;

    void*               PlatformHandle;
    void*               PlatformHandleRaw;

    BezGuiViewport()     { memset(this, 0, sizeof(*this)); }

    ImVec2              GetCenter() const       { return ImVec2(Pos.x + Size.x * 0.5f, Pos.y + Size.y * 0.5f); }
    ImVec2              GetWorkCenter() const   { return ImVec2(WorkPos.x + WorkSize.x * 0.5f, WorkPos.y + WorkSize.y * 0.5f); }
};

struct BezGuiPlatformIO
{
    BEZGUI_API BezGuiPlatformIO();

    const char* (*Platform_GetClipboardTextFn)(BezGuiContext* ctx);
    void        (*Platform_SetClipboardTextFn)(BezGuiContext* ctx, const char* text);
    void*       Platform_ClipboardUserData;

    bool        (*Platform_OpenInShellFn)(BezGuiContext* ctx, const char* path);
    void*       Platform_OpenInShellUserData;

    void        (*Platform_SetImeDataFn)(BezGuiContext* ctx, BezGuiViewport* viewport, BezGuiPlatformImeData* data);
    void*       Platform_ImeUserData;

    ImWchar     Platform_LocaleDecimalPoint;

    void*       Renderer_RenderState;
};

struct BezGuiPlatformImeData
{
    bool    WantVisible;
    ImVec2  InputPos;
    float   InputLineHeight;

    BezGuiPlatformImeData() { memset(this, 0, sizeof(*this)); }
};

#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS
namespace BezGui
{

    BEZGUI_API void      Image(ImTextureID user_texture_id, const ImVec2& image_size, const ImVec2& uv0, const ImVec2& uv1, const ImVec4& tint_col, const ImVec4& border_col);

    static inline void  PushButtonRepeat(bool repeat)                           { PushItemFlag(BezGuiItemFlags_ButtonRepeat, repeat); }
    static inline void  PopButtonRepeat()                                       { PopItemFlag(); }
    static inline void  PushTabStop(bool tab_stop)                              { PushItemFlag(BezGuiItemFlags_NoTabStop, !tab_stop); }
    static inline void  PopTabStop()                                            { PopItemFlag(); }
    BEZGUI_API ImVec2    GetContentRegionMax();
    BEZGUI_API ImVec2    GetWindowContentRegionMin();
    BEZGUI_API ImVec2    GetWindowContentRegionMax();

    static inline bool  BeginChildFrame(BezGuiID id, const ImVec2& size, BezGuiWindowFlags window_flags = 0)  { return BeginChild(id, size, BezGuiChildFlags_FrameStyle, window_flags); }
    static inline void  EndChildFrame()                                                                     { EndChild(); }

    static inline void  ShowStackToolWindow(bool* p_open = NULL)                { ShowIDStackToolWindow(p_open); }
    BEZGUI_API bool      Combo(const char* label, int* current_item, bool (*old_callback)(void* user_data, int idx, const char** out_text), void* user_data, int items_count, int popup_max_height_in_items = -1);
    BEZGUI_API bool      ListBox(const char* label, int* current_item, bool (*old_callback)(void* user_data, int idx, const char** out_text), void* user_data, int items_count, int height_in_items = -1);

    BEZGUI_API void      SetItemAllowOverlap();

    static inline void  PushAllowKeyboardFocus(bool tab_stop)                   { PushItemFlag(BezGuiItemFlags_NoTabStop, !tab_stop); }
    static inline void  PopAllowKeyboardFocus()                                 { PopItemFlag(); }

}

#define IM_OFFSETOF(_TYPE,_MEMBER)  offsetof(_TYPE, _MEMBER)

#endif

#ifdef BEZGUI_DISABLE_METRICS_WINDOW
#error BEZGUI_DISABLE_METRICS_WINDOW was renamed to BEZGUI_DISABLE_DEBUG_TOOLS, please use new name.
#endif

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

#ifdef _MSC_VER
#pragma warning (pop)
#endif

#ifdef BEZGUI_INCLUDE_BEZGUI_USER_H
#ifdef BEZGUI_USER_H_FILENAME
#include BEZGUI_USER_H_FILENAME
#else
#include "bezgui_user.h"
#endif
#endif

#endif
