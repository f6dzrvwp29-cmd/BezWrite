
// ================================================================================
// ==================================================
// ==================================================
// ================================================================================

#pragma once
#ifndef BEZGUI_DISABLE

#ifndef BEZGUI_VERSION
#include "bezgui.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <limits.h>

#if (defined __SSE__ || defined __x86_64__ || defined _M_X64 || (defined(_M_IX86_FP) && (_M_IX86_FP >= 1))) && !defined(BEZGUI_DISABLE_SSE)
#define BEZGUI_ENABLE_SSE
#include <immintrin.h>
#if (defined __AVX__ || defined __SSE4_2__)
#define BEZGUI_ENABLE_SSE4_2
#include <nmmintrin.h>
#endif
#endif

#if defined(BEZGUI_ENABLE_SSE4_2) && !defined(BEZGUI_USE_LEGACY_CRC32_ADLER) && !defined(__EMSCRIPTEN__)
#define BEZGUI_ENABLE_SSE4_2_CRC
#endif

#ifdef _MSC_VER
#pragma warning (push)
#pragma warning (disable: 4251)
#pragma warning (disable: 26812)
#pragma warning (disable: 26495)
#if defined(_MSC_VER) && _MSC_VER >= 1922
#pragma warning (disable: 5054)
#endif
#endif

#if defined(__clang__)
#pragma clang diagnostic push
#if __has_warning("-Wunknown-warning-option")
#pragma clang diagnostic ignored "-Wunknown-warning-option"
#endif
#pragma clang diagnostic ignored "-Wunknown-pragmas"
#pragma clang diagnostic ignored "-Wfloat-equal"
#pragma clang diagnostic ignored "-Wold-style-cast"
#pragma clang diagnostic ignored "-Wzero-as-null-pointer-constant"
#pragma clang diagnostic ignored "-Wdouble-promotion"
#pragma clang diagnostic ignored "-Wimplicit-int-float-conversion"
#pragma clang diagnostic ignored "-Wmissing-noreturn"
#pragma clang diagnostic ignored "-Wdeprecated-enum-enum-conversion"
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#pragma clang diagnostic ignored "-Wnontrivial-memaccess"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpragmas"
#pragma GCC diagnostic ignored "-Wfloat-equal"
#pragma GCC diagnostic ignored "-Wclass-memaccess"
#pragma GCC diagnostic ignored "-Wdeprecated-enum-enum-conversion"
#endif

#if defined(BEZGUI_DEFINE_MATH_OPERATORS) && !defined(BEZGUI_DEFINE_MATH_OPERATORS_IMPLEMENTED)
#error Please '#define BEZGUI_DEFINE_MATH_OPERATORS' _BEFORE_ including bezgui.h!
#endif

#ifdef BEZGUI_DISABLE_FORMAT_STRING_FUNCTIONS
#error Use BEZGUI_DISABLE_DEFAULT_FORMAT_FUNCTIONS
#endif
#ifdef BEZGUI_DISABLE_MATH_FUNCTIONS
#error Use BEZGUI_DISABLE_DEFAULT_MATH_FUNCTIONS
#endif

#ifndef BEZGUI_ENABLE_FREETYPE
#define BEZGUI_ENABLE_STB_TRUETYPE
#endif

struct ImBitVector;
struct ImRect;
struct BezGuiTextIndex;

struct ImDrawDataBuilder;
struct ImDrawListSharedData;

struct BezGuiBoxSelectState;
struct BezGuiColorMod;
struct BezGuiContext;
struct BezGuiContextHook;
struct BezGuiDataTypeInfo;
struct BezGuiDeactivatedItemData;
struct BezGuiErrorRecoveryState;
struct BezGuiGroupData;
struct BezGuiInputTextState;
struct BezGuiInputTextDeactivateData;
struct BezGuiLastItemData;
struct BezGuiLocEntry;
struct BezGuiMenuColumns;
struct BezGuiMultiSelectState;
struct BezGuiMultiSelectTempData;
struct BezGuiNavItemData;
struct BezGuiMetricsConfig;
struct BezGuiNextWindowData;
struct BezGuiNextItemData;
struct BezGuiOldColumnData;
struct BezGuiOldColumns;
struct BezGuiPopupData;
struct BezGuiSettingsHandler;
struct BezGuiStyleMod;
struct BezGuiStyleVarInfo;
struct BezGuiTabBar;
struct BezGuiTabItem;
struct BezGuiTable;
struct BezGuiTableHeaderData;
struct BezGuiTableColumn;
struct BezGuiTableInstanceData;
struct BezGuiTableTempData;
struct BezGuiTableSettings;
struct BezGuiTableColumnsSettings;
struct BezGuiTreeNodeStackData;
struct BezGuiTypingSelectState;
struct BezGuiTypingSelectRequest;
struct BezGuiWindow;
struct BezGuiWindowTempData;
struct BezGuiWindowSettings;

enum BezGuiLocKey : int;
typedef int BezGuiLayoutType;

typedef int BezGuiActivateFlags;
typedef int BezGuiDebugLogFlags;
typedef int BezGuiFocusRequestFlags;
typedef int BezGuiItemStatusFlags;
typedef int BezGuiOldColumnFlags;
typedef int BezGuiLogFlags;
typedef int BezGuiNavRenderCursorFlags;
typedef int BezGuiNavMoveFlags;
typedef int BezGuiNextItemDataFlags;
typedef int BezGuiNextWindowDataFlags;
typedef int BezGuiScrollFlags;
typedef int BezGuiSeparatorFlags;
typedef int BezGuiTextFlags;
typedef int BezGuiTooltipFlags;
typedef int BezGuiTypingSelectFlags;
typedef int BezGuiWindowRefreshFlags;

#ifndef GBezGui
extern BEZGUI_API BezGuiContext* GBezGui;
#endif

#ifndef BEZGUI_DEBUG_PRINTF
#ifndef BEZGUI_DISABLE_DEFAULT_FORMAT_FUNCTIONS
#define BEZGUI_DEBUG_PRINTF(_FMT,...)    printf(_FMT, __VA_ARGS__)
#else
#define BEZGUI_DEBUG_PRINTF(_FMT,...)    ((void)0)
#endif
#endif

#define BEZGUI_DEBUG_LOG_ERROR(...)      do { if (g.DebugLogFlags & BezGuiDebugLogFlags_EventError)       BEZGUI_DEBUG_LOG(__VA_ARGS__); else g.DebugLogSkippedErrors++; } while (0)
#define BEZGUI_DEBUG_LOG_ACTIVEID(...)   do { if (g.DebugLogFlags & BezGuiDebugLogFlags_EventActiveId)    BEZGUI_DEBUG_LOG(__VA_ARGS__); } while (0)
#define BEZGUI_DEBUG_LOG_FOCUS(...)      do { if (g.DebugLogFlags & BezGuiDebugLogFlags_EventFocus)       BEZGUI_DEBUG_LOG(__VA_ARGS__); } while (0)
#define BEZGUI_DEBUG_LOG_POPUP(...)      do { if (g.DebugLogFlags & BezGuiDebugLogFlags_EventPopup)       BEZGUI_DEBUG_LOG(__VA_ARGS__); } while (0)
#define BEZGUI_DEBUG_LOG_NAV(...)        do { if (g.DebugLogFlags & BezGuiDebugLogFlags_EventNav)         BEZGUI_DEBUG_LOG(__VA_ARGS__); } while (0)
#define BEZGUI_DEBUG_LOG_SELECTION(...)  do { if (g.DebugLogFlags & BezGuiDebugLogFlags_EventSelection)   BEZGUI_DEBUG_LOG(__VA_ARGS__); } while (0)
#define BEZGUI_DEBUG_LOG_CLIPPER(...)    do { if (g.DebugLogFlags & BezGuiDebugLogFlags_EventClipper)     BEZGUI_DEBUG_LOG(__VA_ARGS__); } while (0)
#define BEZGUI_DEBUG_LOG_IO(...)         do { if (g.DebugLogFlags & BezGuiDebugLogFlags_EventIO)          BEZGUI_DEBUG_LOG(__VA_ARGS__); } while (0)
#define BEZGUI_DEBUG_LOG_FONT(...)       do { if (g.DebugLogFlags & BezGuiDebugLogFlags_EventFont)        BEZGUI_DEBUG_LOG(__VA_ARGS__); } while (0)
#define BEZGUI_DEBUG_LOG_INPUTROUTING(...) do{if (g.DebugLogFlags & BezGuiDebugLogFlags_EventInputRouting)BEZGUI_DEBUG_LOG(__VA_ARGS__); } while (0)

#define IM_STATIC_ASSERT(_COND)         static_assert(_COND, "")

#ifdef BEZGUI_DEBUG_PARANOID
#define IM_ASSERT_PARANOID(_EXPR)       IM_ASSERT(_EXPR)
#else
#define IM_ASSERT_PARANOID(_EXPR)
#endif

#define IM_PI                           3.14159265358979323846f
#ifdef _WIN32
#define IM_NEWLINE                      "\r\n"
#else
#define IM_NEWLINE                      "\n"
#endif
#ifndef IM_TABSIZE
#define IM_TABSIZE                      (4)
#endif
#define IM_MEMALIGN(_OFF,_ALIGN)        (((_OFF) + ((_ALIGN) - 1)) & ~((_ALIGN) - 1))
#define IM_F32_TO_INT8_UNBOUND(_VAL)    ((int)((_VAL) * 255.0f + ((_VAL)>=0 ? 0.5f : -0.5f)))
#define IM_F32_TO_INT8_SAT(_VAL)        ((int)(ImSaturate(_VAL) * 255.0f + 0.5f))
#define IM_TRUNC(_VAL)                  ((float)(int)(_VAL))
#define IM_ROUND(_VAL)                  ((float)(int)((_VAL) + 0.5f))
#define IM_STRINGIFY_HELPER(_X)         #_X
#define IM_STRINGIFY(_X)                IM_STRINGIFY_HELPER(_X)
#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS
#define IM_FLOOR IM_TRUNC
#endif

#if (defined(__cplusplus) && (__cplusplus >= 202002L)) || (defined(_MSVC_LANG) && (_MSVC_LANG >= 202002L))
#define IM_LIKELY   [[likely]]
#define IM_UNLIKELY [[unlikely]]
#else
#define IM_LIKELY
#define IM_UNLIKELY
#endif

#ifdef _MSC_VER
#define BEZGUI_CDECL __cdecl
#else
#define BEZGUI_CDECL
#endif

#if defined(_MSC_VER) && !defined(__clang__)
#define IM_MSVC_WARNING_SUPPRESS(XXXX)  __pragma(warning(suppress: XXXX))
#else
#define IM_MSVC_WARNING_SUPPRESS(XXXX)
#endif

#ifndef IM_DEBUG_BREAK
#if defined (_MSC_VER)
#define IM_DEBUG_BREAK()    __debugbreak()
#elif defined(__clang__)
#define IM_DEBUG_BREAK()    __builtin_debugtrap()
#elif defined(__GNUC__) && (defined(__i386__) || defined(__x86_64__))
#define IM_DEBUG_BREAK()    __asm__ volatile("int3;nop")
#elif defined(__GNUC__) && defined(__thumb__)
#define IM_DEBUG_BREAK()    __asm__ volatile(".inst 0xde01")
#elif defined(__GNUC__) && defined(__arm__) && !defined(__thumb__)
#define IM_DEBUG_BREAK()    __asm__ volatile(".inst 0xe7f001f0")
#else
#define IM_DEBUG_BREAK()    IM_ASSERT(0)
#endif
#endif

#if defined(_MSC_VER) && !defined(__clang__)
#define IM_PRId64   "I64d"
#define IM_PRIu64   "I64u"
#define IM_PRIX64   "I64X"
#else
#define IM_PRId64   "lld"
#define IM_PRIu64   "llu"
#define IM_PRIX64   "llX"
#endif

BEZGUI_API BezGuiID       ImHashData(const void* data, size_t data_size, BezGuiID seed = 0);
BEZGUI_API BezGuiID       ImHashStr(const char* data, size_t data_size = 0, BezGuiID seed = 0);

#ifndef ImQsort
static inline void      ImQsort(void* base, size_t count, size_t size_of_element, int(BEZGUI_CDECL *compare_func)(void const*, void const*)) { if (count > 1) qsort(base, count, size_of_element, compare_func); }
#endif

BEZGUI_API ImU32         ImAlphaBlendColors(ImU32 col_a, ImU32 col_b);

static inline bool      ImIsPowerOfTwo(int v)               { return v != 0 && (v & (v - 1)) == 0; }
static inline bool      ImIsPowerOfTwo(ImU64 v)             { return v != 0 && (v & (v - 1)) == 0; }
static inline int       ImUpperPowerOfTwo(int v)            { v--; v |= v >> 1; v |= v >> 2; v |= v >> 4; v |= v >> 8; v |= v >> 16; v++; return v; }
static inline unsigned int ImCountSetBits(unsigned int v)   { unsigned int count = 0; while (v > 0) { v = v & (v - 1); count++; } return count; }

#define ImStrlen strlen
#define ImMemchr memchr
BEZGUI_API int           ImStricmp(const char* str1, const char* str2);
BEZGUI_API int           ImStrnicmp(const char* str1, const char* str2, size_t count);
BEZGUI_API void          ImStrncpy(char* dst, const char* src, size_t count);
BEZGUI_API char*         ImStrdup(const char* str);
BEZGUI_API char*         ImStrdupcpy(char* dst, size_t* p_dst_size, const char* str);
BEZGUI_API const char*   ImStrchrRange(const char* str_begin, const char* str_end, char c);
BEZGUI_API const char*   ImStreolRange(const char* str, const char* str_end);
BEZGUI_API const char*   ImStristr(const char* haystack, const char* haystack_end, const char* needle, const char* needle_end);
BEZGUI_API void          ImStrTrimBlanks(char* str);
BEZGUI_API const char*   ImStrSkipBlank(const char* str);
BEZGUI_API int           ImStrlenW(const ImWchar* str);
BEZGUI_API const char*   ImStrbol(const char* buf_mid_line, const char* buf_begin);
IM_MSVC_RUNTIME_CHECKS_OFF
static inline char      ImToUpper(char c)               { return (c >= 'a' && c <= 'z') ? c &= ~32 : c; }
static inline bool      ImCharIsBlankA(char c)          { return c == ' ' || c == '\t'; }
static inline bool      ImCharIsBlankW(unsigned int c)  { return c == ' ' || c == '\t' || c == 0x3000; }
static inline bool      ImCharIsXdigitA(char c)         { return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f'); }
IM_MSVC_RUNTIME_CHECKS_RESTORE

BEZGUI_API int           ImFormatString(char* buf, size_t buf_size, const char* fmt, ...) IM_FMTARGS(3);
BEZGUI_API int           ImFormatStringV(char* buf, size_t buf_size, const char* fmt, va_list args) IM_FMTLIST(3);
BEZGUI_API void          ImFormatStringToTempBuffer(const char** out_buf, const char** out_buf_end, const char* fmt, ...) IM_FMTARGS(3);
BEZGUI_API void          ImFormatStringToTempBufferV(const char** out_buf, const char** out_buf_end, const char* fmt, va_list args) IM_FMTLIST(3);
BEZGUI_API const char*   ImParseFormatFindStart(const char* format);
BEZGUI_API const char*   ImParseFormatFindEnd(const char* format);
BEZGUI_API const char*   ImParseFormatTrimDecorations(const char* format, char* buf, size_t buf_size);
BEZGUI_API void          ImParseFormatSanitizeForPrinting(const char* fmt_in, char* fmt_out, size_t fmt_out_size);
BEZGUI_API const char*   ImParseFormatSanitizeForScanning(const char* fmt_in, char* fmt_out, size_t fmt_out_size);
BEZGUI_API int           ImParseFormatPrecision(const char* format, int default_value);

BEZGUI_API const char*   ImTextCharToUtf8(char out_buf[5], unsigned int c);
BEZGUI_API int           ImTextStrToUtf8(char* out_buf, int out_buf_size, const ImWchar* in_text, const ImWchar* in_text_end);
BEZGUI_API int           ImTextCharFromUtf8(unsigned int* out_char, const char* in_text, const char* in_text_end);
BEZGUI_API int           ImTextStrFromUtf8(ImWchar* out_buf, int out_buf_size, const char* in_text, const char* in_text_end, const char** in_remaining = NULL);
BEZGUI_API int           ImTextCountCharsFromUtf8(const char* in_text, const char* in_text_end);
BEZGUI_API int           ImTextCountUtf8BytesFromChar(const char* in_text, const char* in_text_end);
BEZGUI_API int           ImTextCountUtf8BytesFromStr(const ImWchar* in_text, const ImWchar* in_text_end);
BEZGUI_API const char*   ImTextFindPreviousUtf8Codepoint(const char* in_text_start, const char* in_text_curr);
BEZGUI_API int           ImTextCountLines(const char* in_text, const char* in_text_end);

#ifdef BEZGUI_DISABLE_FILE_FUNCTIONS
#define BEZGUI_DISABLE_DEFAULT_FILE_FUNCTIONS
typedef void* ImFileHandle;
static inline ImFileHandle  ImFileOpen(const char*, const char*)                    { return NULL; }
static inline bool          ImFileClose(ImFileHandle)                               { return false; }
static inline ImU64         ImFileGetSize(ImFileHandle)                             { return (ImU64)-1; }
static inline ImU64         ImFileRead(void*, ImU64, ImU64, ImFileHandle)           { return 0; }
static inline ImU64         ImFileWrite(const void*, ImU64, ImU64, ImFileHandle)    { return 0; }
#endif
#ifndef BEZGUI_DISABLE_DEFAULT_FILE_FUNCTIONS
typedef FILE* ImFileHandle;
BEZGUI_API ImFileHandle      ImFileOpen(const char* filename, const char* mode);
BEZGUI_API bool              ImFileClose(ImFileHandle file);
BEZGUI_API ImU64             ImFileGetSize(ImFileHandle file);
BEZGUI_API ImU64             ImFileRead(void* data, ImU64 size, ImU64 count, ImFileHandle file);
BEZGUI_API ImU64             ImFileWrite(const void* data, ImU64 size, ImU64 count, ImFileHandle file);
#else
#define BEZGUI_DISABLE_TTY_FUNCTIONS
#endif
BEZGUI_API void*             ImFileLoadToMemory(const char* filename, const char* mode, size_t* out_file_size = NULL, int padding_bytes = 0);

IM_MSVC_RUNTIME_CHECKS_OFF

#ifndef BEZGUI_DISABLE_DEFAULT_MATH_FUNCTIONS
#define ImFabs(X)           fabsf(X)
#define ImSqrt(X)           sqrtf(X)
#define ImFmod(X, Y)        fmodf((X), (Y))
#define ImCos(X)            cosf(X)
#define ImSin(X)            sinf(X)
#define ImAcos(X)           acosf(X)
#define ImAtan2(Y, X)       atan2f((Y), (X))
#define ImAtof(STR)         atof(STR)
#define ImCeil(X)           ceilf(X)
static inline float  ImPow(float x, float y)    { return powf(x, y); }
static inline double ImPow(double x, double y)  { return pow(x, y); }
static inline float  ImLog(float x)             { return logf(x); }
static inline double ImLog(double x)            { return log(x); }
static inline int    ImAbs(int x)               { return x < 0 ? -x : x; }
static inline float  ImAbs(float x)             { return fabsf(x); }
static inline double ImAbs(double x)            { return fabs(x); }
static inline float  ImSign(float x)            { return (x < 0.0f) ? -1.0f : (x > 0.0f) ? 1.0f : 0.0f; }
static inline double ImSign(double x)           { return (x < 0.0) ? -1.0 : (x > 0.0) ? 1.0 : 0.0; }
#ifdef BEZGUI_ENABLE_SSE
static inline float  ImRsqrt(float x)           { return _mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(x))); }
#else
static inline float  ImRsqrt(float x)           { return 1.0f / sqrtf(x); }
#endif
static inline double ImRsqrt(double x)          { return 1.0 / sqrt(x); }
#endif

template<typename T> static inline T ImMin(T lhs, T rhs)                        { return lhs < rhs ? lhs : rhs; }
template<typename T> static inline T ImMax(T lhs, T rhs)                        { return lhs >= rhs ? lhs : rhs; }
template<typename T> static inline T ImClamp(T v, T mn, T mx)                   { return (v < mn) ? mn : (v > mx) ? mx : v; }
template<typename T> static inline T ImLerp(T a, T b, float t)                  { return (T)(a + (b - a) * t); }
template<typename T> static inline void ImSwap(T& a, T& b)                      { T tmp = a; a = b; b = tmp; }
template<typename T> static inline T ImAddClampOverflow(T a, T b, T mn, T mx)   { if (b < 0 && (a < mn - b)) return mn; if (b > 0 && (a > mx - b)) return mx; return a + b; }
template<typename T> static inline T ImSubClampOverflow(T a, T b, T mn, T mx)   { if (b > 0 && (a < mn + b)) return mn; if (b < 0 && (a > mx + b)) return mx; return a - b; }

static inline ImVec2 ImMin(const ImVec2& lhs, const ImVec2& rhs)                { return ImVec2(lhs.x < rhs.x ? lhs.x : rhs.x, lhs.y < rhs.y ? lhs.y : rhs.y); }
static inline ImVec2 ImMax(const ImVec2& lhs, const ImVec2& rhs)                { return ImVec2(lhs.x >= rhs.x ? lhs.x : rhs.x, lhs.y >= rhs.y ? lhs.y : rhs.y); }
static inline ImVec2 ImClamp(const ImVec2& v, const ImVec2&mn, const ImVec2&mx) { return ImVec2((v.x < mn.x) ? mn.x : (v.x > mx.x) ? mx.x : v.x, (v.y < mn.y) ? mn.y : (v.y > mx.y) ? mx.y : v.y); }
static inline ImVec2 ImLerp(const ImVec2& a, const ImVec2& b, float t)          { return ImVec2(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t); }
static inline ImVec2 ImLerp(const ImVec2& a, const ImVec2& b, const ImVec2& t)  { return ImVec2(a.x + (b.x - a.x) * t.x, a.y + (b.y - a.y) * t.y); }
static inline ImVec4 ImLerp(const ImVec4& a, const ImVec4& b, float t)          { return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t); }
static inline float  ImSaturate(float f)                                        { return (f < 0.0f) ? 0.0f : (f > 1.0f) ? 1.0f : f; }
static inline float  ImLengthSqr(const ImVec2& lhs)                             { return (lhs.x * lhs.x) + (lhs.y * lhs.y); }
static inline float  ImLengthSqr(const ImVec4& lhs)                             { return (lhs.x * lhs.x) + (lhs.y * lhs.y) + (lhs.z * lhs.z) + (lhs.w * lhs.w); }
static inline float  ImInvLength(const ImVec2& lhs, float fail_value)           { float d = (lhs.x * lhs.x) + (lhs.y * lhs.y); if (d > 0.0f) return ImRsqrt(d); return fail_value; }
static inline float  ImTrunc(float f)                                           { return (float)(int)(f); }
static inline ImVec2 ImTrunc(const ImVec2& v)                                   { return ImVec2((float)(int)(v.x), (float)(int)(v.y)); }
static inline float  ImFloor(float f)                                           { return (float)((f >= 0 || (float)(int)f == f) ? (int)f : (int)f - 1); }
static inline ImVec2 ImFloor(const ImVec2& v)                                   { return ImVec2(ImFloor(v.x), ImFloor(v.y)); }
static inline int    ImModPositive(int a, int b)                                { return (a + b) % b; }
static inline float  ImDot(const ImVec2& a, const ImVec2& b)                    { return a.x * b.x + a.y * b.y; }
static inline ImVec2 ImRotate(const ImVec2& v, float cos_a, float sin_a)        { return ImVec2(v.x * cos_a - v.y * sin_a, v.x * sin_a + v.y * cos_a); }
static inline float  ImLinearSweep(float current, float target, float speed)    { if (current < target) return ImMin(current + speed, target); if (current > target) return ImMax(current - speed, target); return current; }
static inline float  ImLinearRemapClamp(float s0, float s1, float d0, float d1, float x) { return ImSaturate((x - s0) / (s1 - s0)) * (d1 - d0) + d0; }
static inline ImVec2 ImMul(const ImVec2& lhs, const ImVec2& rhs)                { return ImVec2(lhs.x * rhs.x, lhs.y * rhs.y); }
static inline bool   ImIsFloatAboveGuaranteedIntegerPrecision(float f)          { return f <= -16777216 || f >= 16777216; }
static inline float  ImExponentialMovingAverage(float avg, float sample, int n) { avg -= avg / n; avg += sample / n; return avg; }
IM_MSVC_RUNTIME_CHECKS_RESTORE

BEZGUI_API ImVec2     ImBezierCubicCalc(const ImVec2& p1, const ImVec2& p2, const ImVec2& p3, const ImVec2& p4, float t);
BEZGUI_API ImVec2     ImBezierCubicClosestPoint(const ImVec2& p1, const ImVec2& p2, const ImVec2& p3, const ImVec2& p4, const ImVec2& p, int num_segments);
BEZGUI_API ImVec2     ImBezierCubicClosestPointCasteljau(const ImVec2& p1, const ImVec2& p2, const ImVec2& p3, const ImVec2& p4, const ImVec2& p, float tess_tol);
BEZGUI_API ImVec2     ImBezierQuadraticCalc(const ImVec2& p1, const ImVec2& p2, const ImVec2& p3, float t);
BEZGUI_API ImVec2     ImLineClosestPoint(const ImVec2& a, const ImVec2& b, const ImVec2& p);
BEZGUI_API bool       ImTriangleContainsPoint(const ImVec2& a, const ImVec2& b, const ImVec2& c, const ImVec2& p);
BEZGUI_API ImVec2     ImTriangleClosestPoint(const ImVec2& a, const ImVec2& b, const ImVec2& c, const ImVec2& p);
BEZGUI_API void       ImTriangleBarycentricCoords(const ImVec2& a, const ImVec2& b, const ImVec2& c, const ImVec2& p, float& out_u, float& out_v, float& out_w);
inline float         ImTriangleArea(const ImVec2& a, const ImVec2& b, const ImVec2& c)          { return ImFabs((a.x * (b.y - c.y)) + (b.x * (c.y - a.y)) + (c.x * (a.y - b.y))) * 0.5f; }
inline bool          ImTriangleIsClockwise(const ImVec2& a, const ImVec2& b, const ImVec2& c)   { return ((b.x - a.x) * (c.y - b.y)) - ((c.x - b.x) * (b.y - a.y)) > 0.0f; }

IM_MSVC_RUNTIME_CHECKS_OFF
struct ImVec1
{
    float   x;
    constexpr ImVec1()         : x(0.0f) { }
    constexpr ImVec1(float _x) : x(_x) { }
};

struct ImVec2ih
{
    short   x, y;
    constexpr ImVec2ih()                           : x(0), y(0) {}
    constexpr ImVec2ih(short _x, short _y)         : x(_x), y(_y) {}
    constexpr explicit ImVec2ih(const ImVec2& rhs) : x((short)rhs.x), y((short)rhs.y) {}
};

struct BEZGUI_API ImRect
{
    ImVec2      Min;
    ImVec2      Max;

    constexpr ImRect()                                        : Min(0.0f, 0.0f), Max(0.0f, 0.0f)  {}
    constexpr ImRect(const ImVec2& min, const ImVec2& max)    : Min(min), Max(max)                {}
    constexpr ImRect(const ImVec4& v)                         : Min(v.x, v.y), Max(v.z, v.w)      {}
    constexpr ImRect(float x1, float y1, float x2, float y2)  : Min(x1, y1), Max(x2, y2)          {}

    ImVec2      GetCenter() const                   { return ImVec2((Min.x + Max.x) * 0.5f, (Min.y + Max.y) * 0.5f); }
    ImVec2      GetSize() const                     { return ImVec2(Max.x - Min.x, Max.y - Min.y); }
    float       GetWidth() const                    { return Max.x - Min.x; }
    float       GetHeight() const                   { return Max.y - Min.y; }
    float       GetArea() const                     { return (Max.x - Min.x) * (Max.y - Min.y); }
    ImVec2      GetTL() const                       { return Min; }
    ImVec2      GetTR() const                       { return ImVec2(Max.x, Min.y); }
    ImVec2      GetBL() const                       { return ImVec2(Min.x, Max.y); }
    ImVec2      GetBR() const                       { return Max; }
    bool        Contains(const ImVec2& p) const     { return p.x     >= Min.x && p.y     >= Min.y && p.x     <  Max.x && p.y     <  Max.y; }
    bool        Contains(const ImRect& r) const     { return r.Min.x >= Min.x && r.Min.y >= Min.y && r.Max.x <= Max.x && r.Max.y <= Max.y; }
    bool        ContainsWithPad(const ImVec2& p, const ImVec2& pad) const { return p.x >= Min.x - pad.x && p.y >= Min.y - pad.y && p.x < Max.x + pad.x && p.y < Max.y + pad.y; }
    bool        Overlaps(const ImRect& r) const     { return r.Min.y <  Max.y && r.Max.y >  Min.y && r.Min.x <  Max.x && r.Max.x >  Min.x; }
    void        Add(const ImVec2& p)                { if (Min.x > p.x)     Min.x = p.x;     if (Min.y > p.y)     Min.y = p.y;     if (Max.x < p.x)     Max.x = p.x;     if (Max.y < p.y)     Max.y = p.y; }
    void        Add(const ImRect& r)                { if (Min.x > r.Min.x) Min.x = r.Min.x; if (Min.y > r.Min.y) Min.y = r.Min.y; if (Max.x < r.Max.x) Max.x = r.Max.x; if (Max.y < r.Max.y) Max.y = r.Max.y; }
    void        Expand(const float amount)          { Min.x -= amount;   Min.y -= amount;   Max.x += amount;   Max.y += amount; }
    void        Expand(const ImVec2& amount)        { Min.x -= amount.x; Min.y -= amount.y; Max.x += amount.x; Max.y += amount.y; }
    void        Translate(const ImVec2& d)          { Min.x += d.x; Min.y += d.y; Max.x += d.x; Max.y += d.y; }
    void        TranslateX(float dx)                { Min.x += dx; Max.x += dx; }
    void        TranslateY(float dy)                { Min.y += dy; Max.y += dy; }
    void        ClipWith(const ImRect& r)           { Min = ImMax(Min, r.Min); Max = ImMin(Max, r.Max); }
    void        ClipWithFull(const ImRect& r)       { Min = ImClamp(Min, r.Min, r.Max); Max = ImClamp(Max, r.Min, r.Max); }
    void        Floor()                             { Min.x = IM_TRUNC(Min.x); Min.y = IM_TRUNC(Min.y); Max.x = IM_TRUNC(Max.x); Max.y = IM_TRUNC(Max.y); }
    bool        IsInverted() const                  { return Min.x > Max.x || Min.y > Max.y; }
    ImVec4      ToVec4() const                      { return ImVec4(Min.x, Min.y, Max.x, Max.y); }
};

#define         IM_BITARRAY_TESTBIT(_ARRAY, _N)                 ((_ARRAY[(_N) >> 5] & ((ImU32)1 << ((_N) & 31))) != 0)
#define         IM_BITARRAY_CLEARBIT(_ARRAY, _N)                ((_ARRAY[(_N) >> 5] &= ~((ImU32)1 << ((_N) & 31))))
inline size_t   ImBitArrayGetStorageSizeInBytes(int bitcount)   { return (size_t)((bitcount + 31) >> 5) << 2; }
inline void     ImBitArrayClearAllBits(ImU32* arr, int bitcount){ memset(arr, 0, ImBitArrayGetStorageSizeInBytes(bitcount)); }
inline bool     ImBitArrayTestBit(const ImU32* arr, int n)      { ImU32 mask = (ImU32)1 << (n & 31); return (arr[n >> 5] & mask) != 0; }
inline void     ImBitArrayClearBit(ImU32* arr, int n)           { ImU32 mask = (ImU32)1 << (n & 31); arr[n >> 5] &= ~mask; }
inline void     ImBitArraySetBit(ImU32* arr, int n)             { ImU32 mask = (ImU32)1 << (n & 31); arr[n >> 5] |= mask; }
inline void     ImBitArraySetBitRange(ImU32* arr, int n, int n2)
{
    n2--;
    while (n <= n2)
    {
        int a_mod = (n & 31);
        int b_mod = (n2 > (n | 31) ? 31 : (n2 & 31)) + 1;
        ImU32 mask = (ImU32)(((ImU64)1 << b_mod) - 1) & ~(ImU32)(((ImU64)1 << a_mod) - 1);
        arr[n >> 5] |= mask;
        n = (n + 32) & ~31;
    }
}

typedef ImU32* ImBitArrayPtr;

template<int BITCOUNT, int OFFSET = 0>
struct ImBitArray
{
    ImU32           Storage[(BITCOUNT + 31) >> 5];
    ImBitArray()                                { ClearAllBits(); }
    void            ClearAllBits()              { memset(Storage, 0, sizeof(Storage)); }
    void            SetAllBits()                { memset(Storage, 255, sizeof(Storage)); }
    bool            TestBit(int n) const        { n += OFFSET; IM_ASSERT(n >= 0 && n < BITCOUNT); return IM_BITARRAY_TESTBIT(Storage, n); }
    void            SetBit(int n)               { n += OFFSET; IM_ASSERT(n >= 0 && n < BITCOUNT); ImBitArraySetBit(Storage, n); }
    void            ClearBit(int n)             { n += OFFSET; IM_ASSERT(n >= 0 && n < BITCOUNT); ImBitArrayClearBit(Storage, n); }
    void            SetBitRange(int n, int n2)  { n += OFFSET; n2 += OFFSET; IM_ASSERT(n >= 0 && n < BITCOUNT && n2 > n && n2 <= BITCOUNT); ImBitArraySetBitRange(Storage, n, n2); }
    bool            operator[](int n) const     { n += OFFSET; IM_ASSERT(n >= 0 && n < BITCOUNT); return IM_BITARRAY_TESTBIT(Storage, n); }
};

struct BEZGUI_API ImBitVector
{
    ImVector<ImU32> Storage;
    void            Create(int sz)              { Storage.resize((sz + 31) >> 5); memset(Storage.Data, 0, (size_t)Storage.Size * sizeof(Storage.Data[0])); }
    void            Clear()                     { Storage.clear(); }
    bool            TestBit(int n) const        { IM_ASSERT(n < (Storage.Size << 5)); return IM_BITARRAY_TESTBIT(Storage.Data, n); }
    void            SetBit(int n)               { IM_ASSERT(n < (Storage.Size << 5)); ImBitArraySetBit(Storage.Data, n); }
    void            ClearBit(int n)             { IM_ASSERT(n < (Storage.Size << 5)); ImBitArrayClearBit(Storage.Data, n); }
};
IM_MSVC_RUNTIME_CHECKS_RESTORE

template<typename T>
struct ImSpan
{
    T*                  Data;
    T*                  DataEnd;

    inline ImSpan()                                 { Data = DataEnd = NULL; }
    inline ImSpan(T* data, int size)                { Data = data; DataEnd = data + size; }
    inline ImSpan(T* data, T* data_end)             { Data = data; DataEnd = data_end; }

    inline void         set(T* data, int size)      { Data = data; DataEnd = data + size; }
    inline void         set(T* data, T* data_end)   { Data = data; DataEnd = data_end; }
    inline int          size() const                { return (int)(ptrdiff_t)(DataEnd - Data); }
    inline int          size_in_bytes() const       { return (int)(ptrdiff_t)(DataEnd - Data) * (int)sizeof(T); }
    inline T&           operator[](int i)           { T* p = Data + i; IM_ASSERT(p >= Data && p < DataEnd); return *p; }
    inline const T&     operator[](int i) const     { const T* p = Data + i; IM_ASSERT(p >= Data && p < DataEnd); return *p; }

    inline T*           begin()                     { return Data; }
    inline const T*     begin() const               { return Data; }
    inline T*           end()                       { return DataEnd; }
    inline const T*     end() const                 { return DataEnd; }

    inline int  index_from_ptr(const T* it) const   { IM_ASSERT(it >= Data && it < DataEnd); const ptrdiff_t off = it - Data; return (int)off; }
};

template<int CHUNKS>
struct ImSpanAllocator
{
    char*   BasePtr;
    int     CurrOff;
    int     CurrIdx;
    int     Offsets[CHUNKS];
    int     Sizes[CHUNKS];

    ImSpanAllocator()                               { memset(this, 0, sizeof(*this)); }
    inline void  Reserve(int n, size_t sz, int a=4) { IM_ASSERT(n == CurrIdx && n < CHUNKS); CurrOff = IM_MEMALIGN(CurrOff, a); Offsets[n] = CurrOff; Sizes[n] = (int)sz; CurrIdx++; CurrOff += (int)sz; }
    inline int   GetArenaSizeInBytes()              { return CurrOff; }
    inline void  SetArenaBasePtr(void* base_ptr)    { BasePtr = (char*)base_ptr; }
    inline void* GetSpanPtrBegin(int n)             { IM_ASSERT(n >= 0 && n < CHUNKS && CurrIdx == CHUNKS); return (void*)(BasePtr + Offsets[n]); }
    inline void* GetSpanPtrEnd(int n)               { IM_ASSERT(n >= 0 && n < CHUNKS && CurrIdx == CHUNKS); return (void*)(BasePtr + Offsets[n] + Sizes[n]); }
    template<typename T>
    inline void  GetSpan(int n, ImSpan<T>* span)    { span->set((T*)GetSpanPtrBegin(n), (T*)GetSpanPtrEnd(n)); }
};

typedef int ImPoolIdx;
template<typename T>
struct ImPool
{
    ImVector<T>     Buf;
    BezGuiStorage    Map;
    ImPoolIdx       FreeIdx;
    ImPoolIdx       AliveCount;

    ImPool()    { FreeIdx = AliveCount = 0; }
    ~ImPool()   { Clear(); }
    T*          GetByKey(BezGuiID key)               { int idx = Map.GetInt(key, -1); return (idx != -1) ? &Buf[idx] : NULL; }
    T*          GetByIndex(ImPoolIdx n)             { return &Buf[n]; }
    ImPoolIdx   GetIndex(const T* p) const          { IM_ASSERT(p >= Buf.Data && p < Buf.Data + Buf.Size); return (ImPoolIdx)(p - Buf.Data); }
    T*          GetOrAddByKey(BezGuiID key)          { int* p_idx = Map.GetIntRef(key, -1); if (*p_idx != -1) return &Buf[*p_idx]; *p_idx = FreeIdx; return Add(); }
    bool        Contains(const T* p) const          { return (p >= Buf.Data && p < Buf.Data + Buf.Size); }
    void        Clear()                             { for (int n = 0; n < Map.Data.Size; n++) { int idx = Map.Data[n].val_i; if (idx != -1) Buf[idx].~T(); } Map.Clear(); Buf.clear(); FreeIdx = AliveCount = 0; }
    T*          Add()                               { int idx = FreeIdx; if (idx == Buf.Size) { Buf.resize(Buf.Size + 1); FreeIdx++; } else { FreeIdx = *(int*)&Buf[idx]; } IM_PLACEMENT_NEW(&Buf[idx]) T(); AliveCount++; return &Buf[idx]; }
    void        Remove(BezGuiID key, const T* p)     { Remove(key, GetIndex(p)); }
    void        Remove(BezGuiID key, ImPoolIdx idx)  { Buf[idx].~T(); *(int*)&Buf[idx] = FreeIdx; FreeIdx = idx; Map.SetInt(key, -1); AliveCount--; }
    void        Reserve(int capacity)               { Buf.reserve(capacity); Map.Data.reserve(capacity); }

    int         GetAliveCount() const               { return AliveCount; }
    int         GetBufSize() const                  { return Buf.Size; }
    int         GetMapSize() const                  { return Map.Data.Size; }
    T*          TryGetMapData(ImPoolIdx n)          { int idx = Map.Data[n].val_i; if (idx == -1) return NULL; return GetByIndex(idx); }
};

template<typename T>
struct ImChunkStream
{
    ImVector<char>  Buf;

    void    clear()                     { Buf.clear(); }
    bool    empty() const               { return Buf.Size == 0; }
    int     size() const                { return Buf.Size; }
    T*      alloc_chunk(size_t sz)      { size_t HDR_SZ = 4; sz = IM_MEMALIGN(HDR_SZ + sz, 4u); int off = Buf.Size; Buf.resize(off + (int)sz); ((int*)(void*)(Buf.Data + off))[0] = (int)sz; return (T*)(void*)(Buf.Data + off + (int)HDR_SZ); }
    T*      begin()                     { size_t HDR_SZ = 4; if (!Buf.Data) return NULL; return (T*)(void*)(Buf.Data + HDR_SZ); }
    T*      next_chunk(T* p)            { size_t HDR_SZ = 4; IM_ASSERT(p >= begin() && p < end()); p = (T*)(void*)((char*)(void*)p + chunk_size(p)); if (p == (T*)(void*)((char*)end() + HDR_SZ)) return (T*)0; IM_ASSERT(p < end()); return p; }
    int     chunk_size(const T* p)      { return ((const int*)p)[-1]; }
    T*      end()                       { return (T*)(void*)(Buf.Data + Buf.Size); }
    int     offset_from_ptr(const T* p) { IM_ASSERT(p >= begin() && p < end()); const ptrdiff_t off = (const char*)p - Buf.Data; return (int)off; }
    T*      ptr_from_offset(int off)    { IM_ASSERT(off >= 4 && off < Buf.Size); return (T*)(void*)(Buf.Data + off); }
    void    swap(ImChunkStream<T>& rhs) { rhs.Buf.swap(Buf); }
};

struct BezGuiTextIndex
{
    ImVector<int>   LineOffsets;
    int             EndOffset = 0;

    void            clear()                                 { LineOffsets.clear(); EndOffset = 0; }
    int             size()                                  { return LineOffsets.Size; }
    const char*     get_line_begin(const char* base, int n) { return base + LineOffsets[n]; }
    const char*     get_line_end(const char* base, int n)   { return base + (n + 1 < LineOffsets.Size ? (LineOffsets[n + 1] - 1) : EndOffset); }
    void            append(const char* base, int old_size, int new_size);
};

BEZGUI_API BezGuiStoragePair* ImLowerBound(BezGuiStoragePair* in_begin, BezGuiStoragePair* in_end, BezGuiID key);

#define IM_ROUNDUP_TO_EVEN(_V)                                  ((((_V) + 1) / 2) * 2)
#define IM_DRAWLIST_CIRCLE_AUTO_SEGMENT_MIN                     4
#define IM_DRAWLIST_CIRCLE_AUTO_SEGMENT_MAX                     512
#define IM_DRAWLIST_CIRCLE_AUTO_SEGMENT_CALC(_RAD,_MAXERROR)    ImClamp(IM_ROUNDUP_TO_EVEN((int)ImCeil(IM_PI / ImAcos(1 - ImMin((_MAXERROR), (_RAD)) / (_RAD)))), IM_DRAWLIST_CIRCLE_AUTO_SEGMENT_MIN, IM_DRAWLIST_CIRCLE_AUTO_SEGMENT_MAX)

#define IM_DRAWLIST_CIRCLE_AUTO_SEGMENT_CALC_R(_N,_MAXERROR)    ((_MAXERROR) / (1 - ImCos(IM_PI / ImMax((float)(_N), IM_PI))))
#define IM_DRAWLIST_CIRCLE_AUTO_SEGMENT_CALC_ERROR(_N,_RAD)     ((1 - ImCos(IM_PI / ImMax((float)(_N), IM_PI))) / (_RAD))

#ifndef IM_DRAWLIST_ARCFAST_TABLE_SIZE
#define IM_DRAWLIST_ARCFAST_TABLE_SIZE                          48
#endif
#define IM_DRAWLIST_ARCFAST_SAMPLE_MAX                          IM_DRAWLIST_ARCFAST_TABLE_SIZE

struct BEZGUI_API ImDrawListSharedData
{
    ImVec2          TexUvWhitePixel;
    const ImVec4*   TexUvLines;
    ImFont*         Font;
    float           FontSize;
    float           FontScale;
    float           CurveTessellationTol;
    float           CircleSegmentMaxError;
    float           InitialFringeScale;
    ImDrawListFlags InitialFlags;
    ImVec4          ClipRectFullscreen;
    ImVector<ImVec2> TempBuffer;

    ImVec2          ArcFastVtx[IM_DRAWLIST_ARCFAST_TABLE_SIZE];
    float           ArcFastRadiusCutoff;
    ImU8            CircleSegmentCounts[64];

    ImDrawListSharedData();
    void SetCircleTessellationMaxError(float max_error);
};

struct ImDrawDataBuilder
{
    ImVector<ImDrawList*>*  Layers[2];
    ImVector<ImDrawList*>   LayerData1;

    ImDrawDataBuilder()                     { memset(this, 0, sizeof(*this)); }
};

struct BezGuiStyleVarInfo
{
    ImU32           Count : 8;
    BezGuiDataType   DataType : 8;
    ImU32           Offset : 16;
    void* GetVarPtr(void* parent) const { return (void*)((unsigned char*)parent + Offset); }
};

struct BezGuiColorMod
{
    BezGuiCol        Col;
    ImVec4          BackupValue;
};

struct BezGuiStyleMod
{
    BezGuiStyleVar   VarIdx;
    union           { int BackupInt[2]; float BackupFloat[2]; };
    BezGuiStyleMod(BezGuiStyleVar idx, int v)     { VarIdx = idx; BackupInt[0] = v; }
    BezGuiStyleMod(BezGuiStyleVar idx, float v)   { VarIdx = idx; BackupFloat[0] = v; }
    BezGuiStyleMod(BezGuiStyleVar idx, ImVec2 v)  { VarIdx = idx; BackupFloat[0] = v.x; BackupFloat[1] = v.y; }
};

struct BezGuiDataTypeStorage
{
    ImU8        Data[8];
};

struct BezGuiDataTypeInfo
{
    size_t      Size;
    const char* Name;
    const char* PrintFmt;
    const char* ScanFmt;
};

enum BezGuiDataTypePrivate_
{
    BezGuiDataType_Pointer = BezGuiDataType_COUNT,
    BezGuiDataType_ID,
};

enum BezGuiItemFlagsPrivate_
{

    BezGuiItemFlags_Disabled                 = 1 << 10,
    BezGuiItemFlags_ReadOnly                 = 1 << 11,
    BezGuiItemFlags_MixedValue               = 1 << 12,
    BezGuiItemFlags_NoWindowHoverableCheck   = 1 << 13,
    BezGuiItemFlags_AllowOverlap             = 1 << 14,
    BezGuiItemFlags_NoNavDisableMouseHover   = 1 << 15,
    BezGuiItemFlags_NoMarkEdited             = 1 << 16,

    BezGuiItemFlags_Inputable                = 1 << 20,
    BezGuiItemFlags_HasSelectionUserData     = 1 << 21,
    BezGuiItemFlags_IsMultiSelect            = 1 << 22,

    BezGuiItemFlags_Default_                 = BezGuiItemFlags_AutoClosePopups,

};

enum BezGuiItemStatusFlags_
{
    BezGuiItemStatusFlags_None               = 0,
    BezGuiItemStatusFlags_HoveredRect        = 1 << 0,
    BezGuiItemStatusFlags_HasDisplayRect     = 1 << 1,
    BezGuiItemStatusFlags_Edited             = 1 << 2,
    BezGuiItemStatusFlags_ToggledSelection   = 1 << 3,
    BezGuiItemStatusFlags_ToggledOpen        = 1 << 4,
    BezGuiItemStatusFlags_HasDeactivated     = 1 << 5,
    BezGuiItemStatusFlags_Deactivated        = 1 << 6,
    BezGuiItemStatusFlags_HoveredWindow      = 1 << 7,
    BezGuiItemStatusFlags_Visible            = 1 << 8,
    BezGuiItemStatusFlags_HasClipRect        = 1 << 9,
    BezGuiItemStatusFlags_HasShortcut        = 1 << 10,

#ifdef BEZGUI_ENABLE_TEST_ENGINE
    BezGuiItemStatusFlags_Openable           = 1 << 20,
    BezGuiItemStatusFlags_Opened             = 1 << 21,
    BezGuiItemStatusFlags_Checkable          = 1 << 22,
    BezGuiItemStatusFlags_Checked            = 1 << 23,
    BezGuiItemStatusFlags_Inputable          = 1 << 24,
#endif
};

enum BezGuiHoveredFlagsPrivate_
{
    BezGuiHoveredFlags_DelayMask_                    = BezGuiHoveredFlags_DelayNone | BezGuiHoveredFlags_DelayShort | BezGuiHoveredFlags_DelayNormal | BezGuiHoveredFlags_NoSharedDelay,
    BezGuiHoveredFlags_AllowedMaskForIsWindowHovered = BezGuiHoveredFlags_ChildWindows | BezGuiHoveredFlags_RootWindow | BezGuiHoveredFlags_AnyWindow | BezGuiHoveredFlags_NoPopupHierarchy | BezGuiHoveredFlags_AllowWhenBlockedByPopup | BezGuiHoveredFlags_AllowWhenBlockedByActiveItem | BezGuiHoveredFlags_ForTooltip | BezGuiHoveredFlags_Stationary,
    BezGuiHoveredFlags_AllowedMaskForIsItemHovered   = BezGuiHoveredFlags_AllowWhenBlockedByPopup | BezGuiHoveredFlags_AllowWhenBlockedByActiveItem | BezGuiHoveredFlags_AllowWhenOverlapped | BezGuiHoveredFlags_AllowWhenDisabled | BezGuiHoveredFlags_NoNavOverride | BezGuiHoveredFlags_ForTooltip | BezGuiHoveredFlags_Stationary | BezGuiHoveredFlags_DelayMask_,
};

enum BezGuiInputTextFlagsPrivate_
{

    BezGuiInputTextFlags_Multiline           = 1 << 26,
    BezGuiInputTextFlags_MergedItem          = 1 << 27,
    BezGuiInputTextFlags_LocalizeDecimalPoint= 1 << 28,
};

enum BezGuiButtonFlagsPrivate_
{
    BezGuiButtonFlags_PressedOnClick         = 1 << 4,
    BezGuiButtonFlags_PressedOnClickRelease  = 1 << 5,
    BezGuiButtonFlags_PressedOnClickReleaseAnywhere = 1 << 6,
    BezGuiButtonFlags_PressedOnRelease       = 1 << 7,
    BezGuiButtonFlags_PressedOnDoubleClick   = 1 << 8,
    BezGuiButtonFlags_PressedOnDragDropHold  = 1 << 9,

    BezGuiButtonFlags_FlattenChildren        = 1 << 11,
    BezGuiButtonFlags_AllowOverlap           = 1 << 12,

    BezGuiButtonFlags_AlignTextBaseLine      = 1 << 15,
    BezGuiButtonFlags_NoKeyModsAllowed       = 1 << 16,
    BezGuiButtonFlags_NoHoldingActiveId      = 1 << 17,
    BezGuiButtonFlags_NoNavFocus             = 1 << 18,
    BezGuiButtonFlags_NoHoveredOnFocus       = 1 << 19,
    BezGuiButtonFlags_NoSetKeyOwner          = 1 << 20,
    BezGuiButtonFlags_NoTestKeyOwner         = 1 << 21,
    BezGuiButtonFlags_PressedOnMask_         = BezGuiButtonFlags_PressedOnClick | BezGuiButtonFlags_PressedOnClickRelease | BezGuiButtonFlags_PressedOnClickReleaseAnywhere | BezGuiButtonFlags_PressedOnRelease | BezGuiButtonFlags_PressedOnDoubleClick | BezGuiButtonFlags_PressedOnDragDropHold,
    BezGuiButtonFlags_PressedOnDefault_      = BezGuiButtonFlags_PressedOnClickRelease,
};

enum BezGuiComboFlagsPrivate_
{
    BezGuiComboFlags_CustomPreview           = 1 << 20,
};

enum BezGuiSliderFlagsPrivate_
{
    BezGuiSliderFlags_Vertical               = 1 << 20,
    BezGuiSliderFlags_ReadOnly               = 1 << 21,
};

enum BezGuiSelectableFlagsPrivate_
{

    BezGuiSelectableFlags_NoHoldingActiveID      = 1 << 20,
    BezGuiSelectableFlags_SelectOnNav            = 1 << 21,
    BezGuiSelectableFlags_SelectOnClick          = 1 << 22,
    BezGuiSelectableFlags_SelectOnRelease        = 1 << 23,
    BezGuiSelectableFlags_SpanAvailWidth         = 1 << 24,
    BezGuiSelectableFlags_SetNavIdOnHover        = 1 << 25,
    BezGuiSelectableFlags_NoPadWithHalfSpacing   = 1 << 26,
    BezGuiSelectableFlags_NoSetKeyOwner          = 1 << 27,
};

enum BezGuiTreeNodeFlagsPrivate_
{
    BezGuiTreeNodeFlags_ClipLabelForTrailingButton = 1 << 28,
    BezGuiTreeNodeFlags_UpsideDownArrow            = 1 << 29,
    BezGuiTreeNodeFlags_OpenOnMask_                = BezGuiTreeNodeFlags_OpenOnDoubleClick | BezGuiTreeNodeFlags_OpenOnArrow,
};

enum BezGuiSeparatorFlags_
{
    BezGuiSeparatorFlags_None                    = 0,
    BezGuiSeparatorFlags_Horizontal              = 1 << 0,
    BezGuiSeparatorFlags_Vertical                = 1 << 1,
    BezGuiSeparatorFlags_SpanAllColumns          = 1 << 2,
};

enum BezGuiFocusRequestFlags_
{
    BezGuiFocusRequestFlags_None                 = 0,
    BezGuiFocusRequestFlags_RestoreFocusedChild  = 1 << 0,
    BezGuiFocusRequestFlags_UnlessBelowModal     = 1 << 1,
};

enum BezGuiTextFlags_
{
    BezGuiTextFlags_None                         = 0,
    BezGuiTextFlags_NoWidthForLargeClippedText   = 1 << 0,
};

enum BezGuiTooltipFlags_
{
    BezGuiTooltipFlags_None                      = 0,
    BezGuiTooltipFlags_OverridePrevious          = 1 << 1,
};

enum BezGuiLayoutType_
{
    BezGuiLayoutType_Horizontal = 0,
    BezGuiLayoutType_Vertical = 1
};

enum BezGuiLogFlags_
{
    BezGuiLogFlags_None = 0,

    BezGuiLogFlags_OutputTTY         = 1 << 0,
    BezGuiLogFlags_OutputFile        = 1 << 1,
    BezGuiLogFlags_OutputBuffer      = 1 << 2,
    BezGuiLogFlags_OutputClipboard   = 1 << 3,
    BezGuiLogFlags_OutputMask_       = BezGuiLogFlags_OutputTTY | BezGuiLogFlags_OutputFile | BezGuiLogFlags_OutputBuffer | BezGuiLogFlags_OutputClipboard,
};

enum BezGuiAxis
{
    BezGuiAxis_None = -1,
    BezGuiAxis_X = 0,
    BezGuiAxis_Y = 1
};

enum BezGuiPlotType
{
    BezGuiPlotType_Lines,
    BezGuiPlotType_Histogram,
};

struct BEZGUI_API BezGuiComboPreviewData
{
    ImRect          PreviewRect;
    ImVec2          BackupCursorPos;
    ImVec2          BackupCursorMaxPos;
    ImVec2          BackupCursorPosPrevLine;
    float           BackupPrevLineTextBaseOffset;
    BezGuiLayoutType BackupLayout;

    BezGuiComboPreviewData() { memset(this, 0, sizeof(*this)); }
};

struct BEZGUI_API BezGuiGroupData
{
    BezGuiID     WindowID;
    ImVec2      BackupCursorPos;
    ImVec2      BackupCursorMaxPos;
    ImVec2      BackupCursorPosPrevLine;
    ImVec1      BackupIndent;
    ImVec1      BackupGroupOffset;
    ImVec2      BackupCurrLineSize;
    float       BackupCurrLineTextBaseOffset;
    BezGuiID     BackupActiveIdIsAlive;
    bool        BackupDeactivatedIdIsAlive;
    bool        BackupHoveredIdIsAlive;
    bool        BackupIsSameLine;
    bool        EmitItem;
};

struct BEZGUI_API BezGuiMenuColumns
{
    ImU32       TotalWidth;
    ImU32       NextTotalWidth;
    ImU16       Spacing;
    ImU16       OffsetIcon;
    ImU16       OffsetLabel;
    ImU16       OffsetShortcut;
    ImU16       OffsetMark;
    ImU16       Widths[4];

    BezGuiMenuColumns() { memset(this, 0, sizeof(*this)); }
    void        Update(float spacing, bool window_reappearing);
    float       DeclColumns(float w_icon, float w_label, float w_shortcut, float w_mark);
    void        CalcNextTotalWidth(bool update_offsets);
};

struct BEZGUI_API BezGuiInputTextDeactivatedState
{
    BezGuiID            ID;
    ImVector<char>     TextA;

    BezGuiInputTextDeactivatedState()    { memset(this, 0, sizeof(*this)); }
    void    ClearFreeMemory()           { ID = 0; TextA.clear(); }
};

#undef IMSTB_TEXTEDIT_STRING
#undef IMSTB_TEXTEDIT_CHARTYPE
#define IMSTB_TEXTEDIT_STRING             BezGuiInputTextState
#define IMSTB_TEXTEDIT_CHARTYPE           char
#define IMSTB_TEXTEDIT_GETWIDTH_NEWLINE   (-1.0f)
#define IMSTB_TEXTEDIT_UNDOSTATECOUNT     99
#define IMSTB_TEXTEDIT_UNDOCHARCOUNT      999
namespace ImStb { struct STB_TexteditState; }
typedef ImStb::STB_TexteditState ImStbTexteditState;

struct BEZGUI_API BezGuiInputTextState
{
    BezGuiContext*           Ctx;
    ImStbTexteditState*     Stb;
    BezGuiInputTextFlags     Flags;
    BezGuiID                 ID;
    int                     TextLen;
    const char*             TextSrc;
    ImVector<char>          TextA;
    ImVector<char>          TextToRevertTo;
    ImVector<char>          CallbackTextBackup;
    int                     BufCapacity;
    ImVec2                  Scroll;
    float                   CursorAnim;
    bool                    CursorFollow;
    bool                    SelectedAllMouseLock;
    bool                    Edited;
    bool                    WantReloadUserBuf;
    int                     ReloadSelectionStart;
    int                     ReloadSelectionEnd;

    BezGuiInputTextState();
    ~BezGuiInputTextState();
    void        ClearText()                 { TextLen = 0; TextA[0] = 0; CursorClamp(); }
    void        ClearFreeMemory()           { TextA.clear(); TextToRevertTo.clear(); }
    void        OnKeyPressed(int key);
    void        OnCharPressed(unsigned int c);

    void        CursorAnimReset();
    void        CursorClamp();
    bool        HasSelection() const;
    void        ClearSelection();
    int         GetCursorPos() const;
    int         GetSelectionStart() const;
    int         GetSelectionEnd() const;
    void        SelectAll();

    void        ReloadUserBufAndSelectAll();
    void        ReloadUserBufAndKeepSelection();
    void        ReloadUserBufAndMoveToEnd();
};

enum BezGuiWindowRefreshFlags_
{
    BezGuiWindowRefreshFlags_None                = 0,
    BezGuiWindowRefreshFlags_TryToAvoidRefresh   = 1 << 0,
    BezGuiWindowRefreshFlags_RefreshOnHover      = 1 << 1,
    BezGuiWindowRefreshFlags_RefreshOnFocus      = 1 << 2,

};

enum BezGuiNextWindowDataFlags_
{
    BezGuiNextWindowDataFlags_None               = 0,
    BezGuiNextWindowDataFlags_HasPos             = 1 << 0,
    BezGuiNextWindowDataFlags_HasSize            = 1 << 1,
    BezGuiNextWindowDataFlags_HasContentSize     = 1 << 2,
    BezGuiNextWindowDataFlags_HasCollapsed       = 1 << 3,
    BezGuiNextWindowDataFlags_HasSizeConstraint  = 1 << 4,
    BezGuiNextWindowDataFlags_HasFocus           = 1 << 5,
    BezGuiNextWindowDataFlags_HasBgAlpha         = 1 << 6,
    BezGuiNextWindowDataFlags_HasScroll          = 1 << 7,
    BezGuiNextWindowDataFlags_HasWindowFlags     = 1 << 8,
    BezGuiNextWindowDataFlags_HasChildFlags      = 1 << 9,
    BezGuiNextWindowDataFlags_HasRefreshPolicy   = 1 << 10,
};

struct BezGuiNextWindowData
{
    BezGuiNextWindowDataFlags    HasFlags;

    BezGuiCond                   PosCond;
    BezGuiCond                   SizeCond;
    BezGuiCond                   CollapsedCond;
    ImVec2                      PosVal;
    ImVec2                      PosPivotVal;
    ImVec2                      SizeVal;
    ImVec2                      ContentSizeVal;
    ImVec2                      ScrollVal;
    BezGuiWindowFlags            WindowFlags;
    BezGuiChildFlags             ChildFlags;
    bool                        CollapsedVal;
    ImRect                      SizeConstraintRect;
    BezGuiSizeCallback           SizeCallback;
    void*                       SizeCallbackUserData;
    float                       BgAlphaVal;
    ImVec2                      MenuBarOffsetMinVal;
    BezGuiWindowRefreshFlags     RefreshFlagsVal;

    BezGuiNextWindowData()       { memset(this, 0, sizeof(*this)); }
    inline void ClearFlags()    { HasFlags = BezGuiNextWindowDataFlags_None; }
};

enum BezGuiNextItemDataFlags_
{
    BezGuiNextItemDataFlags_None         = 0,
    BezGuiNextItemDataFlags_HasWidth     = 1 << 0,
    BezGuiNextItemDataFlags_HasOpen      = 1 << 1,
    BezGuiNextItemDataFlags_HasShortcut  = 1 << 2,
    BezGuiNextItemDataFlags_HasRefVal    = 1 << 3,
    BezGuiNextItemDataFlags_HasStorageID = 1 << 4,
};

struct BezGuiNextItemData
{
    BezGuiNextItemDataFlags      HasFlags;
    BezGuiItemFlags              ItemFlags;

    BezGuiID                     FocusScopeId;
    BezGuiSelectionUserData      SelectionUserData;
    float                       Width;
    BezGuiKeyChord               Shortcut;
    BezGuiInputFlags             ShortcutFlags;
    bool                        OpenVal;
    ImU8                        OpenCond;
    BezGuiDataTypeStorage        RefVal;
    BezGuiID                     StorageId;

    BezGuiNextItemData()         { memset(this, 0, sizeof(*this)); SelectionUserData = -1; }
    inline void ClearFlags()    { HasFlags = BezGuiNextItemDataFlags_None; ItemFlags = BezGuiItemFlags_None; }
};

struct BezGuiLastItemData
{
    BezGuiID                 ID;
    BezGuiItemFlags          ItemFlags;
    BezGuiItemStatusFlags    StatusFlags;
    ImRect                  Rect;
    ImRect                  NavRect;

    ImRect                  DisplayRect;
    ImRect                  ClipRect;
    BezGuiKeyChord           Shortcut;

    BezGuiLastItemData()     { memset(this, 0, sizeof(*this)); }
};

struct BezGuiTreeNodeStackData
{
    BezGuiID                 ID;
    BezGuiTreeNodeFlags      TreeFlags;
    BezGuiItemFlags          ItemFlags;
    ImRect                  NavRect;
};

struct BEZGUI_API BezGuiErrorRecoveryState
{
    short   SizeOfWindowStack;
    short   SizeOfIDStack;
    short   SizeOfTreeStack;
    short   SizeOfColorStack;
    short   SizeOfStyleVarStack;
    short   SizeOfFontStack;
    short   SizeOfFocusScopeStack;
    short   SizeOfGroupStack;
    short   SizeOfItemFlagsStack;
    short   SizeOfBeginPopupStack;
    short   SizeOfDisabledStack;

    BezGuiErrorRecoveryState() { memset(this, 0, sizeof(*this)); }
};

struct BezGuiWindowStackData
{
    BezGuiWindow*            Window;
    BezGuiLastItemData       ParentLastItemDataBackup;
    BezGuiErrorRecoveryState StackSizesInBegin;
    bool                    DisabledOverrideReenable;
    float                   DisabledOverrideReenableAlphaBackup;
};

struct BezGuiShrinkWidthItem
{
    int         Index;
    float       Width;
    float       InitialWidth;
};

struct BezGuiPtrOrIndex
{
    void*       Ptr;
    int         Index;

    BezGuiPtrOrIndex(void* ptr)  { Ptr = ptr; Index = -1; }
    BezGuiPtrOrIndex(int index)  { Ptr = NULL; Index = index; }
};

struct BezGuiDeactivatedItemData
{
    BezGuiID     ID;
    int         ElapseFrame;
    bool        HasBeenEditedBefore;
    bool        IsAlive;
};

enum BezGuiPopupPositionPolicy
{
    BezGuiPopupPositionPolicy_Default,
    BezGuiPopupPositionPolicy_ComboBox,
    BezGuiPopupPositionPolicy_Tooltip,
};

struct BezGuiPopupData
{
    BezGuiID             PopupId;
    BezGuiWindow*        Window;
    BezGuiWindow*        RestoreNavWindow;
    int                 ParentNavLayer;
    int                 OpenFrameCount;
    BezGuiID             OpenParentId;
    ImVec2              OpenPopupPos;
    ImVec2              OpenMousePos;

    BezGuiPopupData()    { memset(this, 0, sizeof(*this)); ParentNavLayer = OpenFrameCount = -1; }
};

typedef ImBitArray<BezGuiKey_NamedKey_COUNT, -BezGuiKey_NamedKey_BEGIN>    ImBitArrayForNamedKeys;

#define BezGuiKey_LegacyNativeKey_BEGIN  0
#define BezGuiKey_LegacyNativeKey_END    512
#define BezGuiKey_Keyboard_BEGIN         (BezGuiKey_NamedKey_BEGIN)
#define BezGuiKey_Keyboard_END           (BezGuiKey_GamepadStart)
#define BezGuiKey_Gamepad_BEGIN          (BezGuiKey_GamepadStart)
#define BezGuiKey_Gamepad_END            (BezGuiKey_GamepadRStickDown + 1)
#define BezGuiKey_Mouse_BEGIN            (BezGuiKey_MouseLeft)
#define BezGuiKey_Mouse_END              (BezGuiKey_MouseWheelY + 1)
#define BezGuiKey_Aliases_BEGIN          (BezGuiKey_Mouse_BEGIN)
#define BezGuiKey_Aliases_END            (BezGuiKey_Mouse_END)

#define BezGuiKey_NavKeyboardTweakSlow   BezGuiMod_Ctrl
#define BezGuiKey_NavKeyboardTweakFast   BezGuiMod_Shift
#define BezGuiKey_NavGamepadTweakSlow    BezGuiKey_GamepadL1
#define BezGuiKey_NavGamepadTweakFast    BezGuiKey_GamepadR1
#define BezGuiKey_NavGamepadActivate     (g.IO.ConfigNavSwapGamepadButtons ? BezGuiKey_GamepadFaceRight : BezGuiKey_GamepadFaceDown)
#define BezGuiKey_NavGamepadCancel       (g.IO.ConfigNavSwapGamepadButtons ? BezGuiKey_GamepadFaceDown : BezGuiKey_GamepadFaceRight)
#define BezGuiKey_NavGamepadMenu         BezGuiKey_GamepadFaceLeft
#define BezGuiKey_NavGamepadInput        BezGuiKey_GamepadFaceUp

enum BezGuiInputEventType
{
    BezGuiInputEventType_None = 0,
    BezGuiInputEventType_MousePos,
    BezGuiInputEventType_MouseWheel,
    BezGuiInputEventType_MouseButton,
    BezGuiInputEventType_Key,
    BezGuiInputEventType_Text,
    BezGuiInputEventType_Focus,
    BezGuiInputEventType_COUNT
};

enum BezGuiInputSource
{
    BezGuiInputSource_None = 0,
    BezGuiInputSource_Mouse,
    BezGuiInputSource_Keyboard,
    BezGuiInputSource_Gamepad,
    BezGuiInputSource_COUNT
};

struct BezGuiInputEventMousePos      { float PosX, PosY; BezGuiMouseSource MouseSource; };
struct BezGuiInputEventMouseWheel    { float WheelX, WheelY; BezGuiMouseSource MouseSource; };
struct BezGuiInputEventMouseButton   { int Button; bool Down; BezGuiMouseSource MouseSource; };
struct BezGuiInputEventKey           { BezGuiKey Key; bool Down; float AnalogValue; };
struct BezGuiInputEventText          { unsigned int Char; };
struct BezGuiInputEventAppFocused    { bool Focused; };

struct BezGuiInputEvent
{
    BezGuiInputEventType             Type;
    BezGuiInputSource                Source;
    ImU32                           EventId;
    union
    {
        BezGuiInputEventMousePos     MousePos;
        BezGuiInputEventMouseWheel   MouseWheel;
        BezGuiInputEventMouseButton  MouseButton;
        BezGuiInputEventKey          Key;
        BezGuiInputEventText         Text;
        BezGuiInputEventAppFocused   AppFocused;
    };
    bool                            AddedByTestEngine;

    BezGuiInputEvent() { memset(this, 0, sizeof(*this)); }
};

#define BezGuiKeyOwner_Any           ((BezGuiID)0)
#define BezGuiKeyOwner_NoOwner       ((BezGuiID)-1)

typedef ImS16 BezGuiKeyRoutingIndex;

struct BezGuiKeyRoutingData
{
    BezGuiKeyRoutingIndex            NextEntryIndex;
    ImU16                           Mods;
    ImU8                            RoutingCurrScore;
    ImU8                            RoutingNextScore;
    BezGuiID                         RoutingCurr;
    BezGuiID                         RoutingNext;

    BezGuiKeyRoutingData()           { NextEntryIndex = -1; Mods = 0; RoutingCurrScore = RoutingNextScore = 255; RoutingCurr = RoutingNext = BezGuiKeyOwner_NoOwner; }
};

struct BezGuiKeyRoutingTable
{
    BezGuiKeyRoutingIndex            Index[BezGuiKey_NamedKey_COUNT];
    ImVector<BezGuiKeyRoutingData>   Entries;
    ImVector<BezGuiKeyRoutingData>   EntriesNext;

    BezGuiKeyRoutingTable()          { Clear(); }
    void Clear()                    { for (int n = 0; n < IM_ARRAYSIZE(Index); n++) Index[n] = -1; Entries.clear(); EntriesNext.clear(); }
};

struct BezGuiKeyOwnerData
{
    BezGuiID     OwnerCurr;
    BezGuiID     OwnerNext;
    bool        LockThisFrame;
    bool        LockUntilRelease;

    BezGuiKeyOwnerData()             { OwnerCurr = OwnerNext = BezGuiKeyOwner_NoOwner; LockThisFrame = LockUntilRelease = false; }
};

enum BezGuiInputFlagsPrivate_
{

    BezGuiInputFlags_RepeatRateDefault           = 1 << 1,
    BezGuiInputFlags_RepeatRateNavMove           = 1 << 2,
    BezGuiInputFlags_RepeatRateNavTweak          = 1 << 3,

    BezGuiInputFlags_RepeatUntilRelease          = 1 << 4,
    BezGuiInputFlags_RepeatUntilKeyModsChange    = 1 << 5,
    BezGuiInputFlags_RepeatUntilKeyModsChangeFromNone = 1 << 6,
    BezGuiInputFlags_RepeatUntilOtherKeyPress    = 1 << 7,

    BezGuiInputFlags_LockThisFrame               = 1 << 20,
    BezGuiInputFlags_LockUntilRelease            = 1 << 21,

    BezGuiInputFlags_CondHovered                 = 1 << 22,
    BezGuiInputFlags_CondActive                  = 1 << 23,
    BezGuiInputFlags_CondDefault_                = BezGuiInputFlags_CondHovered | BezGuiInputFlags_CondActive,

    BezGuiInputFlags_RepeatRateMask_             = BezGuiInputFlags_RepeatRateDefault | BezGuiInputFlags_RepeatRateNavMove | BezGuiInputFlags_RepeatRateNavTweak,
    BezGuiInputFlags_RepeatUntilMask_            = BezGuiInputFlags_RepeatUntilRelease | BezGuiInputFlags_RepeatUntilKeyModsChange | BezGuiInputFlags_RepeatUntilKeyModsChangeFromNone | BezGuiInputFlags_RepeatUntilOtherKeyPress,
    BezGuiInputFlags_RepeatMask_                 = BezGuiInputFlags_Repeat | BezGuiInputFlags_RepeatRateMask_ | BezGuiInputFlags_RepeatUntilMask_,
    BezGuiInputFlags_CondMask_                   = BezGuiInputFlags_CondHovered | BezGuiInputFlags_CondActive,
    BezGuiInputFlags_RouteTypeMask_              = BezGuiInputFlags_RouteActive | BezGuiInputFlags_RouteFocused | BezGuiInputFlags_RouteGlobal | BezGuiInputFlags_RouteAlways,
    BezGuiInputFlags_RouteOptionsMask_           = BezGuiInputFlags_RouteOverFocused | BezGuiInputFlags_RouteOverActive | BezGuiInputFlags_RouteUnlessBgFocused | BezGuiInputFlags_RouteFromRootWindow,
    BezGuiInputFlags_SupportedByIsKeyPressed     = BezGuiInputFlags_RepeatMask_,
    BezGuiInputFlags_SupportedByIsMouseClicked   = BezGuiInputFlags_Repeat,
    BezGuiInputFlags_SupportedByShortcut         = BezGuiInputFlags_RepeatMask_ | BezGuiInputFlags_RouteTypeMask_ | BezGuiInputFlags_RouteOptionsMask_,
    BezGuiInputFlags_SupportedBySetNextItemShortcut = BezGuiInputFlags_RepeatMask_ | BezGuiInputFlags_RouteTypeMask_ | BezGuiInputFlags_RouteOptionsMask_ | BezGuiInputFlags_Tooltip,
    BezGuiInputFlags_SupportedBySetKeyOwner      = BezGuiInputFlags_LockThisFrame | BezGuiInputFlags_LockUntilRelease,
    BezGuiInputFlags_SupportedBySetItemKeyOwner  = BezGuiInputFlags_SupportedBySetKeyOwner | BezGuiInputFlags_CondMask_,
};

struct BezGuiListClipperRange
{
    int     Min;
    int     Max;
    bool    PosToIndexConvert;
    ImS8    PosToIndexOffsetMin;
    ImS8    PosToIndexOffsetMax;

    static BezGuiListClipperRange    FromIndices(int min, int max)                               { BezGuiListClipperRange r = { min, max, false, 0, 0 }; return r; }
    static BezGuiListClipperRange    FromPositions(float y1, float y2, int off_min, int off_max) { BezGuiListClipperRange r = { (int)y1, (int)y2, true, (ImS8)off_min, (ImS8)off_max }; return r; }
};

struct BezGuiListClipperData
{
    BezGuiListClipper*               ListClipper;
    float                           LossynessOffset;
    int                             StepNo;
    int                             ItemsFrozen;
    ImVector<BezGuiListClipperRange> Ranges;

    BezGuiListClipperData()          { memset(this, 0, sizeof(*this)); }
    void                            Reset(BezGuiListClipper* clipper) { ListClipper = clipper; StepNo = ItemsFrozen = 0; Ranges.resize(0); }
};

enum BezGuiActivateFlags_
{
    BezGuiActivateFlags_None                 = 0,
    BezGuiActivateFlags_PreferInput          = 1 << 0,
    BezGuiActivateFlags_PreferTweak          = 1 << 1,
    BezGuiActivateFlags_TryToPreserveState   = 1 << 2,
    BezGuiActivateFlags_FromTabbing          = 1 << 3,
    BezGuiActivateFlags_FromShortcut         = 1 << 4,
};

enum BezGuiScrollFlags_
{
    BezGuiScrollFlags_None                   = 0,
    BezGuiScrollFlags_KeepVisibleEdgeX       = 1 << 0,
    BezGuiScrollFlags_KeepVisibleEdgeY       = 1 << 1,
    BezGuiScrollFlags_KeepVisibleCenterX     = 1 << 2,
    BezGuiScrollFlags_KeepVisibleCenterY     = 1 << 3,
    BezGuiScrollFlags_AlwaysCenterX          = 1 << 4,
    BezGuiScrollFlags_AlwaysCenterY          = 1 << 5,
    BezGuiScrollFlags_NoScrollParent         = 1 << 6,
    BezGuiScrollFlags_MaskX_                 = BezGuiScrollFlags_KeepVisibleEdgeX | BezGuiScrollFlags_KeepVisibleCenterX | BezGuiScrollFlags_AlwaysCenterX,
    BezGuiScrollFlags_MaskY_                 = BezGuiScrollFlags_KeepVisibleEdgeY | BezGuiScrollFlags_KeepVisibleCenterY | BezGuiScrollFlags_AlwaysCenterY,
};

enum BezGuiNavRenderCursorFlags_
{
    BezGuiNavRenderCursorFlags_None          = 0,
    BezGuiNavRenderCursorFlags_Compact       = 1 << 1,
    BezGuiNavRenderCursorFlags_AlwaysDraw    = 1 << 2,
    BezGuiNavRenderCursorFlags_NoRounding    = 1 << 3,
#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS
    BezGuiNavHighlightFlags_None             = BezGuiNavRenderCursorFlags_None,
    BezGuiNavHighlightFlags_Compact          = BezGuiNavRenderCursorFlags_Compact,
    BezGuiNavHighlightFlags_AlwaysDraw       = BezGuiNavRenderCursorFlags_AlwaysDraw,
    BezGuiNavHighlightFlags_NoRounding       = BezGuiNavRenderCursorFlags_NoRounding,
#endif
};

enum BezGuiNavMoveFlags_
{
    BezGuiNavMoveFlags_None                  = 0,
    BezGuiNavMoveFlags_LoopX                 = 1 << 0,
    BezGuiNavMoveFlags_LoopY                 = 1 << 1,
    BezGuiNavMoveFlags_WrapX                 = 1 << 2,
    BezGuiNavMoveFlags_WrapY                 = 1 << 3,
    BezGuiNavMoveFlags_WrapMask_             = BezGuiNavMoveFlags_LoopX | BezGuiNavMoveFlags_LoopY | BezGuiNavMoveFlags_WrapX | BezGuiNavMoveFlags_WrapY,
    BezGuiNavMoveFlags_AllowCurrentNavId     = 1 << 4,
    BezGuiNavMoveFlags_AlsoScoreVisibleSet   = 1 << 5,
    BezGuiNavMoveFlags_ScrollToEdgeY         = 1 << 6,
    BezGuiNavMoveFlags_Forwarded             = 1 << 7,
    BezGuiNavMoveFlags_DebugNoResult         = 1 << 8,
    BezGuiNavMoveFlags_FocusApi              = 1 << 9,
    BezGuiNavMoveFlags_IsTabbing             = 1 << 10,
    BezGuiNavMoveFlags_IsPageMove            = 1 << 11,
    BezGuiNavMoveFlags_Activate              = 1 << 12,
    BezGuiNavMoveFlags_NoSelect              = 1 << 13,
    BezGuiNavMoveFlags_NoSetNavCursorVisible = 1 << 14,
    BezGuiNavMoveFlags_NoClearActiveId       = 1 << 15,
};

enum BezGuiNavLayer
{
    BezGuiNavLayer_Main  = 0,
    BezGuiNavLayer_Menu  = 1,
    BezGuiNavLayer_COUNT
};

struct BezGuiNavItemData
{
    BezGuiWindow*        Window;
    BezGuiID             ID;
    BezGuiID             FocusScopeId;
    ImRect              RectRel;
    BezGuiItemFlags      ItemFlags;
    float               DistBox;
    float               DistCenter;
    float               DistAxial;
    BezGuiSelectionUserData SelectionUserData;

    BezGuiNavItemData()  { Clear(); }
    void Clear()        { Window = NULL; ID = FocusScopeId = 0; ItemFlags = 0; SelectionUserData = -1; DistBox = DistCenter = DistAxial = FLT_MAX; }
};

struct BezGuiFocusScopeData
{
    BezGuiID             ID;
    BezGuiID             WindowID;
};

enum BezGuiTypingSelectFlags_
{
    BezGuiTypingSelectFlags_None                 = 0,
    BezGuiTypingSelectFlags_AllowBackspace       = 1 << 0,
    BezGuiTypingSelectFlags_AllowSingleCharMode  = 1 << 1,
};

struct BEZGUI_API BezGuiTypingSelectRequest
{
    BezGuiTypingSelectFlags  Flags;
    int                     SearchBufferLen;
    const char*             SearchBuffer;
    bool                    SelectRequest;
    bool                    SingleCharMode;
    ImS8                    SingleCharSize;
};

struct BEZGUI_API BezGuiTypingSelectState
{
    BezGuiTypingSelectRequest Request;
    char            SearchBuffer[64];
    BezGuiID         FocusScope;
    int             LastRequestFrame = 0;
    float           LastRequestTime = 0.0f;
    bool            SingleCharModeLock = false;

    BezGuiTypingSelectState() { memset(this, 0, sizeof(*this)); }
    void            Clear()  { SearchBuffer[0] = 0; SingleCharModeLock = false; }
};

enum BezGuiOldColumnFlags_
{
    BezGuiOldColumnFlags_None                    = 0,
    BezGuiOldColumnFlags_NoBorder                = 1 << 0,
    BezGuiOldColumnFlags_NoResize                = 1 << 1,
    BezGuiOldColumnFlags_NoPreserveWidths        = 1 << 2,
    BezGuiOldColumnFlags_NoForceWithinWindow     = 1 << 3,
    BezGuiOldColumnFlags_GrowParentContentsSize  = 1 << 4,

#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS

#endif
};

struct BezGuiOldColumnData
{
    float               OffsetNorm;
    float               OffsetNormBeforeResize;
    BezGuiOldColumnFlags Flags;
    ImRect              ClipRect;

    BezGuiOldColumnData() { memset(this, 0, sizeof(*this)); }
};

struct BezGuiOldColumns
{
    BezGuiID             ID;
    BezGuiOldColumnFlags Flags;
    bool                IsFirstFrame;
    bool                IsBeingResized;
    int                 Current;
    int                 Count;
    float               OffMinX, OffMaxX;
    float               LineMinY, LineMaxY;
    float               HostCursorPosY;
    float               HostCursorMaxPosX;
    ImRect              HostInitialClipRect;
    ImRect              HostBackupClipRect;
    ImRect              HostBackupParentWorkRect;
    ImVector<BezGuiOldColumnData> Columns;
    ImDrawListSplitter  Splitter;

    BezGuiOldColumns()   { memset(this, 0, sizeof(*this)); }
};

struct BezGuiBoxSelectState
{

    BezGuiID                 ID;
    bool                    IsActive;
    bool                    IsStarting;
    bool                    IsStartedFromVoid;
    bool                    IsStartedSetNavIdOnce;
    bool                    RequestClear;
    BezGuiKeyChord           KeyMods : 16;
    ImVec2                  StartPosRel;
    ImVec2                  EndPosRel;
    ImVec2                  ScrollAccum;
    BezGuiWindow*            Window;

    bool                    UnclipMode;
    ImRect                  UnclipRect;
    ImRect                  BoxSelectRectPrev;
    ImRect                  BoxSelectRectCurr;

    BezGuiBoxSelectState()   { memset(this, 0, sizeof(*this)); }
};

#define BezGuiSelectionUserData_Invalid        ((BezGuiSelectionUserData)-1)

struct BEZGUI_API BezGuiMultiSelectTempData
{
    BezGuiMultiSelectIO      IO;
    BezGuiMultiSelectState*  Storage;
    BezGuiID                 FocusScopeId;
    BezGuiMultiSelectFlags   Flags;
    ImVec2                  ScopeRectMin;
    ImVec2                  BackupCursorMaxPos;
    BezGuiSelectionUserData  LastSubmittedItem;
    BezGuiID                 BoxSelectId;
    BezGuiKeyChord           KeyMods;
    ImS8                    LoopRequestSetAll;
    bool                    IsEndIO;
    bool                    IsFocused;
    bool                    IsKeyboardSetRange;
    bool                    NavIdPassedBy;
    bool                    RangeSrcPassedBy;
    bool                    RangeDstPassedBy;

    BezGuiMultiSelectTempData()  { Clear(); }
    void Clear()            { size_t io_sz = sizeof(IO); ClearIO(); memset((void*)(&IO + 1), 0, sizeof(*this) - io_sz); }
    void ClearIO()          { IO.Requests.resize(0); IO.RangeSrcItem = IO.NavIdItem = BezGuiSelectionUserData_Invalid; IO.NavIdSelected = IO.RangeSrcReset = false; }
};

struct BEZGUI_API BezGuiMultiSelectState
{
    BezGuiWindow*            Window;
    BezGuiID                 ID;
    int                     LastFrameActive;
    int                     LastSelectionSize;
    ImS8                    RangeSelected;
    ImS8                    NavIdSelected;
    BezGuiSelectionUserData  RangeSrcItem;
    BezGuiSelectionUserData  NavIdItem;

    BezGuiMultiSelectState() { Window = NULL; ID = 0; LastFrameActive = LastSelectionSize = 0; RangeSelected = NavIdSelected = -1; RangeSrcItem = NavIdItem = BezGuiSelectionUserData_Invalid; }
};

#ifdef BEZGUI_HAS_DOCK

#endif

struct BezGuiViewportP : public BezGuiViewport
{
    int                 BgFgDrawListsLastFrame[2];
    ImDrawList*         BgFgDrawLists[2];
    ImDrawData          DrawDataP;
    ImDrawDataBuilder   DrawDataBuilder;

    ImVec2              WorkInsetMin;
    ImVec2              WorkInsetMax;
    ImVec2              BuildWorkInsetMin;
    ImVec2              BuildWorkInsetMax;

    BezGuiViewportP()    { BgFgDrawListsLastFrame[0] = BgFgDrawListsLastFrame[1] = -1; BgFgDrawLists[0] = BgFgDrawLists[1] = NULL; }
    ~BezGuiViewportP()   { if (BgFgDrawLists[0]) IM_DELETE(BgFgDrawLists[0]); if (BgFgDrawLists[1]) IM_DELETE(BgFgDrawLists[1]); }

    ImVec2  CalcWorkRectPos(const ImVec2& inset_min) const                           { return ImVec2(Pos.x + inset_min.x, Pos.y + inset_min.y); }
    ImVec2  CalcWorkRectSize(const ImVec2& inset_min, const ImVec2& inset_max) const { return ImVec2(ImMax(0.0f, Size.x - inset_min.x - inset_max.x), ImMax(0.0f, Size.y - inset_min.y - inset_max.y)); }
    void    UpdateWorkRect()            { WorkPos = CalcWorkRectPos(WorkInsetMin); WorkSize = CalcWorkRectSize(WorkInsetMin, WorkInsetMax); }

    ImRect  GetMainRect() const         { return ImRect(Pos.x, Pos.y, Pos.x + Size.x, Pos.y + Size.y); }
    ImRect  GetWorkRect() const         { return ImRect(WorkPos.x, WorkPos.y, WorkPos.x + WorkSize.x, WorkPos.y + WorkSize.y); }
    ImRect  GetBuildWorkRect() const    { ImVec2 pos = CalcWorkRectPos(BuildWorkInsetMin); ImVec2 size = CalcWorkRectSize(BuildWorkInsetMin, BuildWorkInsetMax); return ImRect(pos.x, pos.y, pos.x + size.x, pos.y + size.y); }
};

struct BezGuiWindowSettings
{
    BezGuiID     ID;
    ImVec2ih    Pos;
    ImVec2ih    Size;
    bool        Collapsed;
    bool        IsChild;
    bool        WantApply;
    bool        WantDelete;

    BezGuiWindowSettings()       { memset(this, 0, sizeof(*this)); }
    char* GetName()             { return (char*)(this + 1); }
};

struct BezGuiSettingsHandler
{
    const char* TypeName;
    BezGuiID     TypeHash;
    void        (*ClearAllFn)(BezGuiContext* ctx, BezGuiSettingsHandler* handler);
    void        (*ReadInitFn)(BezGuiContext* ctx, BezGuiSettingsHandler* handler);
    void*       (*ReadOpenFn)(BezGuiContext* ctx, BezGuiSettingsHandler* handler, const char* name);
    void        (*ReadLineFn)(BezGuiContext* ctx, BezGuiSettingsHandler* handler, void* entry, const char* line);
    void        (*ApplyAllFn)(BezGuiContext* ctx, BezGuiSettingsHandler* handler);
    void        (*WriteAllFn)(BezGuiContext* ctx, BezGuiSettingsHandler* handler, BezGuiTextBuffer* out_buf);
    void*       UserData;

    BezGuiSettingsHandler() { memset(this, 0, sizeof(*this)); }
};

enum BezGuiLocKey : int
{
    BezGuiLocKey_VersionStr,
    BezGuiLocKey_TableSizeOne,
    BezGuiLocKey_TableSizeAllFit,
    BezGuiLocKey_TableSizeAllDefault,
    BezGuiLocKey_TableResetOrder,
    BezGuiLocKey_WindowingMainMenuBar,
    BezGuiLocKey_WindowingPopup,
    BezGuiLocKey_WindowingUntitled,
    BezGuiLocKey_OpenLink_s,
    BezGuiLocKey_CopyLink,
    BezGuiLocKey_COUNT
};

struct BezGuiLocEntry
{
    BezGuiLocKey     Key;
    const char*     Text;
};

#ifndef IM_ASSERT_USER_ERROR
#define IM_ASSERT_USER_ERROR(_EXPR,_MSG)    do { if (!(_EXPR) && BezGui::ErrorLog(_MSG)) { IM_ASSERT((_EXPR) && _MSG); } } while (0)
#endif

typedef void (*BezGuiErrorCallback)(BezGuiContext* ctx, void* user_data, const char* msg);

enum BezGuiDebugLogFlags_
{

    BezGuiDebugLogFlags_None                 = 0,
    BezGuiDebugLogFlags_EventError           = 1 << 0,
    BezGuiDebugLogFlags_EventActiveId        = 1 << 1,
    BezGuiDebugLogFlags_EventFocus           = 1 << 2,
    BezGuiDebugLogFlags_EventPopup           = 1 << 3,
    BezGuiDebugLogFlags_EventNav             = 1 << 4,
    BezGuiDebugLogFlags_EventClipper         = 1 << 5,
    BezGuiDebugLogFlags_EventSelection       = 1 << 6,
    BezGuiDebugLogFlags_EventIO              = 1 << 7,
    BezGuiDebugLogFlags_EventFont            = 1 << 8,
    BezGuiDebugLogFlags_EventInputRouting    = 1 << 9,
    BezGuiDebugLogFlags_EventDocking         = 1 << 10,
    BezGuiDebugLogFlags_EventViewport        = 1 << 11,

    BezGuiDebugLogFlags_EventMask_           = BezGuiDebugLogFlags_EventError | BezGuiDebugLogFlags_EventActiveId | BezGuiDebugLogFlags_EventFocus | BezGuiDebugLogFlags_EventPopup | BezGuiDebugLogFlags_EventNav | BezGuiDebugLogFlags_EventClipper | BezGuiDebugLogFlags_EventSelection | BezGuiDebugLogFlags_EventIO | BezGuiDebugLogFlags_EventFont | BezGuiDebugLogFlags_EventInputRouting | BezGuiDebugLogFlags_EventDocking | BezGuiDebugLogFlags_EventViewport,
    BezGuiDebugLogFlags_OutputToTTY          = 1 << 20,
    BezGuiDebugLogFlags_OutputToTestEngine   = 1 << 21,
};

struct BezGuiDebugAllocEntry
{
    int         FrameCount;
    ImS16       AllocCount;
    ImS16       FreeCount;
};

struct BezGuiDebugAllocInfo
{
    int         TotalAllocCount;
    int         TotalFreeCount;
    ImS16       LastEntriesIdx;
    BezGuiDebugAllocEntry LastEntriesBuf[6];

    BezGuiDebugAllocInfo() { memset(this, 0, sizeof(*this)); }
};

struct BezGuiMetricsConfig
{
    bool        ShowDebugLog = false;
    bool        ShowIDStackTool = false;
    bool        ShowWindowsRects = false;
    bool        ShowWindowsBeginOrder = false;
    bool        ShowTablesRects = false;
    bool        ShowDrawCmdMesh = true;
    bool        ShowDrawCmdBoundingBoxes = true;
    bool        ShowTextEncodingViewer = false;
    int         ShowWindowsRectsType = -1;
    int         ShowTablesRectsType = -1;
    int         HighlightMonitorIdx = -1;
    BezGuiID     HighlightViewportID = 0;
};

struct BezGuiStackLevelInfo
{
    BezGuiID                 ID;
    ImS8                    QueryFrameCount;
    bool                    QuerySuccess;
    BezGuiDataType           DataType : 8;
    char                    Desc[57];

    BezGuiStackLevelInfo()   { memset(this, 0, sizeof(*this)); }
};

struct BezGuiIDStackTool
{
    int                     LastActiveFrame;
    int                     StackLevel;
    BezGuiID                 QueryId;
    ImVector<BezGuiStackLevelInfo> Results;
    bool                    CopyToClipboardOnCtrlC;
    float                   CopyToClipboardLastTime;
    BezGuiTextBuffer         ResultPathBuf;

    BezGuiIDStackTool()      { memset(this, 0, sizeof(*this)); CopyToClipboardLastTime = -FLT_MAX; }
};

typedef void (*BezGuiContextHookCallback)(BezGuiContext* ctx, BezGuiContextHook* hook);
enum BezGuiContextHookType { BezGuiContextHookType_NewFramePre, BezGuiContextHookType_NewFramePost, BezGuiContextHookType_EndFramePre, BezGuiContextHookType_EndFramePost, BezGuiContextHookType_RenderPre, BezGuiContextHookType_RenderPost, BezGuiContextHookType_Shutdown, BezGuiContextHookType_PendingRemoval_ };

struct BezGuiContextHook
{
    BezGuiID                     HookId;
    BezGuiContextHookType        Type;
    BezGuiID                     Owner;
    BezGuiContextHookCallback    Callback;
    void*                       UserData;

    BezGuiContextHook()          { memset(this, 0, sizeof(*this)); }
};

struct BezGuiContext
{
    bool                    Initialized;
    bool                    FontAtlasOwnedByContext;
    BezGuiIO                 IO;
    BezGuiPlatformIO         PlatformIO;
    BezGuiStyle              Style;
    ImFont*                 Font;
    float                   FontSize;
    float                   FontBaseSize;
    float                   FontScale;
    float                   CurrentDpiScale;
    ImDrawListSharedData    DrawListSharedData;
    double                  Time;
    int                     FrameCount;
    int                     FrameCountEnded;
    int                     FrameCountRendered;
    BezGuiID                 WithinEndChildID;
    bool                    WithinFrameScope;
    bool                    WithinFrameScopeWithImplicitWindow;
    bool                    GcCompactAll;
    bool                    TestEngineHookItems;
    void*                   TestEngine;
    char                    ContextName[16];

    ImVector<BezGuiInputEvent> InputEventsQueue;
    ImVector<BezGuiInputEvent> InputEventsTrail;
    BezGuiMouseSource        InputEventsNextMouseSource;
    ImU32                   InputEventsNextEventId;

    ImVector<BezGuiWindow*>  Windows;
    ImVector<BezGuiWindow*>  WindowsFocusOrder;
    ImVector<BezGuiWindow*>  WindowsTempSortBuffer;
    ImVector<BezGuiWindowStackData> CurrentWindowStack;
    BezGuiStorage            WindowsById;
    int                     WindowsActiveCount;
    float                   WindowsBorderHoverPadding;
    BezGuiID                 DebugBreakInWindow;
    BezGuiWindow*            CurrentWindow;
    BezGuiWindow*            HoveredWindow;
    BezGuiWindow*            HoveredWindowUnderMovingWindow;
    BezGuiWindow*            HoveredWindowBeforeClear;
    BezGuiWindow*            MovingWindow;
    BezGuiWindow*            WheelingWindow;
    ImVec2                  WheelingWindowRefMousePos;
    int                     WheelingWindowStartFrame;
    int                     WheelingWindowScrolledFrame;
    float                   WheelingWindowReleaseTimer;
    ImVec2                  WheelingWindowWheelRemainder;
    ImVec2                  WheelingAxisAvg;

    BezGuiID                 DebugDrawIdConflicts;
    BezGuiID                 DebugHookIdInfo;
    BezGuiID                 HoveredId;
    BezGuiID                 HoveredIdPreviousFrame;
    int                     HoveredIdPreviousFrameItemCount;
    float                   HoveredIdTimer;
    float                   HoveredIdNotActiveTimer;
    bool                    HoveredIdAllowOverlap;
    bool                    HoveredIdIsDisabled;
    bool                    ItemUnclipByLog;
    BezGuiID                 ActiveId;
    BezGuiID                 ActiveIdIsAlive;
    float                   ActiveIdTimer;
    bool                    ActiveIdIsJustActivated;
    bool                    ActiveIdAllowOverlap;
    bool                    ActiveIdNoClearOnFocusLoss;
    bool                    ActiveIdHasBeenPressedBefore;
    bool                    ActiveIdHasBeenEditedBefore;
    bool                    ActiveIdHasBeenEditedThisFrame;
    bool                    ActiveIdFromShortcut;
    int                     ActiveIdMouseButton : 8;
    ImVec2                  ActiveIdClickOffset;
    BezGuiWindow*            ActiveIdWindow;
    BezGuiInputSource        ActiveIdSource;
    BezGuiID                 ActiveIdPreviousFrame;
    BezGuiDeactivatedItemData DeactivatedItemData;
    BezGuiDataTypeStorage    ActiveIdValueOnActivation;
    BezGuiID                 LastActiveId;
    float                   LastActiveIdTimer;

    double                  LastKeyModsChangeTime;
    double                  LastKeyModsChangeFromNoneTime;
    double                  LastKeyboardKeyPressTime;
    ImBitArrayForNamedKeys  KeysMayBeCharInput;
    BezGuiKeyOwnerData       KeysOwnerData[BezGuiKey_NamedKey_COUNT];
    BezGuiKeyRoutingTable    KeysRoutingTable;
    ImU32                   ActiveIdUsingNavDirMask;
    bool                    ActiveIdUsingAllKeyboardKeys;
    BezGuiKeyChord           DebugBreakInShortcutRouting;

    BezGuiID                 CurrentFocusScopeId;
    BezGuiItemFlags          CurrentItemFlags;
    BezGuiID                 DebugLocateId;
    BezGuiNextItemData       NextItemData;
    BezGuiLastItemData       LastItemData;
    BezGuiNextWindowData     NextWindowData;
    bool                    DebugShowGroupRects;

    BezGuiCol                        DebugFlashStyleColorIdx;
    ImVector<BezGuiColorMod>         ColorStack;
    ImVector<BezGuiStyleMod>         StyleVarStack;
    ImVector<ImFont*>               FontStack;
    ImVector<BezGuiFocusScopeData>   FocusScopeStack;
    ImVector<BezGuiItemFlags>        ItemFlagsStack;
    ImVector<BezGuiGroupData>        GroupStack;
    ImVector<BezGuiPopupData>        OpenPopupStack;
    ImVector<BezGuiPopupData>        BeginPopupStack;
    ImVector<BezGuiTreeNodeStackData>TreeNodeStack;

    ImVector<BezGuiViewportP*> Viewports;

    bool                    NavCursorVisible;
    bool                    NavHighlightItemUnderNav;

    bool                    NavMousePosDirty;
    bool                    NavIdIsAlive;
    BezGuiID                 NavId;
    BezGuiWindow*            NavWindow;
    BezGuiID                 NavFocusScopeId;
    BezGuiNavLayer           NavLayer;
    BezGuiID                 NavActivateId;
    BezGuiID                 NavActivateDownId;
    BezGuiID                 NavActivatePressedId;
    BezGuiActivateFlags      NavActivateFlags;
    ImVector<BezGuiFocusScopeData> NavFocusRoute;
    BezGuiID                 NavHighlightActivatedId;
    float                   NavHighlightActivatedTimer;
    BezGuiID                 NavNextActivateId;
    BezGuiActivateFlags      NavNextActivateFlags;
    BezGuiInputSource        NavInputSource;
    BezGuiSelectionUserData  NavLastValidSelectionUserData;
    ImS8                    NavCursorHideFrames;

    bool                    NavAnyRequest;
    bool                    NavInitRequest;
    bool                    NavInitRequestFromMove;
    BezGuiNavItemData        NavInitResult;
    bool                    NavMoveSubmitted;
    bool                    NavMoveScoringItems;
    bool                    NavMoveForwardToNextFrame;
    BezGuiNavMoveFlags       NavMoveFlags;
    BezGuiScrollFlags        NavMoveScrollFlags;
    BezGuiKeyChord           NavMoveKeyMods;
    BezGuiDir                NavMoveDir;
    BezGuiDir                NavMoveDirForDebug;
    BezGuiDir                NavMoveClipDir;
    ImRect                  NavScoringRect;
    ImRect                  NavScoringNoClipRect;
    int                     NavScoringDebugCount;
    int                     NavTabbingDir;
    int                     NavTabbingCounter;
    BezGuiNavItemData        NavMoveResultLocal;
    BezGuiNavItemData        NavMoveResultLocalVisible;
    BezGuiNavItemData        NavMoveResultOther;
    BezGuiNavItemData        NavTabbingResultFirst;

    BezGuiID                 NavJustMovedFromFocusScopeId;
    BezGuiID                 NavJustMovedToId;
    BezGuiID                 NavJustMovedToFocusScopeId;
    BezGuiKeyChord           NavJustMovedToKeyMods;
    bool                    NavJustMovedToIsTabbing;
    bool                    NavJustMovedToHasSelectionData;

    BezGuiKeyChord           ConfigNavWindowingKeyNext;
    BezGuiKeyChord           ConfigNavWindowingKeyPrev;
    BezGuiWindow*            NavWindowingTarget;
    BezGuiWindow*            NavWindowingTargetAnim;
    BezGuiWindow*            NavWindowingListWindow;
    float                   NavWindowingTimer;
    float                   NavWindowingHighlightAlpha;
    bool                    NavWindowingToggleLayer;
    BezGuiKey                NavWindowingToggleKey;
    ImVec2                  NavWindowingAccumDeltaPos;
    ImVec2                  NavWindowingAccumDeltaSize;

    float                   DimBgRatio;

    bool                    DragDropActive;
    bool                    DragDropWithinSource;
    bool                    DragDropWithinTarget;
    BezGuiDragDropFlags      DragDropSourceFlags;
    int                     DragDropSourceFrameCount;
    int                     DragDropMouseButton;
    BezGuiPayload            DragDropPayload;
    ImRect                  DragDropTargetRect;
    ImRect                  DragDropTargetClipRect;
    BezGuiID                 DragDropTargetId;
    BezGuiDragDropFlags      DragDropAcceptFlags;
    float                   DragDropAcceptIdCurrRectSurface;
    BezGuiID                 DragDropAcceptIdCurr;
    BezGuiID                 DragDropAcceptIdPrev;
    int                     DragDropAcceptFrameCount;
    BezGuiID                 DragDropHoldJustPressedId;
    ImVector<unsigned char> DragDropPayloadBufHeap;
    unsigned char           DragDropPayloadBufLocal[16];

    int                             ClipperTempDataStacked;
    ImVector<BezGuiListClipperData>  ClipperTempData;

    BezGuiTable*                     CurrentTable;
    BezGuiID                         DebugBreakInTable;
    int                             TablesTempDataStacked;
    ImVector<BezGuiTableTempData>    TablesTempData;
    ImPool<BezGuiTable>              Tables;
    ImVector<float>                 TablesLastTimeActive;
    ImVector<ImDrawChannel>         DrawChannelsTempMergeBuffer;

    BezGuiTabBar*                    CurrentTabBar;
    ImPool<BezGuiTabBar>             TabBars;
    ImVector<BezGuiPtrOrIndex>       CurrentTabBarStack;
    ImVector<BezGuiShrinkWidthItem>  ShrinkWidthBuffer;

    BezGuiBoxSelectState             BoxSelectState;
    BezGuiMultiSelectTempData*       CurrentMultiSelect;
    int                             MultiSelectTempDataStacked;
    ImVector<BezGuiMultiSelectTempData> MultiSelectTempData;
    ImPool<BezGuiMultiSelectState>   MultiSelectStorage;

    BezGuiID                 HoverItemDelayId;
    BezGuiID                 HoverItemDelayIdPreviousFrame;
    float                   HoverItemDelayTimer;
    float                   HoverItemDelayClearTimer;
    BezGuiID                 HoverItemUnlockedStationaryId;
    BezGuiID                 HoverWindowUnlockedStationaryId;

    BezGuiMouseCursor        MouseCursor;
    float                   MouseStationaryTimer;
    ImVec2                  MouseLastValidPos;

    BezGuiInputTextState     InputTextState;
    BezGuiInputTextDeactivatedState InputTextDeactivatedState;
    ImFont                  InputTextPasswordFont;
    BezGuiID                 TempInputId;
    BezGuiDataTypeStorage    DataTypeZeroValue;
    int                     BeginMenuDepth;
    int                     BeginComboDepth;
    BezGuiColorEditFlags     ColorEditOptions;
    BezGuiID                 ColorEditCurrentID;
    BezGuiID                 ColorEditSavedID;
    float                   ColorEditSavedHue;
    float                   ColorEditSavedSat;
    ImU32                   ColorEditSavedColor;
    ImVec4                  ColorPickerRef;
    BezGuiComboPreviewData   ComboPreviewData;
    ImRect                  WindowResizeBorderExpectedRect;
    bool                    WindowResizeRelativeMode;
    short                   ScrollbarSeekMode;
    float                   ScrollbarClickDeltaToGrabCenter;
    float                   SliderGrabClickOffset;
    float                   SliderCurrentAccum;
    bool                    SliderCurrentAccumDirty;
    bool                    DragCurrentAccumDirty;
    float                   DragCurrentAccum;
    float                   DragSpeedDefaultRatio;
    float                   DisabledAlphaBackup;
    short                   DisabledStackSize;
    short                   TooltipOverrideCount;
    BezGuiWindow*            TooltipPreviousWindow;
    ImVector<char>          ClipboardHandlerData;
    ImVector<BezGuiID>       MenusIdSubmittedThisFrame;
    BezGuiTypingSelectState  TypingSelectState;

    BezGuiPlatformImeData    PlatformImeData;
    BezGuiPlatformImeData    PlatformImeDataPrev;

    bool                    SettingsLoaded;
    float                   SettingsDirtyTimer;
    BezGuiTextBuffer         SettingsIniData;
    ImVector<BezGuiSettingsHandler>      SettingsHandlers;
    ImChunkStream<BezGuiWindowSettings>  SettingsWindows;
    ImChunkStream<BezGuiTableSettings>   SettingsTables;
    ImVector<BezGuiContextHook>          Hooks;
    BezGuiID                             HookIdNext;

    const char*             LocalizationTable[BezGuiLocKey_COUNT];

    bool                    LogEnabled;
    BezGuiLogFlags           LogFlags;
    BezGuiWindow*            LogWindow;
    ImFileHandle            LogFile;
    BezGuiTextBuffer         LogBuffer;
    const char*             LogNextPrefix;
    const char*             LogNextSuffix;
    float                   LogLinePosY;
    bool                    LogLineFirstItem;
    int                     LogDepthRef;
    int                     LogDepthToExpand;
    int                     LogDepthToExpandDefault;

    BezGuiErrorCallback      ErrorCallback;
    void*                   ErrorCallbackUserData;
    ImVec2                  ErrorTooltipLockedPos;
    bool                    ErrorFirst;
    int                     ErrorCountCurrentFrame;
    BezGuiErrorRecoveryState StackSizesInNewFrame;
    BezGuiErrorRecoveryState*StackSizesInBeginForCurrentWindow;

    int                     DebugDrawIdConflictsCount;
    BezGuiDebugLogFlags      DebugLogFlags;
    BezGuiTextBuffer         DebugLogBuf;
    BezGuiTextIndex          DebugLogIndex;
    int                     DebugLogSkippedErrors;
    BezGuiDebugLogFlags      DebugLogAutoDisableFlags;
    ImU8                    DebugLogAutoDisableFrames;
    ImU8                    DebugLocateFrames;
    bool                    DebugBreakInLocateId;
    BezGuiKeyChord           DebugBreakKeyChord;
    ImS8                    DebugBeginReturnValueCullDepth;
    bool                    DebugItemPickerActive;
    ImU8                    DebugItemPickerMouseButton;
    BezGuiID                 DebugItemPickerBreakId;
    float                   DebugFlashStyleColorTime;
    ImVec4                  DebugFlashStyleColorBackup;
    BezGuiMetricsConfig      DebugMetricsConfig;
    BezGuiIDStackTool        DebugIDStackTool;
    BezGuiDebugAllocInfo     DebugAllocInfo;

    float                   FramerateSecPerFrame[60];
    int                     FramerateSecPerFrameIdx;
    int                     FramerateSecPerFrameCount;
    float                   FramerateSecPerFrameAccum;
    int                     WantCaptureMouseNextFrame;
    int                     WantCaptureKeyboardNextFrame;
    int                     WantTextInputNextFrame;
    ImVector<char>          TempBuffer;
    char                    TempKeychordName[64];

    BezGuiContext(ImFontAtlas* shared_font_atlas);
};

struct BEZGUI_API BezGuiWindowTempData
{

    ImVec2                  CursorPos;
    ImVec2                  CursorPosPrevLine;
    ImVec2                  CursorStartPos;
    ImVec2                  CursorMaxPos;
    ImVec2                  IdealMaxPos;
    ImVec2                  CurrLineSize;
    ImVec2                  PrevLineSize;
    float                   CurrLineTextBaseOffset;
    float                   PrevLineTextBaseOffset;
    bool                    IsSameLine;
    bool                    IsSetPos;
    ImVec1                  Indent;
    ImVec1                  ColumnsOffset;
    ImVec1                  GroupOffset;
    ImVec2                  CursorStartPosLossyness;

    BezGuiNavLayer           NavLayerCurrent;
    short                   NavLayersActiveMask;
    short                   NavLayersActiveMaskNext;
    bool                    NavIsScrollPushableX;
    bool                    NavHideHighlightOneFrame;
    bool                    NavWindowHasScrollY;

    bool                    MenuBarAppending;
    ImVec2                  MenuBarOffset;
    BezGuiMenuColumns        MenuColumns;
    int                     TreeDepth;
    ImU32                   TreeHasStackDataDepthMask;
    ImVector<BezGuiWindow*>  ChildWindows;
    BezGuiStorage*           StateStorage;
    BezGuiOldColumns*        CurrentColumns;
    int                     CurrentTableIdx;
    BezGuiLayoutType         LayoutType;
    BezGuiLayoutType         ParentLayoutType;
    ImU32                   ModalDimBgColor;
    BezGuiItemStatusFlags    WindowItemStatusFlags;
    BezGuiItemStatusFlags    ChildItemStatusFlags;

    float                   ItemWidth;
    float                   TextWrapPos;
    ImVector<float>         ItemWidthStack;
    ImVector<float>         TextWrapPosStack;
};

struct BEZGUI_API BezGuiWindow
{
    BezGuiContext*           Ctx;
    char*                   Name;
    BezGuiID                 ID;
    BezGuiWindowFlags        Flags;
    BezGuiChildFlags         ChildFlags;
    BezGuiViewportP*         Viewport;
    ImVec2                  Pos;
    ImVec2                  Size;
    ImVec2                  SizeFull;
    ImVec2                  ContentSize;
    ImVec2                  ContentSizeIdeal;
    ImVec2                  ContentSizeExplicit;
    ImVec2                  WindowPadding;
    float                   WindowRounding;
    float                   WindowBorderSize;
    float                   TitleBarHeight, MenuBarHeight;
    float                   DecoOuterSizeX1, DecoOuterSizeY1;
    float                   DecoOuterSizeX2, DecoOuterSizeY2;
    float                   DecoInnerSizeX1, DecoInnerSizeY1;
    int                     NameBufLen;
    BezGuiID                 MoveId;
    BezGuiID                 ChildId;
    BezGuiID                 PopupId;
    ImVec2                  Scroll;
    ImVec2                  ScrollMax;
    ImVec2                  ScrollTarget;
    ImVec2                  ScrollTargetCenterRatio;
    ImVec2                  ScrollTargetEdgeSnapDist;
    ImVec2                  ScrollbarSizes;
    bool                    ScrollbarX, ScrollbarY;
    bool                    ScrollbarXStabilizeEnabled;
    ImU8                    ScrollbarXStabilizeToggledHistory;
    bool                    Active;
    bool                    WasActive;
    bool                    WriteAccessed;
    bool                    Collapsed;
    bool                    WantCollapseToggle;
    bool                    SkipItems;
    bool                    SkipRefresh;
    bool                    Appearing;
    bool                    Hidden;
    bool                    IsFallbackWindow;
    bool                    IsExplicitChild;
    bool                    HasCloseButton;
    signed char             ResizeBorderHovered;
    signed char             ResizeBorderHeld;
    short                   BeginCount;
    short                   BeginCountPreviousFrame;
    short                   BeginOrderWithinParent;
    short                   BeginOrderWithinContext;
    short                   FocusOrder;
    ImS8                    AutoFitFramesX, AutoFitFramesY;
    bool                    AutoFitOnlyGrows;
    BezGuiDir                AutoPosLastDirection;
    ImS8                    HiddenFramesCanSkipItems;
    ImS8                    HiddenFramesCannotSkipItems;
    ImS8                    HiddenFramesForRenderOnly;
    ImS8                    DisableInputsFrames;
    BezGuiCond               SetWindowPosAllowFlags : 8;
    BezGuiCond               SetWindowSizeAllowFlags : 8;
    BezGuiCond               SetWindowCollapsedAllowFlags : 8;
    ImVec2                  SetWindowPosVal;
    ImVec2                  SetWindowPosPivot;

    ImVector<BezGuiID>       IDStack;
    BezGuiWindowTempData     DC;

    ImRect                  OuterRectClipped;
    ImRect                  InnerRect;
    ImRect                  InnerClipRect;
    ImRect                  WorkRect;
    ImRect                  ParentWorkRect;
    ImRect                  ClipRect;
    ImRect                  ContentRegionRect;
    ImVec2ih                HitTestHoleSize;
    ImVec2ih                HitTestHoleOffset;

    int                     LastFrameActive;
    float                   LastTimeActive;
    float                   ItemWidthDefault;
    BezGuiStorage            StateStorage;
    ImVector<BezGuiOldColumns> ColumnsStorage;
    float                   FontWindowScale;
    float                   FontWindowScaleParents;
    float                   FontRefSize;
    int                     SettingsOffset;

    ImDrawList*             DrawList;
    ImDrawList              DrawListInst;
    BezGuiWindow*            ParentWindow;
    BezGuiWindow*            ParentWindowInBeginStack;
    BezGuiWindow*            RootWindow;
    BezGuiWindow*            RootWindowPopupTree;
    BezGuiWindow*            RootWindowForTitleBarHighlight;
    BezGuiWindow*            RootWindowForNav;
    BezGuiWindow*            ParentWindowForFocusRoute;

    BezGuiWindow*            NavLastChildNavWindow;
    BezGuiID                 NavLastIds[BezGuiNavLayer_COUNT];
    ImRect                  NavRectRel[BezGuiNavLayer_COUNT];
    ImVec2                  NavPreferredScoringPosRel[BezGuiNavLayer_COUNT];
    BezGuiID                 NavRootFocusScopeId;

    int                     MemoryDrawListIdxCapacity;
    int                     MemoryDrawListVtxCapacity;
    bool                    MemoryCompacted;

public:
    BezGuiWindow(BezGuiContext* context, const char* name);
    ~BezGuiWindow();

    BezGuiID     GetID(const char* str, const char* str_end = NULL);
    BezGuiID     GetID(const void* ptr);
    BezGuiID     GetID(int n);
    BezGuiID     GetIDFromPos(const ImVec2& p_abs);
    BezGuiID     GetIDFromRectangle(const ImRect& r_abs);

    ImRect      Rect() const            { return ImRect(Pos.x, Pos.y, Pos.x + Size.x, Pos.y + Size.y); }
    float       CalcFontSize() const    { BezGuiContext& g = *Ctx; return g.FontBaseSize * FontWindowScale * FontWindowScaleParents; }
    ImRect      TitleBarRect() const    { return ImRect(Pos, ImVec2(Pos.x + SizeFull.x, Pos.y + TitleBarHeight)); }
    ImRect      MenuBarRect() const     { float y1 = Pos.y + TitleBarHeight; return ImRect(Pos.x, y1, Pos.x + SizeFull.x, y1 + MenuBarHeight); }
};

enum BezGuiTabBarFlagsPrivate_
{
    BezGuiTabBarFlags_DockNode                   = 1 << 20,
    BezGuiTabBarFlags_IsFocused                  = 1 << 21,
    BezGuiTabBarFlags_SaveSettings               = 1 << 22,
};

enum BezGuiTabItemFlagsPrivate_
{
    BezGuiTabItemFlags_SectionMask_              = BezGuiTabItemFlags_Leading | BezGuiTabItemFlags_Trailing,
    BezGuiTabItemFlags_NoCloseButton             = 1 << 20,
    BezGuiTabItemFlags_Button                    = 1 << 21,
    BezGuiTabItemFlags_Invisible                 = 1 << 22,

};

struct BezGuiTabItem
{
    BezGuiID             ID;
    BezGuiTabItemFlags   Flags;
    int                 LastFrameVisible;
    int                 LastFrameSelected;
    float               Offset;
    float               Width;
    float               ContentWidth;
    float               RequestedWidth;
    ImS32               NameOffset;
    ImS16               BeginOrder;
    ImS16               IndexDuringLayout;
    bool                WantClose;

    BezGuiTabItem()      { memset(this, 0, sizeof(*this)); LastFrameVisible = LastFrameSelected = -1; RequestedWidth = -1.0f; NameOffset = -1; BeginOrder = IndexDuringLayout = -1; }
};

struct BEZGUI_API BezGuiTabBar
{
    BezGuiWindow*        Window;
    ImVector<BezGuiTabItem> Tabs;
    BezGuiTabBarFlags    Flags;
    BezGuiID             ID;
    BezGuiID             SelectedTabId;
    BezGuiID             NextSelectedTabId;
    BezGuiID             VisibleTabId;
    int                 CurrFrameVisible;
    int                 PrevFrameVisible;
    ImRect              BarRect;
    float               CurrTabsContentsHeight;
    float               PrevTabsContentsHeight;
    float               WidthAllTabs;
    float               WidthAllTabsIdeal;
    float               ScrollingAnim;
    float               ScrollingTarget;
    float               ScrollingTargetDistToVisibility;
    float               ScrollingSpeed;
    float               ScrollingRectMinX;
    float               ScrollingRectMaxX;
    float               SeparatorMinX;
    float               SeparatorMaxX;
    BezGuiID             ReorderRequestTabId;
    ImS16               ReorderRequestOffset;
    ImS8                BeginCount;
    bool                WantLayout;
    bool                VisibleTabWasSubmitted;
    bool                TabsAddedNew;
    ImS16               TabsActiveCount;
    ImS16               LastTabItemIdx;
    float               ItemSpacingY;
    ImVec2              FramePadding;
    ImVec2              BackupCursorPos;
    BezGuiTextBuffer     TabsNames;

    BezGuiTabBar();
};

#define IM_COL32_DISABLE                IM_COL32(0,0,0,1)
#define BEZGUI_TABLE_MAX_COLUMNS         512

typedef ImS16 BezGuiTableColumnIdx;
typedef ImU16 BezGuiTableDrawChannelIdx;

struct BezGuiTableColumn
{
    BezGuiTableColumnFlags   Flags;
    float                   WidthGiven;
    float                   MinX;
    float                   MaxX;
    float                   WidthRequest;
    float                   WidthAuto;
    float                   WidthMax;
    float                   StretchWeight;
    float                   InitStretchWeightOrWidth;
    ImRect                  ClipRect;
    BezGuiID                 UserID;
    float                   WorkMinX;
    float                   WorkMaxX;
    float                   ItemWidth;
    float                   ContentMaxXFrozen;
    float                   ContentMaxXUnfrozen;
    float                   ContentMaxXHeadersUsed;
    float                   ContentMaxXHeadersIdeal;
    ImS16                   NameOffset;
    BezGuiTableColumnIdx     DisplayOrder;
    BezGuiTableColumnIdx     IndexWithinEnabledSet;
    BezGuiTableColumnIdx     PrevEnabledColumn;
    BezGuiTableColumnIdx     NextEnabledColumn;
    BezGuiTableColumnIdx     SortOrder;
    BezGuiTableDrawChannelIdx DrawChannelCurrent;
    BezGuiTableDrawChannelIdx DrawChannelFrozen;
    BezGuiTableDrawChannelIdx DrawChannelUnfrozen;
    bool                    IsEnabled;
    bool                    IsUserEnabled;
    bool                    IsUserEnabledNextFrame;
    bool                    IsVisibleX;
    bool                    IsVisibleY;
    bool                    IsRequestOutput;
    bool                    IsSkipItems;
    bool                    IsPreserveWidthAuto;
    ImS8                    NavLayerCurrent;
    ImU8                    AutoFitQueue;
    ImU8                    CannotSkipItemsQueue;
    ImU8                    SortDirection : 2;
    ImU8                    SortDirectionsAvailCount : 2;
    ImU8                    SortDirectionsAvailMask : 4;
    ImU8                    SortDirectionsAvailList;

    BezGuiTableColumn()
    {
        memset(this, 0, sizeof(*this));
        StretchWeight = WidthRequest = -1.0f;
        NameOffset = -1;
        DisplayOrder = IndexWithinEnabledSet = -1;
        PrevEnabledColumn = NextEnabledColumn = -1;
        SortOrder = -1;
        SortDirection = BezGuiSortDirection_None;
        DrawChannelCurrent = DrawChannelFrozen = DrawChannelUnfrozen = (ImU8)-1;
    }
};

struct BezGuiTableCellData
{
    ImU32                       BgColor;
    BezGuiTableColumnIdx         Column;
};

struct BezGuiTableHeaderData
{
    BezGuiTableColumnIdx         Index;
    ImU32                       TextColor;
    ImU32                       BgColor0;
    ImU32                       BgColor1;
};

struct BezGuiTableInstanceData
{
    BezGuiID                     TableInstanceID;
    float                       LastOuterHeight;
    float                       LastTopHeadersRowHeight;
    float                       LastFrozenHeight;
    int                         HoveredRowLast;
    int                         HoveredRowNext;

    BezGuiTableInstanceData()    { TableInstanceID = 0; LastOuterHeight = LastTopHeadersRowHeight = LastFrozenHeight = 0.0f; HoveredRowLast = HoveredRowNext = -1; }
};

struct BEZGUI_API BezGuiTable
{
    BezGuiID                     ID;
    BezGuiTableFlags             Flags;
    void*                       RawData;
    BezGuiTableTempData*         TempData;
    ImSpan<BezGuiTableColumn>    Columns;
    ImSpan<BezGuiTableColumnIdx> DisplayOrderToIndex;
    ImSpan<BezGuiTableCellData>  RowCellData;
    ImBitArrayPtr               EnabledMaskByDisplayOrder;
    ImBitArrayPtr               EnabledMaskByIndex;
    ImBitArrayPtr               VisibleMaskByIndex;
    BezGuiTableFlags             SettingsLoadedFlags;
    int                         SettingsOffset;
    int                         LastFrameActive;
    int                         ColumnsCount;
    int                         CurrentRow;
    int                         CurrentColumn;
    ImS16                       InstanceCurrent;
    ImS16                       InstanceInteracted;
    float                       RowPosY1;
    float                       RowPosY2;
    float                       RowMinHeight;
    float                       RowCellPaddingY;
    float                       RowTextBaseline;
    float                       RowIndentOffsetX;
    BezGuiTableRowFlags          RowFlags : 16;
    BezGuiTableRowFlags          LastRowFlags : 16;
    int                         RowBgColorCounter;
    ImU32                       RowBgColor[2];
    ImU32                       BorderColorStrong;
    ImU32                       BorderColorLight;
    float                       BorderX1;
    float                       BorderX2;
    float                       HostIndentX;
    float                       MinColumnWidth;
    float                       OuterPaddingX;
    float                       CellPaddingX;
    float                       CellSpacingX1;
    float                       CellSpacingX2;
    float                       InnerWidth;
    float                       ColumnsGivenWidth;
    float                       ColumnsAutoFitWidth;
    float                       ColumnsStretchSumWeights;
    float                       ResizedColumnNextWidth;
    float                       ResizeLockMinContentsX2;
    float                       RefScale;
    float                       AngledHeadersHeight;
    float                       AngledHeadersSlope;
    ImRect                      OuterRect;
    ImRect                      InnerRect;
    ImRect                      WorkRect;
    ImRect                      InnerClipRect;
    ImRect                      BgClipRect;
    ImRect                      Bg0ClipRectForDrawCmd;
    ImRect                      Bg2ClipRectForDrawCmd;
    ImRect                      HostClipRect;
    ImRect                      HostBackupInnerClipRect;
    BezGuiWindow*                OuterWindow;
    BezGuiWindow*                InnerWindow;
    BezGuiTextBuffer             ColumnsNames;
    ImDrawListSplitter*         DrawSplitter;
    BezGuiTableInstanceData      InstanceDataFirst;
    ImVector<BezGuiTableInstanceData>    InstanceDataExtra;
    BezGuiTableColumnSortSpecs   SortSpecsSingle;
    ImVector<BezGuiTableColumnSortSpecs> SortSpecsMulti;
    BezGuiTableSortSpecs         SortSpecs;
    BezGuiTableColumnIdx         SortSpecsCount;
    BezGuiTableColumnIdx         ColumnsEnabledCount;
    BezGuiTableColumnIdx         ColumnsEnabledFixedCount;
    BezGuiTableColumnIdx         DeclColumnsCount;
    BezGuiTableColumnIdx         AngledHeadersCount;
    BezGuiTableColumnIdx         HoveredColumnBody;
    BezGuiTableColumnIdx         HoveredColumnBorder;
    BezGuiTableColumnIdx         HighlightColumnHeader;
    BezGuiTableColumnIdx         AutoFitSingleColumn;
    BezGuiTableColumnIdx         ResizedColumn;
    BezGuiTableColumnIdx         LastResizedColumn;
    BezGuiTableColumnIdx         HeldHeaderColumn;
    BezGuiTableColumnIdx         ReorderColumn;
    BezGuiTableColumnIdx         ReorderColumnDir;
    BezGuiTableColumnIdx         LeftMostEnabledColumn;
    BezGuiTableColumnIdx         RightMostEnabledColumn;
    BezGuiTableColumnIdx         LeftMostStretchedColumn;
    BezGuiTableColumnIdx         RightMostStretchedColumn;
    BezGuiTableColumnIdx         ContextPopupColumn;
    BezGuiTableColumnIdx         FreezeRowsRequest;
    BezGuiTableColumnIdx         FreezeRowsCount;
    BezGuiTableColumnIdx         FreezeColumnsRequest;
    BezGuiTableColumnIdx         FreezeColumnsCount;
    BezGuiTableColumnIdx         RowCellDataCurrent;
    BezGuiTableDrawChannelIdx    DummyDrawChannel;
    BezGuiTableDrawChannelIdx    Bg2DrawChannelCurrent;
    BezGuiTableDrawChannelIdx    Bg2DrawChannelUnfrozen;
    ImS8                        NavLayer;
    bool                        IsLayoutLocked;
    bool                        IsInsideRow;
    bool                        IsInitializing;
    bool                        IsSortSpecsDirty;
    bool                        IsUsingHeaders;
    bool                        IsContextPopupOpen;
    bool                        DisableDefaultContextMenu;
    bool                        IsSettingsRequestLoad;
    bool                        IsSettingsDirty;
    bool                        IsDefaultDisplayOrder;
    bool                        IsResetAllRequest;
    bool                        IsResetDisplayOrderRequest;
    bool                        IsUnfrozenRows;
    bool                        IsDefaultSizingPolicy;
    bool                        IsActiveIdAliveBeforeTable;
    bool                        IsActiveIdInTable;
    bool                        HasScrollbarYCurr;
    bool                        HasScrollbarYPrev;
    bool                        MemoryCompacted;
    bool                        HostSkipItems;

    BezGuiTable()                { memset(this, 0, sizeof(*this)); LastFrameActive = -1; }
    ~BezGuiTable()               { IM_FREE(RawData); }
};

struct BEZGUI_API BezGuiTableTempData
{
    int                         TableIndex;
    float                       LastTimeActive;
    float                       AngledHeadersExtraWidth;
    ImVector<BezGuiTableHeaderData> AngledHeadersRequests;

    ImVec2                      UserOuterSize;
    ImDrawListSplitter          DrawSplitter;

    ImRect                      HostBackupWorkRect;
    ImRect                      HostBackupParentWorkRect;
    ImVec2                      HostBackupPrevLineSize;
    ImVec2                      HostBackupCurrLineSize;
    ImVec2                      HostBackupCursorMaxPos;
    ImVec1                      HostBackupColumnsOffset;
    float                       HostBackupItemWidth;
    int                         HostBackupItemWidthStackSize;

    BezGuiTableTempData()        { memset(this, 0, sizeof(*this)); LastTimeActive = -1.0f; }
};

struct BezGuiTableColumnSettings
{
    float                   WidthOrWeight;
    BezGuiID                 UserID;
    BezGuiTableColumnIdx     Index;
    BezGuiTableColumnIdx     DisplayOrder;
    BezGuiTableColumnIdx     SortOrder;
    ImU8                    SortDirection : 2;
    ImS8                    IsEnabled : 2;
    ImU8                    IsStretch : 1;

    BezGuiTableColumnSettings()
    {
        WidthOrWeight = 0.0f;
        UserID = 0;
        Index = -1;
        DisplayOrder = SortOrder = -1;
        SortDirection = BezGuiSortDirection_None;
        IsEnabled = -1;
        IsStretch = 0;
    }
};

struct BezGuiTableSettings
{
    BezGuiID                     ID;
    BezGuiTableFlags             SaveFlags;
    float                       RefScale;
    BezGuiTableColumnIdx         ColumnsCount;
    BezGuiTableColumnIdx         ColumnsCountMax;
    bool                        WantApply;

    BezGuiTableSettings()        { memset(this, 0, sizeof(*this)); }
    BezGuiTableColumnSettings*   GetColumnSettings()     { return (BezGuiTableColumnSettings*)(this + 1); }
};

namespace BezGui
{

    BEZGUI_API BezGuiIO&         GetIO(BezGuiContext* ctx);
    BEZGUI_API BezGuiPlatformIO& GetPlatformIO(BezGuiContext* ctx);
    inline    BezGuiWindow*  GetCurrentWindowRead()      { BezGuiContext& g = *GBezGui; return g.CurrentWindow; }
    inline    BezGuiWindow*  GetCurrentWindow()          { BezGuiContext& g = *GBezGui; g.CurrentWindow->WriteAccessed = true; return g.CurrentWindow; }
    BEZGUI_API BezGuiWindow*  FindWindowByID(BezGuiID id);
    BEZGUI_API BezGuiWindow*  FindWindowByName(const char* name);
    BEZGUI_API void          UpdateWindowParentAndRootLinks(BezGuiWindow* window, BezGuiWindowFlags flags, BezGuiWindow* parent_window);
    BEZGUI_API void          UpdateWindowSkipRefresh(BezGuiWindow* window);
    BEZGUI_API ImVec2        CalcWindowNextAutoFitSize(BezGuiWindow* window);
    BEZGUI_API bool          IsWindowChildOf(BezGuiWindow* window, BezGuiWindow* potential_parent, bool popup_hierarchy);
    BEZGUI_API bool          IsWindowWithinBeginStackOf(BezGuiWindow* window, BezGuiWindow* potential_parent);
    BEZGUI_API bool          IsWindowAbove(BezGuiWindow* potential_above, BezGuiWindow* potential_below);
    BEZGUI_API bool          IsWindowNavFocusable(BezGuiWindow* window);
    BEZGUI_API void          SetWindowPos(BezGuiWindow* window, const ImVec2& pos, BezGuiCond cond = 0);
    BEZGUI_API void          SetWindowSize(BezGuiWindow* window, const ImVec2& size, BezGuiCond cond = 0);
    BEZGUI_API void          SetWindowCollapsed(BezGuiWindow* window, bool collapsed, BezGuiCond cond = 0);
    BEZGUI_API void          SetWindowHitTestHole(BezGuiWindow* window, const ImVec2& pos, const ImVec2& size);
    BEZGUI_API void          SetWindowHiddenAndSkipItemsForCurrentFrame(BezGuiWindow* window);
    inline void             SetWindowParentWindowForFocusRoute(BezGuiWindow* window, BezGuiWindow* parent_window) { window->ParentWindowForFocusRoute = parent_window; }
    inline ImRect           WindowRectAbsToRel(BezGuiWindow* window, const ImRect& r) { ImVec2 off = window->DC.CursorStartPos; return ImRect(r.Min.x - off.x, r.Min.y - off.y, r.Max.x - off.x, r.Max.y - off.y); }
    inline ImRect           WindowRectRelToAbs(BezGuiWindow* window, const ImRect& r) { ImVec2 off = window->DC.CursorStartPos; return ImRect(r.Min.x + off.x, r.Min.y + off.y, r.Max.x + off.x, r.Max.y + off.y); }
    inline ImVec2           WindowPosAbsToRel(BezGuiWindow* window, const ImVec2& p)  { ImVec2 off = window->DC.CursorStartPos; return ImVec2(p.x - off.x, p.y - off.y); }
    inline ImVec2           WindowPosRelToAbs(BezGuiWindow* window, const ImVec2& p)  { ImVec2 off = window->DC.CursorStartPos; return ImVec2(p.x + off.x, p.y + off.y); }

    BEZGUI_API void          FocusWindow(BezGuiWindow* window, BezGuiFocusRequestFlags flags = 0);
    BEZGUI_API void          FocusTopMostWindowUnderOne(BezGuiWindow* under_this_window, BezGuiWindow* ignore_window, BezGuiViewport* filter_viewport, BezGuiFocusRequestFlags flags);
    BEZGUI_API void          BringWindowToFocusFront(BezGuiWindow* window);
    BEZGUI_API void          BringWindowToDisplayFront(BezGuiWindow* window);
    BEZGUI_API void          BringWindowToDisplayBack(BezGuiWindow* window);
    BEZGUI_API void          BringWindowToDisplayBehind(BezGuiWindow* window, BezGuiWindow* above_window);
    BEZGUI_API int           FindWindowDisplayIndex(BezGuiWindow* window);
    BEZGUI_API BezGuiWindow*  FindBottomMostVisibleWindowWithinBeginStack(BezGuiWindow* window);

    BEZGUI_API void          SetNextWindowRefreshPolicy(BezGuiWindowRefreshFlags flags);

    BEZGUI_API void          SetCurrentFont(ImFont* font);
    inline ImFont*          GetDefaultFont() { BezGuiContext& g = *GBezGui; return g.IO.FontDefault ? g.IO.FontDefault : g.IO.Fonts->Fonts[0]; }
    BEZGUI_API void          PushPasswordFont();
    inline ImDrawList*      GetForegroundDrawList(BezGuiWindow* window) { IM_UNUSED(window); return GetForegroundDrawList(); }
    BEZGUI_API ImDrawList*   GetBackgroundDrawList(BezGuiViewport* viewport);
    BEZGUI_API ImDrawList*   GetForegroundDrawList(BezGuiViewport* viewport);
    BEZGUI_API void          AddDrawListToDrawDataEx(ImDrawData* draw_data, ImVector<ImDrawList*>* out_list, ImDrawList* draw_list);

    BEZGUI_API void          Initialize();
    BEZGUI_API void          Shutdown();

    BEZGUI_API void          UpdateInputEvents(bool trickle_fast_inputs);
    BEZGUI_API void          UpdateHoveredWindowAndCaptureFlags();
    BEZGUI_API void          FindHoveredWindowEx(const ImVec2& pos, bool find_first_and_in_any_viewport, BezGuiWindow** out_hovered_window, BezGuiWindow** out_hovered_window_under_moving_window);
    BEZGUI_API void          StartMouseMovingWindow(BezGuiWindow* window);
    BEZGUI_API void          UpdateMouseMovingWindowNewFrame();
    BEZGUI_API void          UpdateMouseMovingWindowEndFrame();

    BEZGUI_API BezGuiID       AddContextHook(BezGuiContext* context, const BezGuiContextHook* hook);
    BEZGUI_API void          RemoveContextHook(BezGuiContext* context, BezGuiID hook_to_remove);
    BEZGUI_API void          CallContextHooks(BezGuiContext* context, BezGuiContextHookType type);

    BEZGUI_API void          ScaleWindowsInViewport(BezGuiViewportP* viewport, float scale);
    BEZGUI_API void          SetWindowViewport(BezGuiWindow* window, BezGuiViewportP* viewport);

    BEZGUI_API void                  MarkIniSettingsDirty();
    BEZGUI_API void                  MarkIniSettingsDirty(BezGuiWindow* window);
    BEZGUI_API void                  ClearIniSettings();
    BEZGUI_API void                  AddSettingsHandler(const BezGuiSettingsHandler* handler);
    BEZGUI_API void                  RemoveSettingsHandler(const char* type_name);
    BEZGUI_API BezGuiSettingsHandler* FindSettingsHandler(const char* type_name);

    BEZGUI_API BezGuiWindowSettings*  CreateNewWindowSettings(const char* name);
    BEZGUI_API BezGuiWindowSettings*  FindWindowSettingsByID(BezGuiID id);
    BEZGUI_API BezGuiWindowSettings*  FindWindowSettingsByWindow(BezGuiWindow* window);
    BEZGUI_API void                  ClearWindowSettings(const char* name);

    BEZGUI_API void          LocalizeRegisterEntries(const BezGuiLocEntry* entries, int count);
    inline const char*      LocalizeGetMsg(BezGuiLocKey key) { BezGuiContext& g = *GBezGui; const char* msg = g.LocalizationTable[key]; return msg ? msg : "*Missing Text*"; }

    BEZGUI_API void          SetScrollX(BezGuiWindow* window, float scroll_x);
    BEZGUI_API void          SetScrollY(BezGuiWindow* window, float scroll_y);
    BEZGUI_API void          SetScrollFromPosX(BezGuiWindow* window, float local_x, float center_x_ratio);
    BEZGUI_API void          SetScrollFromPosY(BezGuiWindow* window, float local_y, float center_y_ratio);

    BEZGUI_API void          ScrollToItem(BezGuiScrollFlags flags = 0);
    BEZGUI_API void          ScrollToRect(BezGuiWindow* window, const ImRect& rect, BezGuiScrollFlags flags = 0);
    BEZGUI_API ImVec2        ScrollToRectEx(BezGuiWindow* window, const ImRect& rect, BezGuiScrollFlags flags = 0);

    inline void             ScrollToBringRectIntoView(BezGuiWindow* window, const ImRect& rect) { ScrollToRect(window, rect, BezGuiScrollFlags_KeepVisibleEdgeY); }

    inline BezGuiItemStatusFlags GetItemStatusFlags() { BezGuiContext& g = *GBezGui; return g.LastItemData.StatusFlags; }
    inline BezGuiItemFlags   GetItemFlags()  { BezGuiContext& g = *GBezGui; return g.LastItemData.ItemFlags; }
    inline BezGuiID          GetActiveID()   { BezGuiContext& g = *GBezGui; return g.ActiveId; }
    inline BezGuiID          GetFocusID()    { BezGuiContext& g = *GBezGui; return g.NavId; }
    BEZGUI_API void          SetActiveID(BezGuiID id, BezGuiWindow* window);
    BEZGUI_API void          SetFocusID(BezGuiID id, BezGuiWindow* window);
    BEZGUI_API void          ClearActiveID();
    BEZGUI_API BezGuiID       GetHoveredID();
    BEZGUI_API void          SetHoveredID(BezGuiID id);
    BEZGUI_API void          KeepAliveID(BezGuiID id);
    BEZGUI_API void          MarkItemEdited(BezGuiID id);
    BEZGUI_API void          PushOverrideID(BezGuiID id);
    BEZGUI_API BezGuiID       GetIDWithSeed(const char* str_id_begin, const char* str_id_end, BezGuiID seed);
    BEZGUI_API BezGuiID       GetIDWithSeed(int n, BezGuiID seed);

    BEZGUI_API void          ItemSize(const ImVec2& size, float text_baseline_y = -1.0f);
    inline void             ItemSize(const ImRect& bb, float text_baseline_y = -1.0f) { ItemSize(bb.GetSize(), text_baseline_y); }
    BEZGUI_API bool          ItemAdd(const ImRect& bb, BezGuiID id, const ImRect* nav_bb = NULL, BezGuiItemFlags extra_flags = 0);
    BEZGUI_API bool          ItemHoverable(const ImRect& bb, BezGuiID id, BezGuiItemFlags item_flags);
    BEZGUI_API bool          IsWindowContentHoverable(BezGuiWindow* window, BezGuiHoveredFlags flags = 0);
    BEZGUI_API bool          IsClippedEx(const ImRect& bb, BezGuiID id);
    BEZGUI_API void          SetLastItemData(BezGuiID item_id, BezGuiItemFlags item_flags, BezGuiItemStatusFlags status_flags, const ImRect& item_rect);
    BEZGUI_API ImVec2        CalcItemSize(ImVec2 size, float default_w, float default_h);
    BEZGUI_API float         CalcWrapWidthForPos(const ImVec2& pos, float wrap_pos_x);
    BEZGUI_API void          PushMultiItemsWidths(int components, float width_full);
    BEZGUI_API void          ShrinkWidths(BezGuiShrinkWidthItem* items, int count, float width_excess);

    BEZGUI_API const BezGuiStyleVarInfo* GetStyleVarInfo(BezGuiStyleVar idx);
    BEZGUI_API void          BeginDisabledOverrideReenable();
    BEZGUI_API void          EndDisabledOverrideReenable();

    BEZGUI_API void          LogBegin(BezGuiLogFlags flags, int auto_open_depth);
    BEZGUI_API void          LogToBuffer(int auto_open_depth = -1);
    BEZGUI_API void          LogRenderedText(const ImVec2* ref_pos, const char* text, const char* text_end = NULL);
    BEZGUI_API void          LogSetNextTextDecoration(const char* prefix, const char* suffix);

    BEZGUI_API bool          BeginChildEx(const char* name, BezGuiID id, const ImVec2& size_arg, BezGuiChildFlags child_flags, BezGuiWindowFlags window_flags);

    BEZGUI_API bool          BeginPopupEx(BezGuiID id, BezGuiWindowFlags extra_window_flags);
    BEZGUI_API bool          BeginPopupMenuEx(BezGuiID id, const char* label, BezGuiWindowFlags extra_window_flags);
    BEZGUI_API void          OpenPopupEx(BezGuiID id, BezGuiPopupFlags popup_flags = BezGuiPopupFlags_None);
    BEZGUI_API void          ClosePopupToLevel(int remaining, bool restore_focus_to_window_under_popup);
    BEZGUI_API void          ClosePopupsOverWindow(BezGuiWindow* ref_window, bool restore_focus_to_window_under_popup);
    BEZGUI_API void          ClosePopupsExceptModals();
    BEZGUI_API bool          IsPopupOpen(BezGuiID id, BezGuiPopupFlags popup_flags);
    BEZGUI_API ImRect        GetPopupAllowedExtentRect(BezGuiWindow* window);
    BEZGUI_API BezGuiWindow*  GetTopMostPopupModal();
    BEZGUI_API BezGuiWindow*  GetTopMostAndVisiblePopupModal();
    BEZGUI_API BezGuiWindow*  FindBlockingModal(BezGuiWindow* window);
    BEZGUI_API ImVec2        FindBestWindowPosForPopup(BezGuiWindow* window);
    BEZGUI_API ImVec2        FindBestWindowPosForPopupEx(const ImVec2& ref_pos, const ImVec2& size, BezGuiDir* last_dir, const ImRect& r_outer, const ImRect& r_avoid, BezGuiPopupPositionPolicy policy);

    BEZGUI_API bool          BeginTooltipEx(BezGuiTooltipFlags tooltip_flags, BezGuiWindowFlags extra_window_flags);
    BEZGUI_API bool          BeginTooltipHidden();

    BEZGUI_API bool          BeginViewportSideBar(const char* name, BezGuiViewport* viewport, BezGuiDir dir, float size, BezGuiWindowFlags window_flags);
    BEZGUI_API bool          BeginMenuEx(const char* label, const char* icon, bool enabled = true);
    BEZGUI_API bool          MenuItemEx(const char* label, const char* icon, const char* shortcut = NULL, bool selected = false, bool enabled = true);

    BEZGUI_API bool          BeginComboPopup(BezGuiID popup_id, const ImRect& bb, BezGuiComboFlags flags);
    BEZGUI_API bool          BeginComboPreview();
    BEZGUI_API void          EndComboPreview();

    BEZGUI_API void          NavInitWindow(BezGuiWindow* window, bool force_reinit);
    BEZGUI_API void          NavInitRequestApplyResult();
    BEZGUI_API bool          NavMoveRequestButNoResultYet();
    BEZGUI_API void          NavMoveRequestSubmit(BezGuiDir move_dir, BezGuiDir clip_dir, BezGuiNavMoveFlags move_flags, BezGuiScrollFlags scroll_flags);
    BEZGUI_API void          NavMoveRequestForward(BezGuiDir move_dir, BezGuiDir clip_dir, BezGuiNavMoveFlags move_flags, BezGuiScrollFlags scroll_flags);
    BEZGUI_API void          NavMoveRequestResolveWithLastItem(BezGuiNavItemData* result);
    BEZGUI_API void          NavMoveRequestResolveWithPastTreeNode(BezGuiNavItemData* result, BezGuiTreeNodeStackData* tree_node_data);
    BEZGUI_API void          NavMoveRequestCancel();
    BEZGUI_API void          NavMoveRequestApplyResult();
    BEZGUI_API void          NavMoveRequestTryWrapping(BezGuiWindow* window, BezGuiNavMoveFlags move_flags);
    BEZGUI_API void          NavHighlightActivated(BezGuiID id);
    BEZGUI_API void          NavClearPreferredPosForAxis(BezGuiAxis axis);
    BEZGUI_API void          SetNavCursorVisibleAfterMove();
    BEZGUI_API void          NavUpdateCurrentWindowIsScrollPushableX();
    BEZGUI_API void          SetNavWindow(BezGuiWindow* window);
    BEZGUI_API void          SetNavID(BezGuiID id, BezGuiNavLayer nav_layer, BezGuiID focus_scope_id, const ImRect& rect_rel);
    BEZGUI_API void          SetNavFocusScope(BezGuiID focus_scope_id);

    BEZGUI_API void          FocusItem();
    BEZGUI_API void          ActivateItemByID(BezGuiID id);

    inline bool             IsNamedKey(BezGuiKey key)                    { return key >= BezGuiKey_NamedKey_BEGIN && key < BezGuiKey_NamedKey_END; }
    inline bool             IsNamedKeyOrMod(BezGuiKey key)               { return (key >= BezGuiKey_NamedKey_BEGIN && key < BezGuiKey_NamedKey_END) || key == BezGuiMod_Ctrl || key == BezGuiMod_Shift || key == BezGuiMod_Alt || key == BezGuiMod_Super; }
    inline bool             IsLegacyKey(BezGuiKey key)                   { return key >= BezGuiKey_LegacyNativeKey_BEGIN && key < BezGuiKey_LegacyNativeKey_END; }
    inline bool             IsKeyboardKey(BezGuiKey key)                 { return key >= BezGuiKey_Keyboard_BEGIN && key < BezGuiKey_Keyboard_END; }
    inline bool             IsGamepadKey(BezGuiKey key)                  { return key >= BezGuiKey_Gamepad_BEGIN && key < BezGuiKey_Gamepad_END; }
    inline bool             IsMouseKey(BezGuiKey key)                    { return key >= BezGuiKey_Mouse_BEGIN && key < BezGuiKey_Mouse_END; }
    inline bool             IsAliasKey(BezGuiKey key)                    { return key >= BezGuiKey_Aliases_BEGIN && key < BezGuiKey_Aliases_END; }
    inline bool             IsLRModKey(BezGuiKey key)                    { return key >= BezGuiKey_LeftCtrl && key <= BezGuiKey_RightSuper; }
    BezGuiKeyChord           FixupKeyChord(BezGuiKeyChord key_chord);
    inline BezGuiKey         ConvertSingleModFlagToKey(BezGuiKey key)
    {
        if (key == BezGuiMod_Ctrl) return BezGuiKey_ReservedForModCtrl;
        if (key == BezGuiMod_Shift) return BezGuiKey_ReservedForModShift;
        if (key == BezGuiMod_Alt) return BezGuiKey_ReservedForModAlt;
        if (key == BezGuiMod_Super) return BezGuiKey_ReservedForModSuper;
        return key;
    }

    BEZGUI_API BezGuiKeyData* GetKeyData(BezGuiContext* ctx, BezGuiKey key);
    inline BezGuiKeyData*    GetKeyData(BezGuiKey key)                                    { BezGuiContext& g = *GBezGui; return GetKeyData(&g, key); }
    BEZGUI_API const char*   GetKeyChordName(BezGuiKeyChord key_chord);
    inline BezGuiKey         MouseButtonToKey(BezGuiMouseButton button)                   { IM_ASSERT(button >= 0 && button < BezGuiMouseButton_COUNT); return (BezGuiKey)(BezGuiKey_MouseLeft + button); }
    BEZGUI_API bool          IsMouseDragPastThreshold(BezGuiMouseButton button, float lock_threshold = -1.0f);
    BEZGUI_API ImVec2        GetKeyMagnitude2d(BezGuiKey key_left, BezGuiKey key_right, BezGuiKey key_up, BezGuiKey key_down);
    BEZGUI_API float         GetNavTweakPressedAmount(BezGuiAxis axis);
    BEZGUI_API int           CalcTypematicRepeatAmount(float t0, float t1, float repeat_delay, float repeat_rate);
    BEZGUI_API void          GetTypematicRepeatRate(BezGuiInputFlags flags, float* repeat_delay, float* repeat_rate);
    BEZGUI_API void          TeleportMousePos(const ImVec2& pos);
    BEZGUI_API void          SetActiveIdUsingAllKeyboardKeys();
    inline bool             IsActiveIdUsingNavDir(BezGuiDir dir)                         { BezGuiContext& g = *GBezGui; return (g.ActiveIdUsingNavDirMask & (1 << dir)) != 0; }

    BEZGUI_API BezGuiID       GetKeyOwner(BezGuiKey key);
    BEZGUI_API void          SetKeyOwner(BezGuiKey key, BezGuiID owner_id, BezGuiInputFlags flags = 0);
    BEZGUI_API void          SetKeyOwnersForKeyChord(BezGuiKeyChord key, BezGuiID owner_id, BezGuiInputFlags flags = 0);
    BEZGUI_API void          SetItemKeyOwner(BezGuiKey key, BezGuiInputFlags flags);
    BEZGUI_API bool          TestKeyOwner(BezGuiKey key, BezGuiID owner_id);
    inline BezGuiKeyOwnerData* GetKeyOwnerData(BezGuiContext* ctx, BezGuiKey key)          { if (key & BezGuiMod_Mask_) key = ConvertSingleModFlagToKey(key); IM_ASSERT(IsNamedKey(key)); return &ctx->KeysOwnerData[key - BezGuiKey_NamedKey_BEGIN]; }

    BEZGUI_API bool          IsKeyDown(BezGuiKey key, BezGuiID owner_id);
    BEZGUI_API bool          IsKeyPressed(BezGuiKey key, BezGuiInputFlags flags, BezGuiID owner_id = 0);
    BEZGUI_API bool          IsKeyReleased(BezGuiKey key, BezGuiID owner_id);
    BEZGUI_API bool          IsKeyChordPressed(BezGuiKeyChord key_chord, BezGuiInputFlags flags, BezGuiID owner_id = 0);
    BEZGUI_API bool          IsMouseDown(BezGuiMouseButton button, BezGuiID owner_id);
    BEZGUI_API bool          IsMouseClicked(BezGuiMouseButton button, BezGuiInputFlags flags, BezGuiID owner_id = 0);
    BEZGUI_API bool          IsMouseReleased(BezGuiMouseButton button, BezGuiID owner_id);
    BEZGUI_API bool          IsMouseDoubleClicked(BezGuiMouseButton button, BezGuiID owner_id);

    BEZGUI_API bool          Shortcut(BezGuiKeyChord key_chord, BezGuiInputFlags flags, BezGuiID owner_id);
    BEZGUI_API bool          SetShortcutRouting(BezGuiKeyChord key_chord, BezGuiInputFlags flags, BezGuiID owner_id);
    BEZGUI_API bool          TestShortcutRouting(BezGuiKeyChord key_chord, BezGuiID owner_id);
    BEZGUI_API BezGuiKeyRoutingData* GetShortcutRoutingData(BezGuiKeyChord key_chord);

    BEZGUI_API void          PushFocusScope(BezGuiID id);
    BEZGUI_API void          PopFocusScope();
    inline BezGuiID          GetCurrentFocusScope() { BezGuiContext& g = *GBezGui; return g.CurrentFocusScopeId; }

    BEZGUI_API bool          IsDragDropActive();
    BEZGUI_API bool          BeginDragDropTargetCustom(const ImRect& bb, BezGuiID id);
    BEZGUI_API void          ClearDragDrop();
    BEZGUI_API bool          IsDragDropPayloadBeingAccepted();
    BEZGUI_API void          RenderDragDropTargetRect(const ImRect& bb, const ImRect& item_clip_rect);

    BEZGUI_API BezGuiTypingSelectRequest* GetTypingSelectRequest(BezGuiTypingSelectFlags flags = BezGuiTypingSelectFlags_None);
    BEZGUI_API int           TypingSelectFindMatch(BezGuiTypingSelectRequest* req, int items_count, const char* (*get_item_name_func)(void*, int), void* user_data, int nav_item_idx);
    BEZGUI_API int           TypingSelectFindNextSingleCharMatch(BezGuiTypingSelectRequest* req, int items_count, const char* (*get_item_name_func)(void*, int), void* user_data, int nav_item_idx);
    BEZGUI_API int           TypingSelectFindBestLeadingMatch(BezGuiTypingSelectRequest* req, int items_count, const char* (*get_item_name_func)(void*, int), void* user_data);

    BEZGUI_API bool          BeginBoxSelect(const ImRect& scope_rect, BezGuiWindow* window, BezGuiID box_select_id, BezGuiMultiSelectFlags ms_flags);
    BEZGUI_API void          EndBoxSelect(const ImRect& scope_rect, BezGuiMultiSelectFlags ms_flags);

    BEZGUI_API void          MultiSelectItemHeader(BezGuiID id, bool* p_selected, BezGuiButtonFlags* p_button_flags);
    BEZGUI_API void          MultiSelectItemFooter(BezGuiID id, bool* p_selected, bool* p_pressed);
    BEZGUI_API void          MultiSelectAddSetAll(BezGuiMultiSelectTempData* ms, bool selected);
    BEZGUI_API void          MultiSelectAddSetRange(BezGuiMultiSelectTempData* ms, bool selected, int range_dir, BezGuiSelectionUserData first_item, BezGuiSelectionUserData last_item);
    inline BezGuiBoxSelectState*     GetBoxSelectState(BezGuiID id)   { BezGuiContext& g = *GBezGui; return (id != 0 && g.BoxSelectState.ID == id && g.BoxSelectState.IsActive) ? &g.BoxSelectState : NULL; }
    inline BezGuiMultiSelectState*   GetMultiSelectState(BezGuiID id) { BezGuiContext& g = *GBezGui; return g.MultiSelectStorage.GetByKey(id); }

    BEZGUI_API void          SetWindowClipRectBeforeSetChannel(BezGuiWindow* window, const ImRect& clip_rect);
    BEZGUI_API void          BeginColumns(const char* str_id, int count, BezGuiOldColumnFlags flags = 0);
    BEZGUI_API void          EndColumns();
    BEZGUI_API void          PushColumnClipRect(int column_index);
    BEZGUI_API void          PushColumnsBackground();
    BEZGUI_API void          PopColumnsBackground();
    BEZGUI_API BezGuiID       GetColumnsID(const char* str_id, int count);
    BEZGUI_API BezGuiOldColumns* FindOrCreateColumns(BezGuiWindow* window, BezGuiID id);
    BEZGUI_API float         GetColumnOffsetFromNorm(const BezGuiOldColumns* columns, float offset_norm);
    BEZGUI_API float         GetColumnNormFromOffset(const BezGuiOldColumns* columns, float offset);

    BEZGUI_API void          TableOpenContextMenu(int column_n = -1);
    BEZGUI_API void          TableSetColumnWidth(int column_n, float width);
    BEZGUI_API void          TableSetColumnSortDirection(int column_n, BezGuiSortDirection sort_direction, bool append_to_sort_specs);
    BEZGUI_API int           TableGetHoveredRow();
    BEZGUI_API float         TableGetHeaderRowHeight();
    BEZGUI_API float         TableGetHeaderAngledMaxLabelWidth();
    BEZGUI_API void          TablePushBackgroundChannel();
    BEZGUI_API void          TablePopBackgroundChannel();
    BEZGUI_API void          TableAngledHeadersRowEx(BezGuiID row_id, float angle, float max_label_width, const BezGuiTableHeaderData* data, int data_count);

    inline    BezGuiTable*   GetCurrentTable() { BezGuiContext& g = *GBezGui; return g.CurrentTable; }
    BEZGUI_API BezGuiTable*   TableFindByID(BezGuiID id);
    BEZGUI_API bool          BeginTableEx(const char* name, BezGuiID id, int columns_count, BezGuiTableFlags flags = 0, const ImVec2& outer_size = ImVec2(0, 0), float inner_width = 0.0f);
    BEZGUI_API void          TableBeginInitMemory(BezGuiTable* table, int columns_count);
    BEZGUI_API void          TableBeginApplyRequests(BezGuiTable* table);
    BEZGUI_API void          TableSetupDrawChannels(BezGuiTable* table);
    BEZGUI_API void          TableUpdateLayout(BezGuiTable* table);
    BEZGUI_API void          TableUpdateBorders(BezGuiTable* table);
    BEZGUI_API void          TableUpdateColumnsWeightFromWidth(BezGuiTable* table);
    BEZGUI_API void          TableDrawBorders(BezGuiTable* table);
    BEZGUI_API void          TableDrawDefaultContextMenu(BezGuiTable* table, BezGuiTableFlags flags_for_section_to_display);
    BEZGUI_API bool          TableBeginContextMenuPopup(BezGuiTable* table);
    BEZGUI_API void          TableMergeDrawChannels(BezGuiTable* table);
    inline BezGuiTableInstanceData*  TableGetInstanceData(BezGuiTable* table, int instance_no) { if (instance_no == 0) return &table->InstanceDataFirst; return &table->InstanceDataExtra[instance_no - 1]; }
    inline BezGuiID                  TableGetInstanceID(BezGuiTable* table, int instance_no)   { return TableGetInstanceData(table, instance_no)->TableInstanceID; }
    BEZGUI_API void          TableSortSpecsSanitize(BezGuiTable* table);
    BEZGUI_API void          TableSortSpecsBuild(BezGuiTable* table);
    BEZGUI_API BezGuiSortDirection TableGetColumnNextSortDirection(BezGuiTableColumn* column);
    BEZGUI_API void          TableFixColumnSortDirection(BezGuiTable* table, BezGuiTableColumn* column);
    BEZGUI_API float         TableGetColumnWidthAuto(BezGuiTable* table, BezGuiTableColumn* column);
    BEZGUI_API void          TableBeginRow(BezGuiTable* table);
    BEZGUI_API void          TableEndRow(BezGuiTable* table);
    BEZGUI_API void          TableBeginCell(BezGuiTable* table, int column_n);
    BEZGUI_API void          TableEndCell(BezGuiTable* table);
    BEZGUI_API ImRect        TableGetCellBgRect(const BezGuiTable* table, int column_n);
    BEZGUI_API const char*   TableGetColumnName(const BezGuiTable* table, int column_n);
    BEZGUI_API BezGuiID       TableGetColumnResizeID(BezGuiTable* table, int column_n, int instance_no = 0);
    BEZGUI_API float         TableCalcMaxColumnWidth(const BezGuiTable* table, int column_n);
    BEZGUI_API void          TableSetColumnWidthAutoSingle(BezGuiTable* table, int column_n);
    BEZGUI_API void          TableSetColumnWidthAutoAll(BezGuiTable* table);
    BEZGUI_API void          TableRemove(BezGuiTable* table);
    BEZGUI_API void          TableGcCompactTransientBuffers(BezGuiTable* table);
    BEZGUI_API void          TableGcCompactTransientBuffers(BezGuiTableTempData* table);
    BEZGUI_API void          TableGcCompactSettings();

    BEZGUI_API void                  TableLoadSettings(BezGuiTable* table);
    BEZGUI_API void                  TableSaveSettings(BezGuiTable* table);
    BEZGUI_API void                  TableResetSettings(BezGuiTable* table);
    BEZGUI_API BezGuiTableSettings*   TableGetBoundSettings(BezGuiTable* table);
    BEZGUI_API void                  TableSettingsAddSettingsHandler();
    BEZGUI_API BezGuiTableSettings*   TableSettingsCreate(BezGuiID id, int columns_count);
    BEZGUI_API BezGuiTableSettings*   TableSettingsFindByID(BezGuiID id);

    inline    BezGuiTabBar*  GetCurrentTabBar() { BezGuiContext& g = *GBezGui; return g.CurrentTabBar; }
    BEZGUI_API bool          BeginTabBarEx(BezGuiTabBar* tab_bar, const ImRect& bb, BezGuiTabBarFlags flags);
    BEZGUI_API BezGuiTabItem* TabBarFindTabByID(BezGuiTabBar* tab_bar, BezGuiID tab_id);
    BEZGUI_API BezGuiTabItem* TabBarFindTabByOrder(BezGuiTabBar* tab_bar, int order);
    BEZGUI_API BezGuiTabItem* TabBarGetCurrentTab(BezGuiTabBar* tab_bar);
    inline int              TabBarGetTabOrder(BezGuiTabBar* tab_bar, BezGuiTabItem* tab) { return tab_bar->Tabs.index_from_ptr(tab); }
    BEZGUI_API const char*   TabBarGetTabName(BezGuiTabBar* tab_bar, BezGuiTabItem* tab);
    BEZGUI_API void          TabBarRemoveTab(BezGuiTabBar* tab_bar, BezGuiID tab_id);
    BEZGUI_API void          TabBarCloseTab(BezGuiTabBar* tab_bar, BezGuiTabItem* tab);
    BEZGUI_API void          TabBarQueueFocus(BezGuiTabBar* tab_bar, BezGuiTabItem* tab);
    BEZGUI_API void          TabBarQueueFocus(BezGuiTabBar* tab_bar, const char* tab_name);
    BEZGUI_API void          TabBarQueueReorder(BezGuiTabBar* tab_bar, BezGuiTabItem* tab, int offset);
    BEZGUI_API void          TabBarQueueReorderFromMousePos(BezGuiTabBar* tab_bar, BezGuiTabItem* tab, ImVec2 mouse_pos);
    BEZGUI_API bool          TabBarProcessReorder(BezGuiTabBar* tab_bar);
    BEZGUI_API bool          TabItemEx(BezGuiTabBar* tab_bar, const char* label, bool* p_open, BezGuiTabItemFlags flags, BezGuiWindow* docked_window);
    BEZGUI_API void          TabItemSpacing(const char* str_id, BezGuiTabItemFlags flags, float width);
    BEZGUI_API ImVec2        TabItemCalcSize(const char* label, bool has_close_button_or_unsaved_marker);
    BEZGUI_API ImVec2        TabItemCalcSize(BezGuiWindow* window);
    BEZGUI_API void          TabItemBackground(ImDrawList* draw_list, const ImRect& bb, BezGuiTabItemFlags flags, ImU32 col);
    BEZGUI_API void          TabItemLabelAndCloseButton(ImDrawList* draw_list, const ImRect& bb, BezGuiTabItemFlags flags, ImVec2 frame_padding, const char* label, BezGuiID tab_id, BezGuiID close_button_id, bool is_contents_visible, bool* out_just_closed, bool* out_text_clipped);

    BEZGUI_API void          RenderText(ImVec2 pos, const char* text, const char* text_end = NULL, bool hide_text_after_hash = true);
    BEZGUI_API void          RenderTextWrapped(ImVec2 pos, const char* text, const char* text_end, float wrap_width);
    BEZGUI_API void          RenderTextClipped(const ImVec2& pos_min, const ImVec2& pos_max, const char* text, const char* text_end, const ImVec2* text_size_if_known, const ImVec2& align = ImVec2(0, 0), const ImRect* clip_rect = NULL);
    BEZGUI_API void          RenderTextClippedEx(ImDrawList* draw_list, const ImVec2& pos_min, const ImVec2& pos_max, const char* text, const char* text_end, const ImVec2* text_size_if_known, const ImVec2& align = ImVec2(0, 0), const ImRect* clip_rect = NULL);
    BEZGUI_API void          RenderTextEllipsis(ImDrawList* draw_list, const ImVec2& pos_min, const ImVec2& pos_max, float clip_max_x, float ellipsis_max_x, const char* text, const char* text_end, const ImVec2* text_size_if_known);
    BEZGUI_API void          RenderFrame(ImVec2 p_min, ImVec2 p_max, ImU32 fill_col, bool borders = true, float rounding = 0.0f);
    BEZGUI_API void          RenderFrameBorder(ImVec2 p_min, ImVec2 p_max, float rounding = 0.0f);
    BEZGUI_API void          RenderColorRectWithAlphaCheckerboard(ImDrawList* draw_list, ImVec2 p_min, ImVec2 p_max, ImU32 fill_col, float grid_step, ImVec2 grid_off, float rounding = 0.0f, ImDrawFlags flags = 0);
    BEZGUI_API void          RenderNavCursor(const ImRect& bb, BezGuiID id, BezGuiNavRenderCursorFlags flags = BezGuiNavRenderCursorFlags_None);
#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS
    inline    void          RenderNavHighlight(const ImRect& bb, BezGuiID id, BezGuiNavRenderCursorFlags flags = BezGuiNavRenderCursorFlags_None) { RenderNavCursor(bb, id, flags); }
#endif
    BEZGUI_API const char*   FindRenderedTextEnd(const char* text, const char* text_end = NULL);
    BEZGUI_API void          RenderMouseCursor(ImVec2 pos, float scale, BezGuiMouseCursor mouse_cursor, ImU32 col_fill, ImU32 col_border, ImU32 col_shadow);

    BEZGUI_API void          RenderArrow(ImDrawList* draw_list, ImVec2 pos, ImU32 col, BezGuiDir dir, float scale = 1.0f);
    BEZGUI_API void          RenderBullet(ImDrawList* draw_list, ImVec2 pos, ImU32 col);
    BEZGUI_API void          RenderCheckMark(ImDrawList* draw_list, ImVec2 pos, ImU32 col, float sz);
    BEZGUI_API void          RenderArrowPointingAt(ImDrawList* draw_list, ImVec2 pos, ImVec2 half_sz, BezGuiDir direction, ImU32 col);
    BEZGUI_API void          RenderRectFilledRangeH(ImDrawList* draw_list, const ImRect& rect, ImU32 col, float x_start_norm, float x_end_norm, float rounding);
    BEZGUI_API void          RenderRectFilledWithHole(ImDrawList* draw_list, const ImRect& outer, const ImRect& inner, ImU32 col, float rounding);

    BEZGUI_API void          TextEx(const char* text, const char* text_end = NULL, BezGuiTextFlags flags = 0);
    BEZGUI_API bool          ButtonEx(const char* label, const ImVec2& size_arg = ImVec2(0, 0), BezGuiButtonFlags flags = 0);
    BEZGUI_API bool          ArrowButtonEx(const char* str_id, BezGuiDir dir, ImVec2 size_arg, BezGuiButtonFlags flags = 0);
    BEZGUI_API bool          ImageButtonEx(BezGuiID id, ImTextureID user_texture_id, const ImVec2& image_size, const ImVec2& uv0, const ImVec2& uv1, const ImVec4& bg_col, const ImVec4& tint_col, BezGuiButtonFlags flags = 0);
    BEZGUI_API void          SeparatorEx(BezGuiSeparatorFlags flags, float thickness = 1.0f);
    BEZGUI_API void          SeparatorTextEx(BezGuiID id, const char* label, const char* label_end, float extra_width);
    BEZGUI_API bool          CheckboxFlags(const char* label, ImS64* flags, ImS64 flags_value);
    BEZGUI_API bool          CheckboxFlags(const char* label, ImU64* flags, ImU64 flags_value);

    BEZGUI_API bool          CloseButton(BezGuiID id, const ImVec2& pos);
    BEZGUI_API bool          CollapseButton(BezGuiID id, const ImVec2& pos);
    BEZGUI_API void          Scrollbar(BezGuiAxis axis);
    BEZGUI_API bool          ScrollbarEx(const ImRect& bb, BezGuiID id, BezGuiAxis axis, ImS64* p_scroll_v, ImS64 avail_v, ImS64 contents_v, ImDrawFlags draw_rounding_flags = 0);
    BEZGUI_API ImRect        GetWindowScrollbarRect(BezGuiWindow* window, BezGuiAxis axis);
    BEZGUI_API BezGuiID       GetWindowScrollbarID(BezGuiWindow* window, BezGuiAxis axis);
    BEZGUI_API BezGuiID       GetWindowResizeCornerID(BezGuiWindow* window, int n);
    BEZGUI_API BezGuiID       GetWindowResizeBorderID(BezGuiWindow* window, BezGuiDir dir);

    BEZGUI_API bool          ButtonBehavior(const ImRect& bb, BezGuiID id, bool* out_hovered, bool* out_held, BezGuiButtonFlags flags = 0);
    BEZGUI_API bool          DragBehavior(BezGuiID id, BezGuiDataType data_type, void* p_v, float v_speed, const void* p_min, const void* p_max, const char* format, BezGuiSliderFlags flags);
    BEZGUI_API bool          SliderBehavior(const ImRect& bb, BezGuiID id, BezGuiDataType data_type, void* p_v, const void* p_min, const void* p_max, const char* format, BezGuiSliderFlags flags, ImRect* out_grab_bb);
    BEZGUI_API bool          SplitterBehavior(const ImRect& bb, BezGuiID id, BezGuiAxis axis, float* size1, float* size2, float min_size1, float min_size2, float hover_extend = 0.0f, float hover_visibility_delay = 0.0f, ImU32 bg_col = 0);

    BEZGUI_API bool          TreeNodeBehavior(BezGuiID id, BezGuiTreeNodeFlags flags, const char* label, const char* label_end = NULL);
    BEZGUI_API void          TreePushOverrideID(BezGuiID id);
    BEZGUI_API bool          TreeNodeGetOpen(BezGuiID storage_id);
    BEZGUI_API void          TreeNodeSetOpen(BezGuiID storage_id, bool open);
    BEZGUI_API bool          TreeNodeUpdateNextOpen(BezGuiID storage_id, BezGuiTreeNodeFlags flags);

    template<typename T, typename SIGNED_T, typename FLOAT_T>   BEZGUI_API float ScaleRatioFromValueT(BezGuiDataType data_type, T v, T v_min, T v_max, bool is_logarithmic, float logarithmic_zero_epsilon, float zero_deadzone_size);
    template<typename T, typename SIGNED_T, typename FLOAT_T>   BEZGUI_API T     ScaleValueFromRatioT(BezGuiDataType data_type, float t, T v_min, T v_max, bool is_logarithmic, float logarithmic_zero_epsilon, float zero_deadzone_size);
    template<typename T, typename SIGNED_T, typename FLOAT_T>   BEZGUI_API bool  DragBehaviorT(BezGuiDataType data_type, T* v, float v_speed, T v_min, T v_max, const char* format, BezGuiSliderFlags flags);
    template<typename T, typename SIGNED_T, typename FLOAT_T>   BEZGUI_API bool  SliderBehaviorT(const ImRect& bb, BezGuiID id, BezGuiDataType data_type, T* v, T v_min, T v_max, const char* format, BezGuiSliderFlags flags, ImRect* out_grab_bb);
    template<typename T>                                        BEZGUI_API T     RoundScalarWithFormatT(const char* format, BezGuiDataType data_type, T v);
    template<typename T>                                        BEZGUI_API bool  CheckboxFlagsT(const char* label, T* flags, T flags_value);

    BEZGUI_API const BezGuiDataTypeInfo*  DataTypeGetInfo(BezGuiDataType data_type);
    BEZGUI_API int           DataTypeFormatString(char* buf, int buf_size, BezGuiDataType data_type, const void* p_data, const char* format);
    BEZGUI_API void          DataTypeApplyOp(BezGuiDataType data_type, int op, void* output, const void* arg_1, const void* arg_2);
    BEZGUI_API bool          DataTypeApplyFromText(const char* buf, BezGuiDataType data_type, void* p_data, const char* format, void* p_data_when_empty = NULL);
    BEZGUI_API int           DataTypeCompare(BezGuiDataType data_type, const void* arg_1, const void* arg_2);
    BEZGUI_API bool          DataTypeClamp(BezGuiDataType data_type, void* p_data, const void* p_min, const void* p_max);
    BEZGUI_API bool          DataTypeIsZero(BezGuiDataType data_type, const void* p_data);

    BEZGUI_API bool          InputTextEx(const char* label, const char* hint, char* buf, int buf_size, const ImVec2& size_arg, BezGuiInputTextFlags flags, BezGuiInputTextCallback callback = NULL, void* user_data = NULL);
    BEZGUI_API void          InputTextDeactivateHook(BezGuiID id);
    BEZGUI_API bool          TempInputText(const ImRect& bb, BezGuiID id, const char* label, char* buf, int buf_size, BezGuiInputTextFlags flags);
    BEZGUI_API bool          TempInputScalar(const ImRect& bb, BezGuiID id, const char* label, BezGuiDataType data_type, void* p_data, const char* format, const void* p_clamp_min = NULL, const void* p_clamp_max = NULL);
    inline bool             TempInputIsActive(BezGuiID id)       { BezGuiContext& g = *GBezGui; return (g.ActiveId == id && g.TempInputId == id); }
    inline BezGuiInputTextState* GetInputTextState(BezGuiID id)   { BezGuiContext& g = *GBezGui; return (id != 0 && g.InputTextState.ID == id) ? &g.InputTextState : NULL; }
    BEZGUI_API void          SetNextItemRefVal(BezGuiDataType data_type, void* p_data);
    inline bool             IsItemActiveAsInputText() { BezGuiContext& g = *GBezGui; return g.ActiveId != 0 && g.ActiveId == g.LastItemData.ID && g.InputTextState.ID == g.LastItemData.ID; }

    BEZGUI_API void          ColorTooltip(const char* text, const float* col, BezGuiColorEditFlags flags);
    BEZGUI_API void          ColorEditOptionsPopup(const float* col, BezGuiColorEditFlags flags);
    BEZGUI_API void          ColorPickerOptionsPopup(const float* ref_col, BezGuiColorEditFlags flags);

    BEZGUI_API int           PlotEx(BezGuiPlotType plot_type, const char* label, float (*values_getter)(void* data, int idx), void* data, int values_count, int values_offset, const char* overlay_text, float scale_min, float scale_max, const ImVec2& size_arg);

    BEZGUI_API void          ShadeVertsLinearColorGradientKeepAlpha(ImDrawList* draw_list, int vert_start_idx, int vert_end_idx, ImVec2 gradient_p0, ImVec2 gradient_p1, ImU32 col0, ImU32 col1);
    BEZGUI_API void          ShadeVertsLinearUV(ImDrawList* draw_list, int vert_start_idx, int vert_end_idx, const ImVec2& a, const ImVec2& b, const ImVec2& uv_a, const ImVec2& uv_b, bool clamp);
    BEZGUI_API void          ShadeVertsTransformPos(ImDrawList* draw_list, int vert_start_idx, int vert_end_idx, const ImVec2& pivot_in, float cos_a, float sin_a, const ImVec2& pivot_out);

    BEZGUI_API void          GcCompactTransientMiscBuffers();
    BEZGUI_API void          GcCompactTransientWindowBuffers(BezGuiWindow* window);
    BEZGUI_API void          GcAwakeTransientWindowBuffers(BezGuiWindow* window);

    BEZGUI_API bool          ErrorLog(const char* msg);
    BEZGUI_API void          ErrorRecoveryStoreState(BezGuiErrorRecoveryState* state_out);
    BEZGUI_API void          ErrorRecoveryTryToRecoverState(const BezGuiErrorRecoveryState* state_in);
    BEZGUI_API void          ErrorRecoveryTryToRecoverWindowState(const BezGuiErrorRecoveryState* state_in);
    BEZGUI_API void          ErrorCheckUsingSetCursorPosToExtendParentBoundaries();
    BEZGUI_API void          ErrorCheckEndFrameFinalizeErrorTooltip();
    BEZGUI_API bool          BeginErrorTooltip();
    BEZGUI_API void          EndErrorTooltip();

    BEZGUI_API void          DebugAllocHook(BezGuiDebugAllocInfo* info, int frame_count, void* ptr, size_t size);
    BEZGUI_API void          DebugDrawCursorPos(ImU32 col = IM_COL32(255, 0, 0, 255));
    BEZGUI_API void          DebugDrawLineExtents(ImU32 col = IM_COL32(255, 0, 0, 255));
    BEZGUI_API void          DebugDrawItemRect(ImU32 col = IM_COL32(255, 0, 0, 255));
    BEZGUI_API void          DebugTextUnformattedWithLocateItem(const char* line_begin, const char* line_end);
    BEZGUI_API void          DebugLocateItem(BezGuiID target_id);
    BEZGUI_API void          DebugLocateItemOnHover(BezGuiID target_id);
    BEZGUI_API void          DebugLocateItemResolveWithLastItem();
    BEZGUI_API void          DebugBreakClearData();
    BEZGUI_API bool          DebugBreakButton(const char* label, const char* description_of_location);
    BEZGUI_API void          DebugBreakButtonTooltip(bool keyboard_only, const char* description_of_location);
    BEZGUI_API void          ShowFontAtlas(ImFontAtlas* atlas);
    BEZGUI_API void          DebugHookIdInfo(BezGuiID id, BezGuiDataType data_type, const void* data_id, const void* data_id_end);
    BEZGUI_API void          DebugNodeColumns(BezGuiOldColumns* columns);
    BEZGUI_API void          DebugNodeDrawList(BezGuiWindow* window, BezGuiViewportP* viewport, const ImDrawList* draw_list, const char* label);
    BEZGUI_API void          DebugNodeDrawCmdShowMeshAndBoundingBox(ImDrawList* out_draw_list, const ImDrawList* draw_list, const ImDrawCmd* draw_cmd, bool show_mesh, bool show_aabb);
    BEZGUI_API void          DebugNodeFont(ImFont* font);
    BEZGUI_API void          DebugNodeFontGlyph(ImFont* font, const ImFontGlyph* glyph);
    BEZGUI_API void          DebugNodeStorage(BezGuiStorage* storage, const char* label);
    BEZGUI_API void          DebugNodeTabBar(BezGuiTabBar* tab_bar, const char* label);
    BEZGUI_API void          DebugNodeTable(BezGuiTable* table);
    BEZGUI_API void          DebugNodeTableSettings(BezGuiTableSettings* settings);
    BEZGUI_API void          DebugNodeInputTextState(BezGuiInputTextState* state);
    BEZGUI_API void          DebugNodeTypingSelectState(BezGuiTypingSelectState* state);
    BEZGUI_API void          DebugNodeMultiSelectState(BezGuiMultiSelectState* state);
    BEZGUI_API void          DebugNodeWindow(BezGuiWindow* window, const char* label);
    BEZGUI_API void          DebugNodeWindowSettings(BezGuiWindowSettings* settings);
    BEZGUI_API void          DebugNodeWindowsList(ImVector<BezGuiWindow*>* windows, const char* label);
    BEZGUI_API void          DebugNodeWindowsListByBeginStackParent(BezGuiWindow** windows, int windows_size, BezGuiWindow* parent_in_begin_stack);
    BEZGUI_API void          DebugNodeViewport(BezGuiViewportP* viewport);
    BEZGUI_API void          DebugRenderKeyboardPreview(ImDrawList* draw_list);
    BEZGUI_API void          DebugRenderViewportThumbnail(ImDrawList* draw_list, BezGuiViewportP* viewport, const ImRect& bb);

#ifndef BEZGUI_DISABLE_OBSOLETE_FUNCTIONS

#endif

}

struct ImFontBuilderIO
{
    bool    (*FontBuilder_Build)(ImFontAtlas* atlas);
};

#ifdef BEZGUI_ENABLE_STB_TRUETYPE
BEZGUI_API const ImFontBuilderIO* ImFontAtlasGetBuilderForStbTruetype();
#endif
BEZGUI_API void      ImFontAtlasUpdateSourcesPointers(ImFontAtlas* atlas);
BEZGUI_API void      ImFontAtlasBuildInit(ImFontAtlas* atlas);
BEZGUI_API void      ImFontAtlasBuildSetupFont(ImFontAtlas* atlas, ImFont* font, ImFontConfig* src, float ascent, float descent);
BEZGUI_API void      ImFontAtlasBuildPackCustomRects(ImFontAtlas* atlas, void* stbrp_context_opaque);
BEZGUI_API void      ImFontAtlasBuildFinish(ImFontAtlas* atlas);
BEZGUI_API void      ImFontAtlasBuildRender8bppRectFromString(ImFontAtlas* atlas, int x, int y, int w, int h, const char* in_str, char in_marker_char, unsigned char in_marker_pixel_value);
BEZGUI_API void      ImFontAtlasBuildRender32bppRectFromString(ImFontAtlas* atlas, int x, int y, int w, int h, const char* in_str, char in_marker_char, unsigned int in_marker_pixel_value);
BEZGUI_API void      ImFontAtlasBuildMultiplyCalcLookupTable(unsigned char out_table[256], float in_multiply_factor);
BEZGUI_API void      ImFontAtlasBuildMultiplyRectAlpha8(const unsigned char table[256], unsigned char* pixels, int x, int y, int w, int h, int stride);
BEZGUI_API void      ImFontAtlasBuildGetOversampleFactors(const ImFontConfig* src, int* out_oversample_h, int* out_oversample_v);

BEZGUI_API bool      ImFontAtlasGetMouseCursorTexData(ImFontAtlas* atlas, BezGuiMouseCursor cursor_type, ImVec2* out_offset, ImVec2* out_size, ImVec2 out_uv_border[2], ImVec2 out_uv_fill[2]);

#ifdef BEZGUI_ENABLE_TEST_ENGINE
extern void         BezGuiTestEngineHook_ItemAdd(BezGuiContext* ctx, BezGuiID id, const ImRect& bb, const BezGuiLastItemData* item_data);
extern void         BezGuiTestEngineHook_ItemInfo(BezGuiContext* ctx, BezGuiID id, const char* label, BezGuiItemStatusFlags flags);
extern void         BezGuiTestEngineHook_Log(BezGuiContext* ctx, const char* fmt, ...);
extern const char*  BezGuiTestEngine_FindItemDebugLabel(BezGuiContext* ctx, BezGuiID id);

#define BEZGUI_TEST_ENGINE_ITEM_ADD(_ID,_BB,_ITEM_DATA)      if (g.TestEngineHookItems) BezGuiTestEngineHook_ItemAdd(&g, _ID, _BB, _ITEM_DATA)
#define BEZGUI_TEST_ENGINE_ITEM_INFO(_ID,_LABEL,_FLAGS)      if (g.TestEngineHookItems) BezGuiTestEngineHook_ItemInfo(&g, _ID, _LABEL, _FLAGS)
#define BEZGUI_TEST_ENGINE_LOG(_FMT,...)                     BezGuiTestEngineHook_Log(&g, _FMT, __VA_ARGS__)
#else
#define BEZGUI_TEST_ENGINE_ITEM_ADD(_BB,_ID)                 ((void)0)
#define BEZGUI_TEST_ENGINE_ITEM_INFO(_ID,_LABEL,_FLAGS)      ((void)g)
#endif

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

#ifdef _MSC_VER
#pragma warning (pop)
#endif

#endif
