#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <Xinput.h>
#include <TlHelp32.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <initializer_list>
#include <vector>

namespace
{
constexpr DWORD gameTimestamp = 0x6A4CB898;
constexpr DWORD gameImageSize = 0x0A01D000;
constexpr DWORD equipmentWriterRva = 0x00ADD1E0;
constexpr DWORD bodyDitherBlockRva = 0x00FE1110;
constexpr DWORD horseDitherBlockRva = 0x00E54A00;
constexpr DWORD jeepCameraBlockRva = 0x0124EA50;
constexpr DWORD cqcHoldCameraBlockRva = 0x01166AE0;
constexpr DWORD cqcStartCameraBlockRva = 0x011648E0;
constexpr DWORD cutInFirstBlockRva = 0x01E1AE5C;
constexpr DWORD cutInSecondBlockRva = 0x01E1AE35;
constexpr DWORD weaponDitherGetterRva = 0x00ADB36A;
constexpr DWORD aim14StatusBlockRva = 0x010B07CE;
constexpr DWORD weaponReadyStatusBlockRva = 0x011AFB09;
constexpr DWORD climbCameraFirstBlockRva = 0x011455D6;
constexpr DWORD climbCameraSecondBlockRva = 0x01154E25;
constexpr DWORD weaponPoseCaptureRva = 0x01AD43F9;
constexpr DWORD weaponPoseWriterRva = 0x01C64B2B;
constexpr DWORD weaponPoseObjectVtableRva = 0x024C8EF0;
constexpr uintptr_t weaponPoseValueOffset = 0xD98;
constexpr DWORD proneTargetDispatchRva = 0x009E14A8;
constexpr DWORD aroundUpdateTailRva = 0x009E1876;
constexpr DWORD aroundModeTailRva = 0x009DCDF8;
constexpr DWORD playerRootRva = 0x02A82C28;
constexpr DWORD aroundManualFlagsRva = 0x02C1C1E4;
constexpr DWORD aroundOffsetRva = 0x02C1C110;
constexpr DWORD aroundDistanceRva = 0x02C1C124;
constexpr DWORD aroundFocalLengthRva = 0x02C1C148;
constexpr DWORD aroundFocusDistanceRva = 0x02C1C15C;
constexpr DWORD aroundApertureRva = 0x02C1C164;
constexpr DWORD constraintGetterRva = 0x009D3480;
constexpr DWORD stringCodeRva = 0x000234E0;
constexpr DWORD localPlayerPointerRva = 0x02A82C30;
constexpr DWORD playerCameraModeOffset = 0x340;
constexpr BYTE nativeFirstPersonMode = 1;
constexpr DWORD nativeCutsceneFlagRva = 0x02BD63B0;
constexpr DWORD primaryBackWeaponIdRva = 0x02A5D128;
constexpr BYTE cqcHoldCameraCode[] = {
    0x60, 0x48, 0x8B, 0x48, 0x18, 0xB8, 0x72, 0, 0, 0, 0x66, 0x89, 0x04, 0x71, 0x49, 0x8B
};
constexpr BYTE cqcStartCameraCode[] = {
    0x48, 0x18, 0xB8, 0x72, 0, 0, 0, 0x66, 0x89, 0x04, 0x71, 0x48, 0x8B, 0xCB, 0xE8, 0x2D
};
constexpr DWORD headRefreshBlockRva = 0x00FE0F20;
constexpr DWORD headGroupBlockRva = 0x00FE0F30;
constexpr BYTE headRefreshCode[] = {
    0x38, 0x9D, 0x80, 0x00, 0x00, 0x00,
    0x0F, 0x84, 0x98, 0x00, 0x00, 0x00,           // je skip mesh evaluation
    0x45, 0x8B, 0x45, 0x00
};
constexpr BYTE headGroupCode[] = {
    0xB8, 0x01, 0x85, 0xE8, 0xA9,       // mov eax, head hash
    0x4C, 0x3B, 0xC0,                   // cmp r8,rax
    0x75, 0x31, 0x48, 0x83, 0x7C, 0x24, 0x60, 0x03,
    0x75, 0x29, 0x48, 0x83, 0x7C, 0x24, 0x58, 0x03, 0x75, 0x21,
    0x48, 0x8B, 0x4E, 0x40, 0x48, 0x8D, 0x55, 0x80, 0x45, 0x33, 0xC9
};
constexpr BYTE bodyDitherCode[] = {
    0x28, 0x84, 0x24, 0x00, 0x01, 0x00, 0x00,
    0xF3, 0x0F, 0x11, 0x33, 0xFF, 0xC8, 0x41, 0x8B, 0xCC
};
constexpr BYTE horseDitherCode[] = {
    0x8B, 0x4B, 0x1C, 0x48, 0x8B, 0x44, 0x24, 0x68,
    0x89, 0x08, 0x48, 0x8B, 0x0F, 0x48, 0x85, 0xC9
};
constexpr BYTE jeepCameraCode[] = {
    0x00, 0x00, 0x66, 0x42, 0x89, 0x04, 0x71, 0x49,
    0x8B, 0x4F, 0x08, 0x48, 0x8B, 0x01, 0x41, 0xB8
};
constexpr BYTE equipmentWriter[] = {
    0x48, 0x8B, 0x41, 0x58,       // mov rax,[rcx+58h]
    0x8B, 0xCA,                   // mov ecx,edx
    0x48, 0x8B, 0x0C, 0xC8,       // mov rcx,[rax+rcx*8]
    0xF3, 0x0F, 0x11, 0x91, 0xB8, 0x01, 0x00, 0x00, // movss [rcx+1B8h],xmm2
    0xC3                          // ret
};
struct HeadState
{
    volatile LONG enabled;
    void *model;
};
static_assert(offsetof(HeadState, model) == 8);
HeadState headState{};
volatile LONG customBodyVisible = 0;
volatile LONG customCameraEnabled = 0;
volatile LONG customHorseVisible = 0;
volatile LONG customNearbyModelsVisible = 0;
enum HeadCameraAnchor : LONG { NoHeadAnchor, PequodHeadAnchor, ActionHeadAnchor, GameplayHeadAnchor };
volatile LONG headCameraAnchor = NoHeadAnchor;
volatile LONG renderLensMicrometres = 0;
volatile LONG headDistanceMillimetres = 0;
volatile LONG headOffsetMillimetres[3]{};
volatile LONG disableCinematicCamera = 0;
volatile LONG hideSlungPrimary = 0;
volatile LONG showSlungPrimaryWhileAiming = 0;
volatile LONG hideSlingHooksReady = 0;
volatile LONG proneTargetId = -1;
volatile LONG nativeProneMode = 0;
volatile LONG uprightCameraEnabled = 0;
volatile LONG mountedCameraEnabled = 0;
volatile LONG pronePitchSuppressed = 0;
alignas(8) volatile LONG64 proneOffsetCamera = 0;
alignas(8) volatile LONG64 opaqueBionicArm = 0;
volatile LONG proneOffsetReadHits = 0;
BYTE *proneGameImage = nullptr;
alignas(8) volatile LONG64 weaponPoseCandidate = 0;
alignas(8) volatile LONG64 weaponPoseConfirmed = 0;
alignas(8) volatile LONG64 weaponPoseFallback = 0;
alignas(8) volatile LONG64 weaponPoseControlled = 0;
volatile LONG weaponPoseHooksReady = 0;
volatile LONG climbCameraCorrection = 0;
alignas(8) volatile LONG64 cutInCameraAddress = 0;
alignas(2) volatile SHORT currentAim14Value = 0;
volatile BYTE currentWeaponReadyValue = 0;
constexpr size_t weaponMeshCount = 13;
using WeaponMeshes = std::array<uintptr_t, weaponMeshCount>;
SRWLOCK weaponMeshLock = SRWLOCK_INIT;
WeaponMeshes slungWeaponMeshes{};

using CameraStateLine = std::array<char, 512>;
enum class DiagnosticFile { NativeLog, LuaLog, CameraState };

struct DiagnosticMessage
{
    DiagnosticFile file = DiagnosticFile::NativeLog;
    CameraStateLine text{};
};

SRWLOCK diagnosticLock = SRWLOCK_INIT;
CONDITION_VARIABLE diagnosticReady = CONDITION_VARIABLE_INIT;
std::array<DiagnosticMessage, 64> diagnosticLogs{};
size_t diagnosticRead = 0;
size_t diagnosticCount = 0;
CameraStateLine pendingSnapshot{};

void WriteDiagnostic(DiagnosticFile destination, const char *message)
{
    static const auto directory = [] {
        std::array<wchar_t, MAX_PATH> result{};
        const auto length = GetModuleFileNameW(nullptr, result.data(), static_cast<DWORD>(result.size()));
        auto *name = length && length < result.size() ? std::wcsrchr(result.data(), L'\\') : nullptr;
        if (!name)
            return std::array<wchar_t, MAX_PATH>{};
        name[1] = L'\0';
        return result;
    }();
    if (directory.front() == L'\0')
        return;
    const bool snapshot = destination == DiagnosticFile::CameraState;
    const wchar_t *fileName = snapshot ? L"FoxGlass-CharacterState.txt" :
        (destination == DiagnosticFile::LuaLog ? L"plugins\\FoxGlass-Lua.log" : L"plugins\\FoxGlass.log");
    wchar_t path[MAX_PATH];
    if (std::wcslen(directory.data()) + std::wcslen(fileName) >= std::size(path) ||
        swprintf_s(path, L"%ls%ls", directory.data(), fileName) < 0)
        return;
    HANDLE file = CreateFileW(path, snapshot ? GENERIC_WRITE : FILE_APPEND_DATA,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, snapshot ? CREATE_ALWAYS : OPEN_ALWAYS,
        FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return;
    DWORD written;
    WriteFile(file, message, static_cast<DWORD>(std::strlen(message)), &written, nullptr);
    CloseHandle(file);
}

void QueueDiagnostic(DiagnosticFile destination, const char *message)
{
    AcquireSRWLockExclusive(&diagnosticLock);
    if (destination == DiagnosticFile::CameraState)
        strncpy_s(pendingSnapshot.data(), pendingSnapshot.size(), message, _TRUNCATE);
    else if (diagnosticCount < diagnosticLogs.size())
    {
        auto &entry = diagnosticLogs[(diagnosticRead + diagnosticCount++) % diagnosticLogs.size()];
        entry.file = destination;
        strncpy_s(entry.text.data(), entry.text.size(), message, _TRUNCATE);
    }
    ReleaseSRWLockExclusive(&diagnosticLock);
    WakeConditionVariable(&diagnosticReady);
}

void Log(const char *message)
{
    QueueDiagnostic(DiagnosticFile::NativeLog, message);
}

DWORD WINAPI RunDiagnostics(void *)
{
    for (;;)
    {
        DiagnosticMessage message;
        AcquireSRWLockExclusive(&diagnosticLock);
        while (!diagnosticCount && !pendingSnapshot[0])
            SleepConditionVariableSRW(&diagnosticReady, &diagnosticLock, INFINITE, 0);
        if (pendingSnapshot[0])
        {
            message = {DiagnosticFile::CameraState, pendingSnapshot};
            pendingSnapshot[0] = '\0';
        }
        else
        {
            message = diagnosticLogs[diagnosticRead];
            diagnosticRead = (diagnosticRead + 1) % diagnosticLogs.size();
            --diagnosticCount;
        }
        ReleaseSRWLockExclusive(&diagnosticLock);
        WriteDiagnostic(message.file, message.text.data());
    }
}

ULONGLONG FileTimeTicks(FILETIME time)
{
    return (static_cast<ULONGLONG>(time.dwHighDateTime) << 32) | time.dwLowDateTime;
}

enum class CameraState { Unavailable, Inactive, Active, Upright, Prone, Horse, HorseStockDither, NativeView };

constexpr unsigned firstWheelLeanBinding = 274;
constexpr unsigned wheelDirectionCount = 4;
constexpr unsigned lastLeanBinding = firstWheelLeanBinding + wheelDirectionCount - 1;
constexpr ULONGLONG wheelLeanHoldMs = 180;
alignas(8) volatile LONG64 wheelLeanUntil[wheelDirectionCount]{};

LRESULT CALLBACK ObserveLeanWheel(int code, WPARAM message, LPARAM event)
{
    if (code == HC_ACTION && (message == WM_MOUSEWHEEL || message == WM_MOUSEHWHEEL))
    {
        DWORD foreground = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &foreground);
        const auto *mouse = reinterpret_cast<const MSLLHOOKSTRUCT *>(event);
        const auto delta = static_cast<SHORT>(HIWORD(mouse->mouseData));
        if (foreground == GetCurrentProcessId() && delta != 0)
        {
            const size_t index = message == WM_MOUSEWHEEL ? (delta > 0 ? 0 : 1) : (delta < 0 ? 2 : 3);
            InterlockedExchange64(&wheelLeanUntil[index], GetTickCount64() + wheelLeanHoldMs);
        }
    }
    return CallNextHookEx(nullptr, code, message, event);
}

DWORD WINAPI ListenForLeanWheel(void *module)
{
    // Own a message pump without changing the game's Raw Input registration.
    const HHOOK hook = SetWindowsHookExW(WH_MOUSE_LL, ObserveLeanWheel, static_cast<HMODULE>(module), 0);
    if (!hook)
    {
        Log("Could not start mouse-wheel lean listener.\r\n");
        return 0;
    }
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0)
        DispatchMessageW(&message);
    UnhookWindowsHookEx(hook);
    return 0;
}

bool IsLeanKey(unsigned key)
{
    return key == 0 || key == VK_LBUTTON || key == VK_RBUTTON || key == VK_MBUTTON ||
        key == VK_XBUTTON1 || key == VK_XBUTTON2 || (key >= 8 && key <= 254) ||
        (key >= 256 && key <= lastLeanBinding && key != 266 && key != 267);
}

DWORD ReadLeanControllerButtons()
{
    DWORD buttons = 0;
    for (DWORD index = 0; index < XUSER_MAX_COUNT; ++index)
    {
        XINPUT_STATE state{};
        if (XInputGetState(index, &state) != ERROR_SUCCESS)
            continue;
        buttons |= state.Gamepad.wButtons & 0xF3FF;
        if (state.Gamepad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD)
            buttons |= 1u << 16;
        if (state.Gamepad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD)
            buttons |= 1u << 17;
    }
    return buttons;
}

bool IsLeanInputDown(unsigned key, DWORD controllerButtons, ULONGLONG now)
{
    if (key >= firstWheelLeanBinding)
        return key <= lastLeanBinding && now < static_cast<ULONGLONG>(
            InterlockedCompareExchange64(&wheelLeanUntil[key - firstWheelLeanBinding], 0, 0));
    if (key >= 256)
        return IsLeanKey(key) && (controllerButtons & (1u << (key - 256))) != 0;
    return key != 0 && (GetAsyncKeyState(static_cast<int>(key)) & 0x8000) != 0;
}

SRWLOCK publishedCameraLock = SRWLOCK_INIT;
CameraStateLine publishedCameraState{};
alignas(8) volatile LONG64 publishedCameraAt = 0;

bool IsPublishedCameraFresh() noexcept
{
    const auto stamp = static_cast<ULONGLONG>(InterlockedCompareExchange64(&publishedCameraAt, 0, 0));
    return stamp && GetTickCount64() - stamp <= 750;
}

void PublishCameraState(const char *line, size_t length)
{
    AcquireSRWLockExclusive(&publishedCameraLock);
    std::memcpy(publishedCameraState.data(), line, length);
    publishedCameraState[length] = '\0';
    InterlockedExchange64(&publishedCameraAt, static_cast<LONG64>(GetTickCount64()));
    ReleaseSRWLockExclusive(&publishedCameraLock);
}

bool CopyPublishedCameraState(CameraStateLine &line)
{
    AcquireSRWLockShared(&publishedCameraLock);
    const bool publishing = publishedCameraState[0] != '\0';
    if (publishing && IsPublishedCameraFresh())
        line = publishedCameraState;
    ReleaseSRWLockShared(&publishedCameraLock);
    return publishing;
}

bool ReadCameraStateFile(ULONGLONG sessionStart, CameraStateLine &line)
{
    HANDLE file = CreateFileW(L"FoxGlass-CharacterState.txt", GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    FILETIME modified;
    DWORD length;
    const bool read = GetFileTime(file, nullptr, nullptr, &modified) &&
        ReadFile(file, line.data(), static_cast<DWORD>(line.size() - 1), &length, nullptr);
    CloseHandle(file);
    if (!read)
        return false;

    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    const auto stamp = FileTimeTicks(modified);
    const auto current = FileTimeTicks(now);
    return stamp >= sessionStart && stamp <= current && current - stamp <= 7500000;
}

CameraState ReadCameraState(ULONGLONG sessionStart, int &playerType, unsigned &mouseSensitivity,
    LONG &cinematicCamera, LONG &hideSling, LONG &climbing, LONG &keepHolding, LONG &proneMode,
    bool &coverSticking, bool &traceCover, CameraStateLine &snapshot)
{
    CameraStateLine fileState{};
    const char *line = snapshot.data();
    if (!CopyPublishedCameraState(snapshot))
    {
        if (!ReadCameraStateFile(sessionStart, fileState))
            return CameraState::Unavailable;
        line = fileState.data();
    }
    if (!*line)
        return CameraState::Unavailable;

    const char *cinematicSetting = std::strstr(line, " cine=");
    int cinematicValue;
    if (cinematicSetting && sscanf_s(cinematicSetting, " cine=%d", &cinematicValue) == 1 &&
        (cinematicValue == 0 || cinematicValue == 1))
        cinematicCamera = cinematicValue;
    const char *slingSetting = std::strstr(line, " sling=");
    int slingValue;
    if (slingSetting && sscanf_s(slingSetting, " sling=%d", &slingValue) == 1 &&
        (slingValue == 0 || slingValue == 1))
        hideSling = slingValue;
    const char *climbSetting = std::strstr(line, " climb=");
    int climbValue;
    if (climbSetting && sscanf_s(climbSetting, " climb=%d", &climbValue) == 1 &&
        (climbValue == 0 || climbValue == 1))
        climbing = climbValue;

    coverSticking = std::strstr(line, " coverSticking=1 ") != nullptr;
    traceCover = std::strstr(line, " traceCover=1 ") != nullptr;

    if (std::strncmp(line, "off", 3) == 0 && (line[3] == '\0' || line[3] == ' '))
        return CameraState::Inactive;

    int mission, type, parts, camo, hand;
    char end;
    if (sscanf_s(line, "%d %d %d %d %d %c", &mission, &type, &parts, &camo, &hand,
        &end, 1u) != 6 || (end != '!' && end != 'P' && end != 'H' && end != 'M' && end != 'N'))
        return CameraState::Unavailable;
    if (type < 0 || type > 6)
        return CameraState::Unavailable;
    playerType = type;
    if (end == 'N')
        return CameraState::NativeView;
    const char *weaponPoseSetting = std::strstr(line, " wsp=");
    int weaponPoseValue = 0;
    if (weaponPoseSetting && sscanf_s(weaponPoseSetting, " wsp=%d", &weaponPoseValue) == 1)
        keepHolding = weaponPoseValue == 1;
    const char *mouseSetting = std::strstr(line, " mouse=");
    unsigned sensitivity;
    if (mouseSetting && sscanf_s(mouseSetting, " mouse=%u", &sensitivity) == 1 &&
        sensitivity >= 100 && sensitivity <= 2000)
        mouseSensitivity = sensitivity;
    if (end == 'P')
    {
        if (std::strstr(line, " aim custom anchor=dll"))
            proneMode = 2;
        else if (std::strstr(line, " roam custom anchor=dll"))
            proneMode = 1;
        return CameraState::Prone;
    }
    if (end == 'H')
        return CameraState::Horse;
    if (end == 'M')
        return CameraState::HorseStockDither;
    return std::strstr(line, " upright=1") ? CameraState::Upright : CameraState::Active;
}

BYTE *FindGameImage()
{
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH)
        return nullptr;
    const wchar_t *name = std::wcsrchr(path, L'\\');
    if (name == nullptr || _wcsicmp(name + 1, L"mgsvtpp.exe") != 0)
        return nullptr;

    auto *base = reinterpret_cast<BYTE *>(GetModuleHandleW(nullptr));
    auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        return nullptr;
    auto *pe = reinterpret_cast<const IMAGE_NT_HEADERS64 *>(base + dos->e_lfanew);
    if (pe->Signature != IMAGE_NT_SIGNATURE ||
        pe->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        pe->FileHeader.TimeDateStamp != gameTimestamp ||
        pe->OptionalHeader.SizeOfImage != gameImageSize)
        return nullptr;

    return base;
}

BYTE *FindEquipmentWriter(BYTE *base)
{
    BYTE *entry = base + equipmentWriterRva;
    constexpr BYTE padding[] = { 0xCC, 0xCC, 0xCC, 0xCC, 0xCC };
    if (std::memcmp(entry - sizeof(padding), padding, sizeof(padding)) != 0 ||
        std::memcmp(entry, equipmentWriter, sizeof(equipmentWriter)) != 0)
        return nullptr;
    return entry;
}

BYTE *AllocateNear(const BYTE *entry)
{
    SYSTEM_INFO system;
    GetSystemInfo(&system);
    const uintptr_t step = system.dwAllocationGranularity;
    const uintptr_t aligned = reinterpret_cast<uintptr_t>(entry) & ~(step - 1);
    for (uintptr_t delta = step; delta < 0x70000000; delta += step)
    {
        const uintptr_t addresses[] = { aligned + delta, aligned > delta ? aligned - delta : 0 };
        for (const uintptr_t address : addresses)
        {
            if (address == 0)
                continue;
            MEMORY_BASIC_INFORMATION page;
            if (VirtualQuery(reinterpret_cast<void *>(address), &page, sizeof(page)) == 0 ||
                page.State != MEM_FREE)
                continue;
            if (auto *allocated = VirtualAlloc(reinterpret_cast<void *>(address), system.dwPageSize,
                MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE))
                return static_cast<BYTE *>(allocated);
        }
    }
    return nullptr;
}

void SetJumpOffset(BYTE *displacement, const BYTE *nextInstruction, const BYTE *target)
{
    const auto offset = static_cast<int32_t>(
        reinterpret_cast<intptr_t>(target) - reinterpret_cast<intptr_t>(nextInstruction));
    std::memcpy(displacement, &offset, sizeof(offset));
}

struct CodePatch
{
    BYTE *target;
    const BYTE *expected;
    size_t expectedSize;
    const BYTE *replacement;
    size_t replacementSize;
};

void ReleasePatchThreads(const std::vector<HANDLE> &threads, size_t suspended)
{
    while (suspended)
        ResumeThread(threads[--suspended]);
    for (const auto thread : threads)
        CloseHandle(thread);
}

bool PatchCodeSafely(const CodePatch *patches, size_t count)
{
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
        return false;

    std::vector<HANDLE> threads;
    std::vector<DWORD> previous(count);
    THREADENTRY32 entry{};
    entry.dwSize = sizeof(entry);
    bool safe = true;
    const DWORD processId = GetCurrentProcessId();
    const DWORD currentThreadId = GetCurrentThreadId();
    if (Thread32First(snapshot, &entry))
    {
        do
        {
            if (entry.th32OwnerProcessID != processId || entry.th32ThreadID == currentThreadId)
                continue;
            HANDLE thread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT |
                THREAD_QUERY_INFORMATION, FALSE, entry.th32ThreadID);
            if (thread == nullptr)
            {
                if (GetLastError() == ERROR_INVALID_PARAMETER)
                    continue;
                safe = false;
                break;
            }
            threads.push_back(thread);
        } while (Thread32Next(snapshot, &entry));
    }
    else
        safe = false;
    CloseHandle(snapshot);
    size_t suspended = 0;
    for (const auto thread : threads)
    {
        if (!safe || SuspendThread(thread) == static_cast<DWORD>(-1))
        {
            safe = false;
            break;
        }
        ++suspended;
        CONTEXT context{};
        context.ContextFlags = CONTEXT_CONTROL;
        if (!GetThreadContext(thread, &context))
        {
            safe = false;
            break;
        }
        const uintptr_t instruction = static_cast<uintptr_t>(context.Rip);
        for (size_t i = 0; i < count; ++i)
        {
            const uintptr_t start = reinterpret_cast<uintptr_t>(patches[i].target);
            if (instruction >= start && instruction < start + patches[i].replacementSize)
            {
                safe = false;
                break;
            }
        }
    }
    if (!safe)
    {
        ReleasePatchThreads(threads, suspended);
        return false;
    }

    for (size_t i = 0; i < count; ++i)
    {
        if (std::memcmp(patches[i].target, patches[i].expected, patches[i].expectedSize) != 0)
        {
            ReleasePatchThreads(threads, suspended);
            return false;
        }
    }

    size_t protectedCount = 0;
    for (; protectedCount < count; ++protectedCount)
    {
        if (!VirtualProtect(patches[protectedCount].target, patches[protectedCount].replacementSize,
            PAGE_EXECUTE_READWRITE, &previous[protectedCount]))
            break;
    }
    if (protectedCount != count)
    {
        while (protectedCount > 0)
        {
            --protectedCount;
            DWORD ignored;
            VirtualProtect(patches[protectedCount].target, patches[protectedCount].replacementSize,
                previous[protectedCount], &ignored);
        }
        ReleasePatchThreads(threads, suspended);
        return false;
    }

    for (size_t i = 0; i < count; ++i)
    {
        std::memcpy(patches[i].target, patches[i].replacement, patches[i].replacementSize);
        FlushInstructionCache(GetCurrentProcess(), patches[i].target, patches[i].replacementSize);
    }
    for (size_t i = count; i > 0; --i)
    {
        DWORD ignored;
        VirtualProtect(patches[i - 1].target, patches[i - 1].replacementSize,
            previous[i - 1], &ignored);
    }
    ReleasePatchThreads(threads, suspended);
    return true;
}

void AppendBytes(std::vector<BYTE> &code, std::initializer_list<BYTE> bytes)
{
    code.insert(code.end(), bytes.begin(), bytes.end());
}

void AppendAddress(std::vector<BYTE> &code, uintptr_t address)
{
    for (unsigned shift = 0; shift < 64; shift += 8)
        code.push_back(static_cast<BYTE>((address >> shift) & 0xFF));
}

void AppendRelativeJump(std::vector<BYTE> &code, BYTE *relay, const BYTE *target)
{
    code.push_back(0xE9);
    const size_t displacement = code.size();
    code.resize(code.size() + sizeof(int32_t));
    SetJumpOffset(code.data() + displacement, relay + displacement + sizeof(int32_t), target);
}

void MakeRelativeJump(BYTE *patch, size_t patchSize, BYTE *site, BYTE *relay)
{
    std::memset(patch, 0x90, patchSize);
    patch[0] = 0xE9;
    SetJumpOffset(patch + 1, site + 5, relay);
}

bool MakeRelayExecutable(BYTE *relay, const std::vector<BYTE> &code)
{
    std::memcpy(relay, code.data(), code.size());
    DWORD previous;
    return VirtualProtect(relay, code.size(), PAGE_EXECUTE_READ, &previous) &&
        FlushInstructionCache(GetCurrentProcess(), relay, code.size());
}

constexpr DWORD localPlayerStatusIndexRva = 0x02BD3FD4;
constexpr DWORD playerStatusTableRva = 0x02BD3FF0;
constexpr DWORD playerStatusBankSize = 0xE00;
constexpr DWORD playerStatusStride = 0xE0;
constexpr DWORD coverStatusWordOffset = 0xC8;
constexpr DWORD carryStatusWordOffset = 0xD0;
constexpr DWORD carryStatusMask = 1u << 6; // PlayerStatus.CARRY (134)

constexpr DWORD automaticCoverRequestRva = 0x010C741D;
constexpr DWORD automaticCoverEpilogueRva = 0x010C743A;
volatile LONG automaticCoverBlocked = 0;
volatile LONG suppressAutomaticCover = 0;

bool InstallAutomaticCoverHook(BYTE *base)
{
    constexpr BYTE request[] = {0xC6, 0x43, 0x11, 0x01, 0xC6, 0x43, 0x16, 0x00};
    constexpr BYTE epilogue[] = {0x44, 0x0F, 0x28, 0x94, 0x24, 0xB0, 0x00, 0x00, 0x00};
    BYTE *site = base + automaticCoverRequestRva;
    BYTE *returnTo = base + automaticCoverEpilogueRva;
    if (std::memcmp(site, request, sizeof(request)) != 0 ||
        std::memcmp(returnTo, epilogue, sizeof(epilogue)) != 0)
        return false;

    BYTE *relay = AllocateNear(site);
    if (!relay)
        return false;

    std::vector<BYTE> code;
    AppendBytes(code, {0x9C, 0x50, 0x48, 0xB8});        // Save flags and RAX, then load the mode flag.
    AppendAddress(code, reinterpret_cast<uintptr_t>(&suppressAutomaticCover));
    AppendBytes(code, {0x83, 0x38, 0x00, 0x74, 0x00});  // Follow the stock request when suppression is idle.
    const size_t stockCamera = code.size() - 1;
    AppendBytes(code, {0x48, 0xB8});
    AppendAddress(code, reinterpret_cast<uintptr_t>(base + localPlayerStatusIndexRva));
    AppendBytes(code, {0x3B, 0x38, 0x75, 0x00});        // cmp edi,[rax] — native player index.
    const size_t otherPlayer = code.size() - 1;
    AppendBytes(code, {0x66, 0x83, 0x7B, 0x10, 0x00, 0x75, 0x00}); // Both current and pending actions must be clear.
    const size_t otherAction = code.size() - 1;

    AppendBytes(code, {0x48, 0xB8});
    AppendAddress(code, reinterpret_cast<uintptr_t>(&automaticCoverBlocked));
    AppendBytes(code, {0xC7, 0x00, 0x01, 0x00, 0x00, 0x00});
    // Reject the request while retaining the native XMM10 and stack restoration.
    AppendBytes(code, {0x58, 0x9D, 0xB0, 0x00});
    AppendRelativeJump(code, relay, returnTo);

    const size_t stock = code.size();
    code[stockCamera] = static_cast<BYTE>(stock - stockCamera - 1);
    code[otherPlayer] = static_cast<BYTE>(stock - otherPlayer - 1);
    code[otherAction] = static_cast<BYTE>(stock - otherAction - 1);
    AppendBytes(code, {0x58, 0x9D});
    code.insert(code.end(), std::begin(request), std::end(request));
    AppendRelativeJump(code, relay, site + sizeof(request));

    BYTE patch[sizeof(request)];
    MakeRelativeJump(patch, sizeof(patch), site, relay);
    const CodePatch hook{site, request, sizeof(request), patch, sizeof(patch)};
    if (MakeRelayExecutable(relay, code) && PatchCodeSafely(&hook, 1))
        return true;
    VirtualFree(relay, 0, MEM_RELEASE);
    return false;
}

struct CoverWriter
{
    DWORD rva;
    std::array<BYTE, 7> signature;
    size_t size;
    bool targetInR8;
};

// These four sites set status bits in the two player-status banks.
constexpr CoverWriter coverWriters[] = {
    {0x01E034F8, {0x09, 0x02, 0x41, 0x8B, 0x08}, 5, false},
    {0x01E03558, {0x09, 0x02, 0x41, 0x8B, 0x08}, 5, false},
    {0x01E0359E, {0x09, 0x02, 0x48, 0x83, 0xC4, 0x20}, 6, false},
    {0x01E035DB, {0x41, 0x09, 0x00, 0x48, 0x83, 0xC4, 0x20}, 7, true},
};
constexpr size_t coverWriterCount = sizeof(coverWriters) / sizeof(coverWriters[0]);
alignas(8) volatile LONG64 coverStatusTargets[2]{};
alignas(8) volatile LONG64 coverWriterReturns[coverWriterCount]{};

bool InstallCoverTraceHooks(BYTE *base)
{
    std::array<BYTE *, coverWriterCount> relays{};
    std::array<std::array<BYTE, 7>, coverWriterCount> patches{};
    std::array<CodePatch, coverWriterCount> hooks{};
    size_t prepared = 0;
    for (; prepared < coverWriterCount; ++prepared)
    {
        const auto &writer = coverWriters[prepared];
        BYTE *site = base + writer.rva;
        if (std::memcmp(site, writer.signature.data(), writer.size) != 0)
            break;
        BYTE *relay = AllocateNear(site);
        if (relay == nullptr)
            break;
        relays[prepared] = relay;

        std::vector<BYTE> code;
        AppendBytes(code, {0x9C, 0x41, 0x52, 0x41, 0x53}); // Save flags, R10 and R11.
        AppendBytes(code, {0xA9, 0x00, 0x00, 0x00, 0x04}); // Test the BEHIND bit.
        AppendBytes(code, {0x74, 0x00});
        const size_t unrelatedBit = code.size() - 1;
        AppendBytes(code, {0x49, 0xBA});
        AppendAddress(code, reinterpret_cast<uintptr_t>(&coverStatusTargets[0]));
        if (writer.targetInR8)
            AppendBytes(code, {0x4D, 0x3B, 0x02}); // cmp r8,[r10]
        else
            AppendBytes(code, {0x49, 0x3B, 0x12}); // cmp rdx,[r10]
        AppendBytes(code, {0x74, 0x00});
        const size_t firstBank = code.size() - 1;
        if (writer.targetInR8)
            AppendBytes(code, {0x4D, 0x3B, 0x42, 0x08}); // cmp r8,[r10+8]
        else
            AppendBytes(code, {0x49, 0x3B, 0x52, 0x08}); // cmp rdx,[r10+8]
        AppendBytes(code, {0x75, 0x00});
        const size_t unrelatedPlayer = code.size() - 1;
        const size_t record = code.size();
        if (writer.targetInR8)
            AppendBytes(code, {0x41, 0x85, 0x00}); // test [r8],eax
        else
            AppendBytes(code, {0x85, 0x02});       // test [rdx],eax
        AppendBytes(code, {0x75, 0x00});
        const size_t alreadyInCover = code.size() - 1;
        // The native frame uses 0x28 bytes and the relay saved 0x18 more.
        AppendBytes(code, {0x4C, 0x8B, 0x5C, 0x24, 0x40}); // mov r11,[rsp+40h]
        AppendBytes(code, {0x49, 0xBA});
        AppendAddress(code, reinterpret_cast<uintptr_t>(&coverWriterReturns[prepared]));
        AppendBytes(code, {0x4D, 0x87, 0x1A}); // Atomically publish the return address.
        const size_t restore = code.size();
        code[unrelatedBit] = static_cast<BYTE>(restore - unrelatedBit - 1);
        code[firstBank] = static_cast<BYTE>(record - firstBank - 1);
        code[unrelatedPlayer] = static_cast<BYTE>(restore - unrelatedPlayer - 1);
        code[alreadyInCover] = static_cast<BYTE>(restore - alreadyInCover - 1);
        AppendBytes(code, {0x41, 0x5B, 0x41, 0x5A, 0x9D});
        code.insert(code.end(), writer.signature.begin(), writer.signature.begin() + writer.size);
        AppendRelativeJump(code, relay, site + writer.size);
        if (!MakeRelayExecutable(relay, code))
            break;

        MakeRelativeJump(patches[prepared].data(), writer.size, site, relay);
        hooks[prepared] = {site, writer.signature.data(), writer.size, patches[prepared].data(), writer.size};
    }
    if (prepared == coverWriterCount && PatchCodeSafely(hooks.data(), hooks.size()))
        return true;
    for (BYTE *relay : relays)
        if (relay)
            VirtualFree(relay, 0, MEM_RELEASE);
    return false;
}

void UpdateCoverTrace(BYTE *base, bool enabled)
{
    static bool installed = false;
    static bool attempted = false;
    static std::array<std::vector<DWORD>, coverWriterCount> logged;
    if (!enabled)
    {
        if (attempted)
        {
            InterlockedExchange64(&coverStatusTargets[0], 0);
            InterlockedExchange64(&coverStatusTargets[1], 0);
            for (size_t i = 0; i < coverWriterCount; ++i)
            {
                InterlockedExchange64(&coverWriterReturns[i], 0);
                logged[i].clear();
            }
            attempted = false;
        }
        return;
    }
    if (!attempted)
    {
        attempted = true;
        if (!installed)
            installed = InstallCoverTraceHooks(base);
        Log(installed ? "Cover status writer trace armed.\r\n" : "Cover status writer trace signature or patch failed.\r\n");
    }
    if (!installed)
        return;

    const auto index = *reinterpret_cast<volatile const DWORD *>(base + localPlayerStatusIndexRva);
    const auto statusWord = index < 16
        ? reinterpret_cast<uintptr_t>(base + playerStatusTableRva + index * playerStatusStride + coverStatusWordOffset)
        : 0;
    InterlockedExchange64(&coverStatusTargets[0], statusWord);
    InterlockedExchange64(&coverStatusTargets[1], statusWord ? statusWord + playerStatusBankSize : 0);

    const auto image = reinterpret_cast<uintptr_t>(base);
    for (size_t i = 0; i < coverWriterCount; ++i)
    {
        const auto caller = static_cast<uintptr_t>(InterlockedExchange64(&coverWriterReturns[i], 0));
        if (caller < image || caller - image >= gameImageSize)
            continue;
        const auto rva = static_cast<DWORD>(caller - image);
        if (std::find(logged[i].begin(), logged[i].end(), rva) != logged[i].end())
            continue;
        logged[i].push_back(rva);
        char message[112];
        if (sprintf_s(message, "Cover BEHIND writer RVA 0x%08lX, caller return RVA 0x%08lX.\r\n",
            static_cast<unsigned long>(coverWriters[i].rva), static_cast<unsigned long>(rva)) > 0)
            Log(message);
    }
}

void NativeProneTick() noexcept;
void NativeProneManualModeChanged() noexcept;

bool InstallCameraTailCallback(BYTE *site, BYTE stackSize, void (*callback)() noexcept)
{
    const BYTE signature[] = {0x33, 0xC0, 0x48, 0x83, 0xC4, stackSize, 0xC3};
    if (std::memcmp(site, signature, sizeof(signature)) != 0)
        return false;
    BYTE *relay = AllocateNear(site);
    if (!relay)
        return false;
    // The game function still has its aligned Win64 call frame at this point.
    std::vector<BYTE> code{0x48, 0xB8};
    AppendAddress(code, reinterpret_cast<uintptr_t>(callback));
    AppendBytes(code, {0xFF, 0xD0});
    code.insert(code.end(), signature, signature + sizeof(signature));
    BYTE patch[sizeof(signature)];
    MakeRelativeJump(patch, sizeof(patch), site, relay);
    const CodePatch hook{site, signature, sizeof(signature), patch, sizeof(patch)};
    if (MakeRelayExecutable(relay, code) && PatchCodeSafely(&hook, 1))
        return true;
    VirtualFree(relay, 0, MEM_RELEASE);
    return false;
}

bool InstallProneOffsetReaders(BYTE *base)
{
    constexpr BYTE primary[] = {0x0F, 0x28, 0x9F, 0x40, 0x01, 0, 0};       // xmm3, [rdi+140h]
    constexpr BYTE alternate[] = {0x44, 0x0F, 0x28, 0x97, 0x40, 0x01, 0, 0};  // xmm10, [rdi+140h]
    constexpr BYTE target[] = {0x0F, 0x28, 0x93, 0x50, 0x01, 0, 0};        // xmm2, [rbx+150h]
    struct Reader
    {
        DWORD rva;
        const BYTE *signature;
        size_t size;
        BYTE registerModRm;
        bool xmm10;
        BYTE xmmLoadModRm;
    };
    const Reader readers[] = {
        {0x01121A0A, primary, sizeof(primary), 0x38, false, 0x18},
        {0x01121DEF, alternate, sizeof(alternate), 0x38, true, 0x10},
        {0x0111FA73, target, sizeof(target), 0x18, false, 0x10},
    };
    constexpr size_t count = sizeof(readers) / sizeof(readers[0]);
    std::array<BYTE *, count> relays{};
    std::array<std::array<BYTE, 8>, count> patches{};
    std::array<CodePatch, count> hooks{};
    bool ready = true;
    for (size_t i = 0; i < count && ready; ++i)
    {
        const auto &reader = readers[i];
        BYTE *site = base + reader.rva;
        if (std::memcmp(site, reader.signature, reader.size) != 0 || !(relays[i] = AllocateNear(site)))
        {
            ready = false;
            break;
        }
        BYTE *relay = relays[i];
        std::vector<BYTE> code{0x9C, 0x50, 0x48, 0xB8};                     // preserve flags and RAX
        AppendAddress(code, reinterpret_cast<uintptr_t>(&proneOffsetCamera));
        AppendBytes(code, {0x48, 0x39, reader.registerModRm, 0x75, 0});      // match the exact local camera
        const size_t stockBranch = code.size() - 1;
        AppendBytes(code, {0x83, static_cast<BYTE>(0xB8 | ((reader.registerModRm >> 3) & 7)),
            0x40, 0x03, 0, 0, nativeFirstPersonMode, 0x74, 0});
        const size_t nativeBranch = code.size() - 1;
        AppendBytes(code, {0x48, 0xB8});
        AppendAddress(code, reinterpret_cast<uintptr_t>(&proneOffsetReadHits));
        AppendBytes(code, {0xC7, 0x00, 0x01, 0, 0, 0});                     // report the first match
        AppendBytes(code, {0x48, 0xB8});
        AppendAddress(code, reinterpret_cast<uintptr_t>(base + aroundOffsetRva));
        if (reader.xmm10) code.push_back(0x44);
        AppendBytes(code, {0x0F, 0x28, reader.xmmLoadModRm, 0x58, 0x9D});   // load the mod offset, restore
        AppendRelativeJump(code, relay, site + reader.size);
        const size_t stock = code.size();
        AppendBytes(code, {0x58, 0x9D});
        code.insert(code.end(), reader.signature, reader.signature + reader.size);
        AppendRelativeJump(code, relay, site + reader.size);
        code[stockBranch] = static_cast<BYTE>(stock - stockBranch - 1);
        code[nativeBranch] = static_cast<BYTE>(stock - nativeBranch - 1);
        ready = MakeRelayExecutable(relay, code);
        MakeRelativeJump(patches[i].data(), reader.size, site, relay);
        hooks[i] = {site, reader.signature, reader.size, patches[i].data(), reader.size};
    }
    if (ready && PatchCodeSafely(hooks.data(), hooks.size()))
        return true;
    for (BYTE *relay : relays)
        if (relay) VirtualFree(relay, 0, MEM_RELEASE);
    return false;
}

bool InstallProneTargetDispatch(BYTE *site)
{
    constexpr BYTE signature[] = {
        0x4C, 0x8B, 0x44, 0x24, 0x78, 0x41, 0x0F, 0xB7, 0xD7, 0xFF, 0x50, 0x20,
    };
    if (std::memcmp(site, signature, sizeof(signature)) != 0)
        return false;
    BYTE *relay = AllocateNear(site);
    if (!relay)
        return false;
    constexpr size_t displacedSize = 9;
    std::vector<BYTE> code(signature, signature + displacedSize);
    // Older Lua builds still reach this site with an ordinary named request.
    // Only decode the reserved time range when that name did not resolve.
    AppendBytes(code, {0x9C, 0x50, 0x81, 0xFA, 0xFF, 0xFF, 0, 0, 0x75, 0});
    const size_t validNameBranch = code.size() - 1;
    AppendBytes(code, {0x8B, 0x44, 0x24, 0x5C});            // time field at original rsp+4Ch
    AppendBytes(code, {0x2D, 0, 0, 0x80, 0x49});            // subtract float bits for 1048576
    AppendBytes(code, {0x3D, 0xF0, 0xFF, 0x07, 0, 0x77, 0}); // only token values for IDs 0..FFFE
    const size_t rangeBranch = code.size() - 1;
    AppendBytes(code, {0xA8, 0x07, 0x75, 0});               // each integer input is eight float bit steps
    const size_t alignmentBranch = code.size() - 1;
    AppendBytes(code, {0xC1, 0xE8, 0x03, 0x8B, 0xD0});     // decode the actual game-object ID into EDX
    AppendBytes(code, {0xC7, 0x44, 0x24, 0x5C, 0, 0, 0x61, 0x45}); // restore 3600-second duration
    const size_t record = code.size();
    for (const size_t branch : {validNameBranch, rangeBranch, alignmentBranch})
        code[branch] = static_cast<BYTE>(record - branch - 1);
    AppendBytes(code, {0x48, 0xB8});
    AppendAddress(code, reinterpret_cast<uintptr_t>(&proneTargetId));
    AppendBytes(code, {0x89, 0x10, 0x58, 0x9D}); // record ID, then restore the stock call target and flags
    AppendRelativeJump(code, relay, site + displacedSize);
    BYTE patch[displacedSize];
    MakeRelativeJump(patch, sizeof(patch), site, relay);
    const CodePatch hook{site, signature, sizeof(signature), patch, sizeof(patch)};
    if (MakeRelayExecutable(relay, code) && PatchCodeSafely(&hook, 1))
        return true;
    VirtualFree(relay, 0, MEM_RELEASE);
    return false;
}

bool InstallWeaponPoseHooks(BYTE *base)
{
    constexpr BYTE captureSignature[] = {
        0xFF, 0x81, 0xB8, 0x03, 0, 0, 0xF3, 0xC3, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC,
    };
    constexpr BYTE writerSignature[] = {
        0xF3, 0x0F, 0x11, 0x02, 0x80, 0x4A, 0x11, 0x01, 0x0F, 0xB6, 0x42, 0x11,
        0x83, 0xE0, 0x01, 0xC3, 0xF3, 0x48, 0x0F, 0x2C, 0x02, 0x41, 0x8B, 0x08,
    };
    BYTE *capture = base + weaponPoseCaptureRva;
    BYTE *writer = base + weaponPoseWriterRva;
    if (std::memcmp(capture, captureSignature, sizeof(captureSignature)) != 0 ||
        std::memcmp(writer, writerSignature, sizeof(writerSignature)) != 0)
        return false;

    BYTE *captureRelay = AllocateNear(capture);
    BYTE *writerRelay = AllocateNear(writer);
    bool installed = false;
    if (captureRelay && writerRelay)
    {
        std::vector<BYTE> captureCode;
        AppendBytes(captureCode, {0xFF, 0x81, 0xB8, 0x03, 0, 0, 0x50, 0x52}); // stock inc; save RAX/RDX
        AppendBytes(captureCode, {0x48, 0xB8});
        AppendAddress(captureCode, reinterpret_cast<uintptr_t>(&weaponPoseCandidate));
        AppendBytes(captureCode, {0x48, 0x8D, 0x91, 0x98, 0x0D, 0, 0}); // RCX + 0x3B8 + 0x9E0
        AppendBytes(captureCode, {0x48, 0x89, 0x10, 0x5A, 0x58, 0xF3, 0xC3});

        std::vector<BYTE> writerCode;
        AppendBytes(writerCode, {0x9C, 0x50, 0x48, 0xB8});
        AppendAddress(writerCode, reinterpret_cast<uintptr_t>(&weaponPoseCandidate));
        AppendBytes(writerCode, {0x48, 0x39, 0x10, 0x75, 0}); // try the trainer's context check if the helper disagrees
        const size_t fallbackBranch = writerCode.size() - 1;
        AppendBytes(writerCode, {0x48, 0xB8});
        AppendAddress(writerCode, reinterpret_cast<uintptr_t>(&weaponPoseConfirmed));
        AppendBytes(writerCode, {0x48, 0x89, 0x10});
        AppendBytes(writerCode, {0xEB, 0});
        const size_t controlBranch = writerCode.size() - 1;

        const size_t fallback = writerCode.size();
        std::vector<size_t> stockBranches;
        // The context lives before the value. Keep these reads within its page.
        AppendBytes(writerCode, {0x8B, 0xC2, 0x25, 0xFF, 0x0F, 0, 0, 0x83, 0xF8, 0x10, 0x72, 0});
        stockBranches.push_back(writerCode.size() - 1);
        const auto checkContext = [&](BYTE offset, DWORD value)
        {
            AppendBytes(writerCode, {0x81, 0x7A, offset});
            for (unsigned shift = 0; shift < 32; shift += 8)
                writerCode.push_back(static_cast<BYTE>(value >> shift));
            AppendBytes(writerCode, {0x75, 0});
            stockBranches.push_back(writerCode.size() - 1);
        };
        checkContext(0xF0, 0x192);
        checkContext(0xF4, 0x49311);
        checkContext(0xF8, 0x176);
        checkContext(0xFC, 0x689CDEAD);
        AppendBytes(writerCode, {0x48, 0xB8});
        AppendAddress(writerCode, reinterpret_cast<uintptr_t>(&weaponPoseFallback));
        AppendBytes(writerCode, {0x48, 0x89, 0x10});

        const size_t control = writerCode.size();
        AppendBytes(writerCode, {0x48, 0xB8});
        AppendAddress(writerCode, reinterpret_cast<uintptr_t>(&weaponPoseControlled));
        AppendBytes(writerCode, {0x48, 0x39, 0x10, 0x74, 0}); // override only the controlled value
        const size_t raisedBranch = writerCode.size() - 1;
        const size_t stock = writerCode.size();
        AppendBytes(writerCode, {0x58, 0x9D, 0xF3, 0x0F, 0x11, 0x02, 0x80, 0x4A, 0x11, 0x01});
        AppendRelativeJump(writerCode, writerRelay, writer + 8);
        const size_t raised = writerCode.size();
        AppendBytes(writerCode, {0x58, 0x9D, 0xC7, 0x02, 0, 0, 0x80, 0x3F, 0x80, 0x4A, 0x11, 0x01});
        AppendRelativeJump(writerCode, writerRelay, writer + 8);
        writerCode[fallbackBranch] = static_cast<BYTE>(fallback - fallbackBranch - 1);
        writerCode[controlBranch] = static_cast<BYTE>(control - controlBranch - 1);
        for (const size_t branch : stockBranches)
            writerCode[branch] = static_cast<BYTE>(stock - branch - 1);
        writerCode[raisedBranch] = static_cast<BYTE>(raised - raisedBranch - 1);

        if (MakeRelayExecutable(captureRelay, captureCode) && MakeRelayExecutable(writerRelay, writerCode))
        {
            BYTE capturePatch[8], writerPatch[8];
            MakeRelativeJump(capturePatch, sizeof(capturePatch), capture, captureRelay);
            MakeRelativeJump(writerPatch, sizeof(writerPatch), writer, writerRelay);
            const CodePatch hooks[] = {
                {capture, captureSignature, sizeof(captureSignature), capturePatch, sizeof(capturePatch)},
                {writer, writerSignature, sizeof(writerSignature), writerPatch, sizeof(writerPatch)},
            };
            installed = PatchCodeSafely(hooks, sizeof(hooks) / sizeof(hooks[0]));
        }
    }
    if (!installed)
    {
        if (captureRelay) VirtualFree(captureRelay, 0, MEM_RELEASE);
        if (writerRelay) VirtualFree(writerRelay, 0, MEM_RELEASE);
    }
    return installed;
}

bool InstallCutInHooks(BYTE *base)
{
    constexpr BYTE firstSignature[] = {
        0x0F, 0x28, 0x00, 0x0F, 0x29, 0x45, 0x00
    };
    constexpr BYTE secondSignature[] = {
        0x41, 0x0F, 0x29, 0x04, 0x2C, 0xEB, 0x27
    };
    BYTE *first = base + cutInFirstBlockRva;
    BYTE *second = base + cutInSecondBlockRva;
    if (std::memcmp(first, firstSignature, sizeof(firstSignature)) != 0 ||
        std::memcmp(second, secondSignature, sizeof(secondSignature)) != 0)
        return false;

    BYTE *firstRelay = AllocateNear(first);
    BYTE *secondRelay = AllocateNear(second);
    if (firstRelay == nullptr || secondRelay == nullptr)
    {
        if (firstRelay) VirtualFree(firstRelay, 0, MEM_RELEASE);
        if (secondRelay) VirtualFree(secondRelay, 0, MEM_RELEASE);
        return false;
    }

    std::vector<BYTE> firstCode;
    // The following instruction at 1E1AE63 is also a branch target.
    AppendBytes(firstCode, {0x0F, 0x28, 0x00, 0x9C, 0x50});   // stock load; save flags and RAX
    AppendBytes(firstCode, {0x48, 0xB8});
    AppendAddress(firstCode, reinterpret_cast<uintptr_t>(&cutInCameraAddress));
    AppendBytes(firstCode, {0x48, 0x89, 0x28});                 // mov [rax],rbp
    AppendBytes(firstCode, {0x48, 0xB8});
    AppendAddress(firstCode, reinterpret_cast<uintptr_t>(&disableCinematicCamera));
    AppendBytes(firstCode, {0x83, 0x38, 0x00, 0x74, 0x03});    // cmp flag,0; je stock
    AppendBytes(firstCode, {0x0F, 0x57, 0xC0});                // xorps xmm0,xmm0
    AppendBytes(firstCode, {0x58, 0x9D});                      // restore RAX and flags
    AppendBytes(firstCode, {0x0F, 0x29, 0x45, 0x00});          // stock store
    AppendRelativeJump(firstCode, firstRelay, first + sizeof(firstSignature));

    std::vector<BYTE> secondCode;
    AppendBytes(secondCode, {0x9C, 0x50, 0x52});               // save flags, RAX and RDX
    AppendBytes(secondCode, {0x48, 0xB8});
    AppendAddress(secondCode, reinterpret_cast<uintptr_t>(&disableCinematicCamera));
    AppendBytes(secondCode, {0x83, 0x38, 0x00, 0x74, 0x00});
    const size_t flagBranch = secondCode.size() - 1;
    AppendBytes(secondCode, {0x49, 0x8D, 0x04, 0x2C});         // lea rax,[r12+rbp]
    AppendBytes(secondCode, {0x48, 0xBA});
    AppendAddress(secondCode, reinterpret_cast<uintptr_t>(&cutInCameraAddress));
    AppendBytes(secondCode, {0x48, 0x8B, 0x12});               // mov rdx,[rdx]
    AppendBytes(secondCode, {0x48, 0x85, 0xD2, 0x74, 0x00});  // test rdx,rdx; jz stock
    const size_t pointerBranch = secondCode.size() - 1;
    AppendBytes(secondCode, {0x48, 0x83, 0xC2, 0x20});         // add rdx,20h
    AppendBytes(secondCode, {0x48, 0x39, 0xD0});               // cmp rax,rdx
    AppendBytes(secondCode, {0x0F, 0x85, 0, 0, 0, 0});         // jne stock
    const size_t targetBranch = secondCode.size() - sizeof(int32_t);
    AppendBytes(secondCode, {0x48, 0x83, 0xEC, 0x20});         // save xmm15
    AppendBytes(secondCode, {0xF3, 0x44, 0x0F, 0x7F, 0x3C, 0x24});
    AppendBytes(secondCode, {0x45, 0x0F, 0xEF, 0xFF});
    AppendBytes(secondCode, {0x45, 0x0F, 0x29, 0x3C, 0x2C});  // zero [r12+rbp]
    AppendBytes(secondCode, {0xF3, 0x44, 0x0F, 0x6F, 0x3C, 0x24});
    AppendBytes(secondCode, {0x48, 0x83, 0xC4, 0x20});
    AppendBytes(secondCode, {0x5A, 0x58, 0x9D});
    AppendRelativeJump(secondCode, secondRelay, second + 5);
    const size_t stock = secondCode.size();
    AppendBytes(secondCode, {0x5A, 0x58, 0x9D});
    AppendBytes(secondCode, {0x41, 0x0F, 0x29, 0x04, 0x2C});  // original store
    AppendRelativeJump(secondCode, secondRelay, second + 5);
    secondCode[flagBranch] = static_cast<BYTE>(stock - (flagBranch + 1));
    secondCode[pointerBranch] = static_cast<BYTE>(stock - (pointerBranch + 1));
    SetJumpOffset(secondCode.data() + targetBranch, secondRelay + targetBranch + sizeof(int32_t),
        secondRelay + stock);

    if (!MakeRelayExecutable(firstRelay, firstCode) || !MakeRelayExecutable(secondRelay, secondCode))
    {
        VirtualFree(firstRelay, 0, MEM_RELEASE);
        VirtualFree(secondRelay, 0, MEM_RELEASE);
        return false;
    }

    BYTE firstPatch[sizeof(firstSignature)];
    BYTE secondPatch[5];
    MakeRelativeJump(firstPatch, sizeof(firstPatch), first, firstRelay);
    MakeRelativeJump(secondPatch, sizeof(secondPatch), second, secondRelay);
    const CodePatch hooks[] = {
        {second, secondSignature, sizeof(secondSignature), secondPatch, sizeof(secondPatch)},
        {first, firstSignature, sizeof(firstSignature), firstPatch, sizeof(firstPatch)},
    };
    if (!PatchCodeSafely(hooks, sizeof(hooks) / sizeof(hooks[0])))
    {
        VirtualFree(firstRelay, 0, MEM_RELEASE);
        VirtualFree(secondRelay, 0, MEM_RELEASE);
        return false;
    }
    return true;
}

float ReadStockWeaponOpacity(void *object)
{
    const auto *opacity = reinterpret_cast<const volatile float *>(
        static_cast<const BYTE *>(object) + 0x1B8);
    return *opacity;
}

void SetWeaponMeshes(WeaponMeshes &destination, const WeaponMeshes &models)
{
    AcquireSRWLockExclusive(&weaponMeshLock);
    destination = models;
    ReleaseSRWLockExclusive(&weaponMeshLock);
}

bool HasWeaponMesh(const WeaponMeshes &models, const void *object)
{
    const auto model = reinterpret_cast<uintptr_t>(object);
    AcquireSRWLockShared(&weaponMeshLock);
    const bool found = model && std::find(models.begin(), models.end(), model) != models.end();
    ReleaseSRWLockShared(&weaponMeshLock);
    return found;
}

bool IsAim14OpacityAllowed(SHORT value)
{
    switch (value)
    {
    case 7: case 11: case 12: case 13: case 14: case 15:
    case 16: case 17: case 19: case 20: case 99: case 121:
        return true;
    default:
        return false;
    }
}

bool IsLocalNativeAim() noexcept;

bool ShouldHideSlungPrimary(BYTE ready)
{
    if (InterlockedCompareExchange(&showSlungPrimaryWhileAiming, 0, 0) || IsLocalNativeAim())
        return false;
    return ready != 1 || !IsAim14OpacityAllowed(InterlockedCompareExchange16(&currentAim14Value, 0, 0));
}

bool SlungPrimaryOverrideActive()
{
    return InterlockedCompareExchange(&hideSlungPrimary, 0, 0) != 0 &&
        InterlockedCompareExchange(&hideSlingHooksReady, 0, 0) != 0;
}

float WeaponOpacityHook(void *object)
{
    if (SlungPrimaryOverrideActive() && HasWeaponMesh(slungWeaponMeshes, object))
        return ShouldHideSlungPrimary(currentWeaponReadyValue) ? -2.0f : 2.0f;
    return ReadStockWeaponOpacity(object);
}

void WriteEquipmentOpacity(void *equipment, unsigned slot, float stockOpacity)
{
    // Share the getter's selection so full-opacity equipment writes cannot
    // make the hidden slung weapon draw again.
    auto *object = (*reinterpret_cast<BYTE ***>(static_cast<BYTE *>(equipment) + 0x58))[slot];
    auto *opacity = reinterpret_cast<float *>(object + 0x1B8);
    if (SlungPrimaryOverrideActive() && HasWeaponMesh(slungWeaponMeshes, object) &&
        ShouldHideSlungPrimary(currentWeaponReadyValue))
    {
        *opacity = 0.0f;
        return;
    }
    *opacity = InterlockedCompareExchange(&customCameraEnabled, 0, 0) != 0 ? 1.0f : stockOpacity;
}

bool InstallAim14Capture(BYTE *block)
{
    constexpr BYTE signature[] = {
        0x66, 0x89, 0x04, 0x69, 0x44, 0x8B, 0x86, 0xAC, 0x02, 0x00, 0x00
    };
    if (std::memcmp(block, signature, sizeof(signature)) != 0)
        return false;
    BYTE *relay = AllocateNear(block);
    if (relay == nullptr)
        return false;

    std::vector<BYTE> code;
    AppendBytes(code, {0x66, 0xA3});                           // capture current AX aim state
    AppendAddress(code, reinterpret_cast<uintptr_t>(&currentAim14Value));
    AppendBytes(code, {0x66, 0x89, 0x04, 0x69, 0x44, 0x8B, 0x86, 0xAC, 0x02, 0x00, 0x00});
    AppendRelativeJump(code, relay, block + sizeof(signature));
    if (!MakeRelayExecutable(relay, code))
    {
        VirtualFree(relay, 0, MEM_RELEASE);
        return false;
    }

    BYTE patch[sizeof(signature)];
    MakeRelativeJump(patch, sizeof(patch), block, relay);
    const CodePatch hook{block, signature, sizeof(signature), patch, sizeof(patch)};
    if (!PatchCodeSafely(&hook, 1))
    {
        VirtualFree(relay, 0, MEM_RELEASE);
        return false;
    }
    return true;
}

bool InstallWeaponReadyCapture(BYTE *block)
{
    constexpr BYTE signature[] = {0x08, 0x47, 0x36, 0x45, 0x33, 0xFF};
    if (std::memcmp(block, signature, sizeof(signature)) != 0)
        return false;
    BYTE *relay = AllocateNear(block);
    if (relay == nullptr)
        return false;

    std::vector<BYTE> code;
    AppendBytes(code, {0x50, 0x8A, 0x47, 0x36, 0xA2});          // capture ready byte without changing RAX
    AppendAddress(code, reinterpret_cast<uintptr_t>(&currentWeaponReadyValue));
    AppendBytes(code, {0x58, 0x08, 0x47, 0x36, 0x45, 0x33, 0xFF});
    AppendRelativeJump(code, relay, block + sizeof(signature));
    if (!MakeRelayExecutable(relay, code))
    {
        VirtualFree(relay, 0, MEM_RELEASE);
        return false;
    }

    BYTE patch[sizeof(signature)];
    MakeRelativeJump(patch, sizeof(patch), block, relay);
    const CodePatch hook{block, signature, sizeof(signature), patch, sizeof(patch)};
    if (!PatchCodeSafely(&hook, 1))
    {
        VirtualFree(relay, 0, MEM_RELEASE);
        return false;
    }
    return true;
}

bool InstallWeaponOpacityHook(BYTE *block)
{
    constexpr BYTE signature[] = {
        0xF3, 0x0F, 0x10, 0x81, 0xB8, 0x01, 0x00, 0x00, 0xC3
    };
    if (std::memcmp(block, signature, sizeof(signature)) != 0)
        return false;
    BYTE *relay = AllocateNear(block);
    if (relay == nullptr)
        return false;

    std::vector<BYTE> code;
    AppendBytes(code, {0x48, 0xB8});
    AppendAddress(code, reinterpret_cast<uintptr_t>(&WeaponOpacityHook));
    AppendBytes(code, {0xFF, 0xE0});                           // tail-call the stock-ABI helper
    if (!MakeRelayExecutable(relay, code))
    {
        VirtualFree(relay, 0, MEM_RELEASE);
        return false;
    }

    BYTE patch[8];
    MakeRelativeJump(patch, sizeof(patch), block, relay);
    const CodePatch hook{block, signature, sizeof(signature), patch, sizeof(patch)};
    if (!PatchCodeSafely(&hook, 1))
    {
        VirtualFree(relay, 0, MEM_RELEASE);
        return false;
    }
    return true;
}

bool InstallSlingWeaponHooks(BYTE *base)
{
    const bool aimInstalled = InstallAim14Capture(base + aim14StatusBlockRva);
    const bool readyInstalled = InstallWeaponReadyCapture(base + weaponReadyStatusBlockRva);
    const bool opacityInstalled = InstallWeaponOpacityHook(base + weaponDitherGetterRva);
    const bool installed = aimInstalled && readyInstalled && opacityInstalled;
    InterlockedExchange(&hideSlingHooksReady, installed ? 1 : 0);
    return installed;
}

bool InstallClimbCameraHook(BYTE *block)
{
    constexpr BYTE signature[] = {
        0x66, 0x89, 0x04, 0x79, 0x48, 0x8B, 0x46, 0xD8
    };
    if (std::memcmp(block, signature, sizeof(signature)) != 0)
        return false;
    BYTE *relay = AllocateNear(block);
    if (relay == nullptr)
        return false;

    std::vector<BYTE> code;
    AppendBytes(code, {0x9C, 0x50});                           // preserve flags and original AX
    AppendBytes(code, {0x48, 0xB8});
    AppendAddress(code, reinterpret_cast<uintptr_t>(&climbCameraCorrection));
    AppendBytes(code, {0x83, 0x38, 0x00, 0x74, 0x00});        // stock unless the IH climb state is active
    const size_t stockBranch = code.size() - 1;
    AppendBytes(code, {0x58, 0x9D});
    AppendBytes(code, {0x66, 0xB8, 0x68, 0x00});              // mov ax,68h (104)
    AppendBytes(code, {0x66, 0x89, 0x04, 0x79});              // mov [rcx+rdi*2],ax
    AppendBytes(code, {0x48, 0x8B, 0x46, 0xD8});              // mov rax,[rsi-28h]
    AppendRelativeJump(code, relay, block + sizeof(signature));
    const size_t stock = code.size();
    AppendBytes(code, {0x58, 0x9D});
    AppendBytes(code, {0x66, 0x89, 0x04, 0x79, 0x48, 0x8B, 0x46, 0xD8});
    AppendRelativeJump(code, relay, block + sizeof(signature));
    code[stockBranch] = static_cast<BYTE>(stock - (stockBranch + 1));
    if (!MakeRelayExecutable(relay, code))
    {
        VirtualFree(relay, 0, MEM_RELEASE);
        return false;
    }

    BYTE patch[sizeof(signature)];
    MakeRelativeJump(patch, sizeof(patch), block, relay);
    const CodePatch hook{block, signature, sizeof(signature), patch, sizeof(patch)};
    if (!PatchCodeSafely(&hook, 1))
    {
        VirtualFree(relay, 0, MEM_RELEASE);
        return false;
    }
    return true;
}

bool InstallClimbCameraHooks(BYTE *base)
{
    const bool first = InstallClimbCameraHook(base + climbCameraFirstBlockRva);
    const bool second = InstallClimbCameraHook(base + climbCameraSecondBlockRva);
    return first && second;
}

bool ReadGameMemory(uintptr_t address, void *buffer, size_t size)
{
    SIZE_T read = 0;
    return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void *>(address),
        buffer, size, &read) != FALSE && read == size;
}

bool WriteGameMemory(uintptr_t address, const void *buffer, size_t size)
{
    SIZE_T written = 0;
    return WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<void *>(address),
        buffer, size, &written) != FALSE && written == size;
}

struct NativeProneCamera
{
    BYTE *player = nullptr;
    BYTE *camera = nullptr;
    BYTE *anchor = nullptr;
    bool shoulder = false;
    std::array<float, 4> stockOffset{}, stockTargetOffset{}, appliedOffset{};
    std::array<float, 2> stockDistance{};
    float appliedDistance = 0.0f;
};

NativeProneCamera nativeProneCamera{};

template <class T>
T &NativeField(BYTE *object, size_t offset)
{
    return *reinterpret_cast<T *>(object + offset);
}

template <class T>
T ReadModelField(uintptr_t object, size_t offset)
{
    T value{};
    if (!object || !ReadGameMemory(object + offset, &value, sizeof(value)))
        return {};
    return value;
}

struct WeaponRegistry
{
    uintptr_t entries = 0;
    DWORD count = 0;
};

WeaponRegistry ReadWeaponRegistry(BYTE *image, uintptr_t models)
{
    const auto equipment = ReadModelField<uintptr_t>(models, 0x78);
    const auto registry = ReadModelField<std::array<uintptr_t, 3>>(equipment, 0);
    if (registry[0] != reinterpret_cast<uintptr_t>(image) + 0x02215C78)
        return {};
    return {registry[1], static_cast<DWORD>(registry[2])};
}

WeaponRegistry ReadLocalWeaponRegistry(BYTE *image)
{
    const auto player = NativeField<uintptr_t>(image, localPlayerPointerRva);
    const auto actor = ReadModelField<uintptr_t>(player, 0x58);
    return ReadWeaponRegistry(image, ReadModelField<uintptr_t>(actor, 0x618));
}

uintptr_t ReadWeaponMesh(uintptr_t slot)
{
    return ReadModelField<uintptr_t>(ReadModelField<uintptr_t>(slot, 0), 0x40);
}

WeaponMeshes ReadWeaponMeshes(const WeaponRegistry &registry, size_t first)
{
    WeaponMeshes models{};
    if (!registry.entries || first >= registry.count)
        return models;
    WeaponMeshes slots{};
    const auto count = (std::min)(slots.size(), registry.count - first);
    if (!ReadGameMemory(registry.entries + first * sizeof(uintptr_t), slots.data(), count * sizeof(uintptr_t)))
        return models;
    std::transform(slots.begin(), slots.end(), models.begin(),
        [](uintptr_t slot) { return ReadWeaponMesh(slot); });
    return models;
}

constexpr size_t slungReceiverSlot = weaponMeshCount;
void RefreshSlungWeaponMeshes(BYTE *image)
{
    WeaponMeshes meshes{};
    if (NativeField<LONG>(image, primaryBackWeaponIdRva))
        meshes = ReadWeaponMeshes(ReadLocalWeaponRegistry(image), slungReceiverSlot);
    SetWeaponMeshes(slungWeaponMeshes, meshes);
}

constexpr DWORD headMeshGroup = 0xA9E88501;
alignas(8) volatile LONG64 hiddenFaceModel = 0;
constexpr DWORD chestMeshGroup = 0x1A166B34;
constexpr DWORD armMeshGroup = 0x4E74FD8C;
constexpr BYTE meshDrawMask = 0x0C;
constexpr DWORD visibilityServiceRva = 0x029E5A40;
constexpr DWORD visibilityMethodRva = 0x00216570;
constexpr BYTE visibilitySignature[] = {0x4C, 0x89, 0x44, 0x24, 0x18, 0x53, 0x48, 0x83, 0xEC, 0x20};

void SetModelGroupVisibility(BYTE *image, uintptr_t mesh, DWORD group, BYTE drawFlags)
{
    using SetGroupVisibility = void (*)(void *, const uintptr_t *, uint64_t, bool, bool);
    const uintptr_t model[4] = {mesh, 0, 0, 0};
    const auto setVisibility = reinterpret_cast<SetGroupVisibility>(image + visibilityMethodRva);
    setVisibility(image + visibilityServiceRva, model, group, (drawFlags & 4) != 0, (drawFlags & 8) != 0);
}

struct AttachedFaceGroup
{
    uintptr_t mesh = 0;
    uintptr_t drawFlags = 0;
};

struct MeshGroupFields
{
    uintptr_t flags;
    uintptr_t reserved;
    uintptr_t table;
    BYTE padding[0x60];
    WORD count;
};
static_assert(offsetof(MeshGroupFields, count) == 0x78);

uintptr_t FindPlayerModels(BYTE *image)
{
    const auto base = reinterpret_cast<uintptr_t>(image);
    const auto player = ReadModelField<uintptr_t>(base, localPlayerPointerRva);
    const auto actor = ReadModelField<uintptr_t>(player, 0x58);
    const auto models = ReadModelField<uintptr_t>(actor, 0x618);
    static uintptr_t validatedActor = 0, validatedModels = 0;
    if (actor && models && actor == validatedActor && models == validatedModels)
        return models;
    validatedActor = validatedModels = 0;
    if (ReadModelField<uintptr_t>(actor, 0) != base + 0x02295210 ||
        ReadModelField<uintptr_t>(models, 0) != base + 0x022EA550)
        return 0;
    validatedActor = actor;
    validatedModels = models;
    return models;
}

uintptr_t FindPlayerFaceModel(BYTE *image, uintptr_t models)
{
    const auto base = reinterpret_cast<uintptr_t>(image);
    const auto entry = ReadModelField<uintptr_t>(models, 0x260);
    const auto attachment = ReadModelField<uintptr_t>(entry, 0x88);
    // This attachment connects the player body's model to the active face model.
    const auto pair = ReadModelField<std::array<uintptr_t, 2>>(attachment, 0x18);
    const auto body = pair[0];
    const auto face = pair[1];
    static uintptr_t validatedAttachment = 0;
    static std::array<uintptr_t, 2> validatedPair{};
    if (face && attachment == validatedAttachment && pair == validatedPair)
        return face;
    validatedAttachment = 0;
    if (!face || face == body ||
        ReadModelField<uintptr_t>(attachment, 0) != base + 0x02156A88 ||
        ReadModelField<uintptr_t>(body, 0) != base + 0x020F4D90 ||
        ReadModelField<uintptr_t>(face, 0) != base + 0x020F4D90)
        return 0;
    validatedAttachment = attachment;
    validatedPair = pair;
    return face;
}

void UpdateMeshGroupVisibility(BYTE *image, DWORD groupId, AttachedFaceGroup group, bool hide,
    AttachedFaceGroup &hidden, BYTE &savedDrawFlags)
{
    if (!group.mesh || !group.drawFlags)
        return;
    if (group.mesh != hidden.mesh || group.drawFlags != hidden.drawFlags)
        hidden = {};
    if (!hide && !hidden.mesh)
        return;

    BYTE drawFlags;
    if (!ReadGameMemory(group.drawFlags, &drawFlags, sizeof(drawFlags)))
        return;
    drawFlags &= meshDrawMask;
    if (hide && !hidden.mesh)
    {
        savedDrawFlags = drawFlags;
        hidden = group;
    }
    const BYTE desired = hide ? 0 : savedDrawFlags;
    if (drawFlags != desired)
        SetModelGroupVisibility(image, group.mesh, groupId, desired);
    if (!hide)
        hidden = {};
}

// Fixed-size records from the Phantom Pain FMDL metadata directory.
struct FmdlSection
{
    WORD id;
    WORD count;
    DWORD offset;
};
static_assert(sizeof(FmdlSection) == 8);

template<class T>
T FmdlField(const std::vector<BYTE> &metadata, size_t offset)
{
    T field;
    std::memcpy(&field, metadata.data() + offset, sizeof(field));
    return field;
}

constexpr std::array<size_t, 0x17> fmdlSectionStrides = {
    48, 8, 32, 48, 0, 68, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8
};
using FmdlSections = std::array<FmdlSection, fmdlSectionStrides.size()>;

bool ReadFmdlMetadata(uintptr_t data, DWORD size, std::vector<BYTE> &metadata, FmdlSections &sections)
{
    constexpr size_t directoryOffset = 0x40;
    std::array<DWORD, directoryOffset / sizeof(DWORD)> header;
    if (size < directoryOffset || !ReadGameMemory(data, header.data(), sizeof(header)) ||
        header[0] != 0x4C444D46) // FMDL
        return false;

    const size_t directoryCount = header[0x20 / 4];
    const size_t sectionOffset = header[0x28 / 4];
    const size_t sectionLength = header[0x2C / 4];
    if (sectionOffset < directoryOffset || directoryCount > (sectionOffset - directoryOffset) / sizeof(FmdlSection) ||
        sectionOffset > size || sectionLength > size - sectionOffset || sectionOffset + sectionLength > 0x100000)
        return false;
    metadata.resize(sectionOffset + sectionLength);
    if (!ReadGameMemory(data, metadata.data(), metadata.size()))
        return false;

    const auto &strides = fmdlSectionStrides;
    for (size_t i = 0; i < directoryCount; ++i)
    {
        auto entry = FmdlField<FmdlSection>(metadata, directoryOffset + i * sizeof(FmdlSection));
        if (entry.id >= strides.size() || !strides[entry.id])
            continue;
        if (sections[entry.id].count || entry.offset > sectionLength ||
            entry.count > (sectionLength - entry.offset) / strides[entry.id])
            return false;
        entry.offset += static_cast<DWORD>(sectionOffset);
        sections[entry.id] = entry;
    }
    return true;
}

bool HasIndependentChest(uintptr_t data, DWORD size)
{
    std::vector<BYTE> metadata;
    FmdlSections sections{};
    if (!ReadFmdlMetadata(data, size, metadata, sections))
        return false;
    const auto &strides = fmdlSectionStrides;

    const auto &bones = sections[0];
    const auto &groups = sections[1];
    const auto &ranges = sections[2];
    const auto &meshes = sections[3];
    const auto &palettes = sections[5];
    const auto &names = sections[0x16];
    const auto nameOf = [&](size_t record) {
        const WORD id = FmdlField<WORD>(metadata, record);
        return id < names.count ? FmdlField<DWORD>(metadata, names.offset + strides[0x16] * id) : 0;
    };

    // Protect the arm joints and everything from the elbows through the hands.
    // Stock chest meshes also use nearby seam helper bones.
    constexpr DWORD upperArms[] = {0xBFD2403F, 0xA5C49657};
    constexpr DWORD forearms[] = {0x31E2DE16, 0x369E5A87};
    std::vector<bool> forearmBone(bones.count);
    std::vector<bool> armBone(bones.count);
    unsigned forearmsFound = 0;
    for (size_t i = 0; i < bones.count; ++i)
    {
        const size_t row = bones.offset + strides[0] * i;
        const DWORD name = nameOf(row);
        const WORD parent = FmdlField<WORD>(metadata, row + 2);
        if (!name || (parent != 0xFFFF && parent >= i))
            return false;
        if (name == forearms[0]) forearmsFound |= 1;
        if (name == forearms[1]) forearmsFound |= 2;
        forearmBone[i] = name == forearms[0] || name == forearms[1] ||
            (parent != 0xFFFF && forearmBone[parent]);
        armBone[i] = forearmBone[i] || name == upperArms[0] || name == upperArms[1];
    }
    if (forearmsFound != 3)
        return false;

    std::vector<bool> chestGroup(groups.count);
    bool hasChest = false, hasArms = false;
    for (size_t i = 0; i < groups.count; ++i)
    {
        const size_t row = groups.offset + strides[1] * i;
        const DWORD name = nameOf(row);
        const WORD parent = FmdlField<WORD>(metadata, row + 4);
        if (!name || (parent != 0xFFFF && parent >= i) || (name == chestMeshGroup && hasChest))
            return false;
        chestGroup[i] = name == chestMeshGroup || (parent != 0xFFFF && chestGroup[parent]);
        if (name == armMeshGroup && chestGroup[i])
            return false;
        hasChest |= name == chestMeshGroup;
        hasArms |= name == armMeshGroup;
    }
    if (!hasChest || !hasArms)
        return false;

    bool hasChestGeometry = false;
    for (size_t i = 0; i < ranges.count; ++i)
    {
        const size_t row = ranges.offset + strides[2] * i;
        const WORD group = FmdlField<WORD>(metadata, row + 4);
        const WORD count = FmdlField<WORD>(metadata, row + 6);
        const WORD first = FmdlField<WORD>(metadata, row + 8);
        if (group >= groups.count || first + count > meshes.count)
            return false;
        if (!chestGroup[group])
            continue;

        hasChestGeometry |= count != 0;
        for (size_t mesh = first; mesh < first + count; ++mesh)
        {
            const WORD id = FmdlField<WORD>(metadata, meshes.offset + strides[3] * mesh + 6);
            if (id >= palettes.count)
                return false;
            const size_t palette = palettes.offset + strides[5] * id;
            const WORD boneCount = FmdlField<WORD>(metadata, palette + 2);
            if (!boneCount || boneCount > 32)
                return false;
            for (size_t j = 0; j < boneCount; ++j)
            {
                const WORD bone = FmdlField<WORD>(metadata, palette + 4 + sizeof(WORD) * j);
                if (bone >= bones.count || armBone[bone])
                    return false;
            }
        }
    }
    return hasChestGeometry;
}

struct FmdlAssetFields
{
    uint64_t key;
    BYTE padding[0x28];
    uintptr_t data;
    DWORD size;
};
static_assert(offsetof(FmdlAssetFields, data) == 0x30 && offsetof(FmdlAssetFields, size) == 0x38);

constexpr size_t maxHeadGroups = 64;

struct HeadMeshVisibility
{
    std::array<uint64_t, 8> identity{};
    std::array<DWORD, maxHeadGroups> groups{};
    std::array<bool, maxHeadGroups> selected{};
    std::array<BYTE, maxHeadGroups> saved{};
    bool hidden = false;
};

bool SelectBodyHeadGroups(const FmdlAssetFields &resource, WORD count, HeadMeshVisibility &state)
{
    std::vector<BYTE> metadata;
    FmdlSections sections{};
    if (!ReadFmdlMetadata(resource.data, resource.size, metadata, sections) || sections[1].count != count)
        return false;

    const auto &groups = sections[1];
    const auto &names = sections[0x16];
    std::array<bool, maxHeadGroups> underHead{};
    std::array<bool, maxHeadGroups> selected{};
    for (size_t i = 0; i < count; ++i)
    {
        const size_t row = groups.offset + fmdlSectionStrides[1] * i;
        const WORD nameId = FmdlField<WORD>(metadata, row);
        const WORD parent = FmdlField<WORD>(metadata, row + 4);
        if (nameId >= names.count || (parent != 0xFFFF && parent >= i))
            return false;
        const DWORD name = FmdlField<DWORD>(metadata, names.offset + fmdlSectionStrides[0x16] * nameId);
        if (name != state.groups[i])
            return false;

        const bool headRoot = name == headMeshGroup;
        underHead[i] = headRoot || (parent != 0xFFFF && underHead[parent]);
        // The native head hook owns the standard group. Only override its children here.
        selected[i] = underHead[i] && !headRoot;
    }
    state.selected = selected;
    return true;
}

bool UpdateHeadMeshVisibility(BYTE *image, uintptr_t mesh, bool hide, bool faceAttachment, HeadMeshVisibility &state)
{
    if ((!hide && !state.hidden) ||
        std::memcmp(image + visibilityMethodRva, visibilitySignature, sizeof(visibilitySignature)) != 0)
        return state.hidden;

    const auto base = reinterpret_cast<uintptr_t>(image);
    if (ReadModelField<uintptr_t>(mesh, 0) != base + 0x020F4D90)
        return state.hidden;
    const auto asset = ReadModelField<uintptr_t>(mesh, 0x118);
    const auto fields = ReadModelField<MeshGroupFields>(mesh, 0x170);
    const auto resource = ReadModelField<FmdlAssetFields>(asset, 0x30);
    if (!fields.flags || !fields.table || !fields.count || fields.count > maxHeadGroups ||
        ReadModelField<uintptr_t>(asset, 0) != base + 0x021027C0 || !resource.data || !resource.size)
        return state.hidden;

    const std::array<uint64_t, 8> identity{
        mesh, asset, resource.key, resource.data, resource.size, fields.table, fields.flags, fields.count};
    if (identity != state.identity)
    {
        // The active model changed. Never restore flags through a detached model's addresses.
        state = {};
        if (!hide || !ReadGameMemory(fields.table, state.groups.data(), fields.count * sizeof(DWORD)))
            return false;
        if (faceAttachment)
            std::fill_n(state.selected.begin(), fields.count, true);
        else if (!SelectBodyHeadGroups(resource, fields.count, state))
            return false;

        // The engine addresses groups by hash and picks the first match.
        const auto end = state.groups.begin() + fields.count;
        for (size_t i = 0; i < fields.count; ++i)
            if (state.selected[i] && (!state.groups[i] || std::count(state.groups.begin(), end, state.groups[i]) != 1))
                state.selected[i] = false;
        state.identity = identity;
    }

    if (std::none_of(state.selected.begin(), state.selected.end(), [](bool selected) { return selected; }))
        return false;
    std::array<BYTE, maxHeadGroups> drawFlags;
    if (!ReadGameMemory(fields.flags, drawFlags.data(), fields.count))
        return state.hidden;
    if (hide && !state.hidden)
        std::copy_n(drawFlags.begin(), fields.count, state.saved.begin());

    for (size_t i = 0; i < fields.count; ++i)
    {
        if (!state.selected[i])
            continue;
        const BYTE desired = hide ? 0 : state.saved[i] & meshDrawMask;
        if ((drawFlags[i] & meshDrawMask) != desired)
            SetModelGroupVisibility(image, mesh, state.groups[i], desired);
    }
    state.hidden = hide;
    return state.hidden;
}

AttachedFaceGroup FindChestGroup(BYTE *image, uintptr_t models)
{
    const auto base = reinterpret_cast<uintptr_t>(image);
    const auto mesh = ReadModelField<uintptr_t>(models, 0x2D0);
    if (ReadModelField<uintptr_t>(mesh, 0) != base + 0x020F4D90)
        return {};
    const auto asset = ReadModelField<uintptr_t>(mesh, 0x118);
    const auto fields = ReadModelField<MeshGroupFields>(mesh, 0x170);
    const auto resource = ReadModelField<FmdlAssetFields>(asset, 0x30);
    const std::array<uint64_t, 7> identity{mesh, asset, resource.data, resource.size, resource.key, fields.table, fields.count};
    static std::array<uint64_t, identity.size()> previous{};
    static size_t chestIndex = 64;
    if (identity != previous)
    {
        previous = identity;
        std::array<DWORD, 64> groups;
        chestIndex = groups.size();
        if (fields.count > 0 && fields.count <= groups.size() &&
            ReadGameMemory(fields.table, groups.data(), fields.count * sizeof(DWORD)))
        {
            const auto end = groups.begin() + fields.count;
            const auto chest = std::find(groups.begin(), end, chestMeshGroup);
            if (chest != end && std::find(chest + 1, end, chestMeshGroup) == end &&
                std::find(groups.begin(), end, armMeshGroup) != end &&
                ReadModelField<uintptr_t>(asset, 0) == base + 0x021027C0 &&
                HasIndependentChest(resource.data, resource.size))
                chestIndex = chest - groups.begin();
        }
    }
    return fields.flags && chestIndex < fields.count
        ? AttachedFaceGroup{mesh, fields.flags + chestIndex} : AttachedFaceGroup{};
}

bool UpdateChestVisibility(BYTE *image, uintptr_t models, bool hide)
{
    static AttachedFaceGroup hidden;
    static BYTE savedDrawFlags = 0;
    if ((!hide && !hidden.mesh) ||
        std::memcmp(image + visibilityMethodRva, visibilitySignature, sizeof(visibilitySignature)) != 0)
        return hidden.mesh != 0;
    UpdateMeshGroupVisibility(image, chestMeshGroup, FindChestGroup(image, models), hide, hidden, savedDrawFlags);
    return hidden.mesh != 0;
}

uintptr_t FindPlayerGogglesModel(BYTE *image, uintptr_t models)
{
    constexpr unsigned gogglesSlot = 39;
    constexpr uint64_t gogglesAsset = 0x84A1EE5EE0254BE2; // thm0_main0_def.fmdl
    const auto base = reinterpret_cast<uintptr_t>(image);
    const auto equipment = ReadModelField<uintptr_t>(models, 0x78);
    const auto registry = ReadModelField<std::array<uintptr_t, 3>>(equipment, 0);
    if (registry[0] != base + 0x02215C78 || static_cast<DWORD>(registry[2]) <= gogglesSlot)
        return 0;
    const auto slot = ReadModelField<uintptr_t>(registry[1], gogglesSlot * sizeof(uintptr_t));
    const auto attachment = ReadModelField<uintptr_t>(slot, 0);
    const auto mesh = ReadModelField<uintptr_t>(attachment, 0x40);
    const auto asset = ReadModelField<uintptr_t>(mesh, 0x118);
    static uintptr_t previousAttachment = 0, previousMesh = 0, previousAsset = 0;
    if (asset && attachment == previousAttachment && mesh == previousMesh && asset == previousAsset)
        return mesh;
    previousMesh = 0;
    if (!asset || ReadModelField<uintptr_t>(attachment, 0) != base + 0x020F9460 ||
        ReadModelField<uintptr_t>(mesh, 0) != base + 0x020F4D90 ||
        ReadModelField<uintptr_t>(asset, 0) != base + 0x021027C0 ||
        ReadModelField<uint64_t>(asset, 0x30) != gogglesAsset)
        return 0;
    previousAttachment = attachment;
    previousMesh = mesh;
    previousAsset = asset;
    return mesh;
}

bool UpdateGogglesVisibility(BYTE *image, uintptr_t models, bool hide)
{
    struct HiddenGoggles
    {
        uintptr_t mesh = 0;
        uintptr_t flags = 0;
        uintptr_t groups = 0;
        WORD count = 0;
        std::array<BYTE, 64> savedFlags{};
        std::array<DWORD, 64> groupIds{};
    };
    static HiddenGoggles hidden;
    if ((!hide && !hidden.mesh) ||
        std::memcmp(image + visibilityMethodRva, visibilitySignature, sizeof(visibilitySignature)) != 0)
        return hidden.mesh != 0;

    const auto mesh = FindPlayerGogglesModel(image, models);
    const auto fields = ReadModelField<MeshGroupFields>(mesh, 0x170);
    const auto flags = fields.flags;
    const auto table = fields.table;
    const auto count = fields.count;
    if (!mesh || !flags || !table || !count || count > hidden.savedFlags.size())
        return hidden.mesh != 0;
    if (mesh != hidden.mesh || flags != hidden.flags || table != hidden.groups || count != hidden.count)
        hidden = {};
    if (!hide && !hidden.mesh)
        return false;

    std::array<BYTE, 64> current;
    if (!ReadGameMemory(flags, current.data(), count))
        return hidden.mesh != 0;
    if (hide && !hidden.mesh)
    {
        if (!ReadGameMemory(table, hidden.groupIds.data(), count * sizeof(DWORD)))
            return false;
        hidden.mesh = mesh;
        hidden.flags = flags;
        hidden.groups = table;
        hidden.count = count;
        std::copy_n(current.begin(), count, hidden.savedFlags.begin());
    }
    for (size_t i = 0; i < count; ++i)
    {
        const BYTE drawFlags = current[i] & meshDrawMask;
        const BYTE desired = hide ? 0 : hidden.savedFlags[i] & meshDrawMask;
        if (drawFlags != desired)
            SetModelGroupVisibility(image, mesh, hidden.groupIds[i], desired);
    }
    if (!hide)
        hidden = {};
    return hidden.mesh != 0;
}

uintptr_t FindBionicArmModel(BYTE *image, uintptr_t face)
{
    const auto arm = ReadModelField<uintptr_t>(face, 0x18);
    if (ReadModelField<uintptr_t>(arm, 0) != reinterpret_cast<uintptr_t>(image) + 0x020F4D90 ||
        ReadModelField<uintptr_t>(arm, 0x10) != face)
        return 0;

    // Stock bionic arm variants share this pair of root and arm mesh groups.
    const auto fields = ReadModelField<MeshGroupFields>(arm, 0x170);
    const auto count = fields.count;
    constexpr std::array<DWORD, 2> armGroups{0xF948D635, 0x4E74FD8C};
    const auto table = fields.table;
    static uintptr_t previousFace = 0, previousArm = 0, previousTable = 0;
    static WORD previousCount = 0;
    if (face == previousFace && arm == previousArm && table == previousTable && count == previousCount)
        return arm;
    std::array<DWORD, 2> groups;
    previousArm = 0;
    if ((count != 2 && count != 3) || !table ||
        !ReadGameMemory(table, groups.data(), sizeof(groups)) || groups != armGroups)
        return 0;
    previousFace = face;
    previousArm = arm;
    previousTable = table;
    previousCount = count;
    return arm;
}

void UpdateBionicArmOpacity(BYTE *image, uintptr_t face, bool opaque)
{
    static float savedOpacity = 1.0f;
    const auto previous = static_cast<uintptr_t>(InterlockedCompareExchange64(&opaqueBionicArm, 0, 0));
    if (!opaque && !previous)
        return;

    const auto arm = FindBionicArmModel(image, face);
    if (!opaque || previous != arm)
        InterlockedExchange64(&opaqueBionicArm, 0);
    float current;
    if (!arm || !ReadGameMemory(arm + 0x1B8, &current, sizeof(current)))
        return;
    if (opaque && previous != arm)
        savedOpacity = current;
    if (opaque)
        InterlockedExchange64(&opaqueBionicArm, static_cast<LONG64>(arm));
    const float desired = opaque ? 1.0f : savedOpacity;
    if (current != desired && (opaque || (arm == previous && current == 1.0f)))
        WriteGameMemory(arm + 0x1B8, &desired, sizeof(desired));
}

bool IsNativeFirstPerson(BYTE *camera) noexcept
{
    return NativeField<DWORD>(camera, playerCameraModeOffset) == nativeFirstPersonMode;
}

bool IsLocalNativeAim() noexcept
{
    if (!proneGameImage)
        return false;
    auto *player = NativeField<BYTE *>(proneGameImage, localPlayerPointerRva);
    auto *camera = player ? NativeField<BYTE *>(player, 0xB8) : nullptr;
    return camera && IsNativeFirstPerson(camera);
}

uintptr_t ReadCameraHeadPosition(BYTE *image, std::array<float, 3> &position)
{
    const auto base = reinterpret_cast<uintptr_t>(image);
    const auto player = ReadModelField<uintptr_t>(base, localPlayerPointerRva);
    const auto camera = ReadModelField<uintptr_t>(player, 0xB8);
    if (ReadModelField<uintptr_t>(camera, 0) != base + 0x023B8250 ||
        ReadModelField<uintptr_t>(camera, 0x348) != player)
        return 0;

    // The camera already caches the animated head transform in player space,
    // immediately following the player-to-world matrix.
    std::array<std::array<float, 4>, 8> transforms;
    if (!ReadGameMemory(camera + 0x10, transforms.data(), sizeof(transforms)))
        return 0;
    const auto &root = transforms[3];
    const auto &head = transforms[7];
    const float headDistanceSquared = head[0] * head[0] + head[1] * head[1] + head[2] * head[2];
    if (root[3] != 1.0f || head[3] != 1.0f || !(headDistanceSquared > 0.01f && headDistanceSquared < 9.0f))
        return 0;
    for (size_t axis = 0; axis < position.size(); ++axis)
    {
        position[axis] = root[axis] + head[0] * transforms[0][axis] +
            head[1] * transforms[1][axis] + head[2] * transforms[2][axis];
        if (!std::isfinite(position[axis]))
            return 0;
    }
    return camera;
}

struct alignas(16) PlayerRenderView
{
    std::array<float, 4> orientation;
    std::array<float, 4> position;
};
static_assert(sizeof(PlayerRenderView) == 32);

void SetPlayerRenderView(void *renderCamera, const PlayerRenderView *stock, BYTE *controller) noexcept
{
    using SetView = void (*)(void *, const PlayerRenderView *);
    const auto setView = (*static_cast<SetView **>(renderCamera))[1];
    auto *camera = controller + 0x20;
    const LONG anchor = InterlockedCompareExchange(&headCameraAnchor, 0, 0);
    if (anchor == NoHeadAnchor || !IsPublishedCameraFresh() ||
        (anchor != ActionHeadAnchor && IsNativeFirstPerson(camera)))
    {
        setView(renderCamera, stock);
        return;
    }

    std::array<float, 3> head;
    const int demo = NativeField<int>(proneGameImage, nativeCutsceneFlagRva);
    if (demo == 1 || demo == 2 ||
        ReadCameraHeadPosition(proneGameImage, head) != reinterpret_cast<uintptr_t>(camera))
    {
        setView(renderCamera, stock);
        return;
    }

    auto view = *stock;
    std::array<float, 3> offset{0.0f, 0.0f, -headDistanceMillimetres / 1000.0f};
    float height = 0.0f;
    if (anchor == GameplayHeadAnchor)
    {
        for (size_t axis = 0; axis < offset.size(); ++axis)
            offset[axis] += headOffsetMillimetres[axis] / 1000.0f;
    }
    if (anchor == PequodHeadAnchor)
    {
        // Keep the offset consistent through camera mode changes in flight.
        const auto aroundOffset = NativeField<std::array<float, 4>>(proneGameImage, aroundOffsetRva);
        offset = {aroundOffset[0], aroundOffset[1],
            aroundOffset[2] - NativeField<float>(proneGameImage, aroundDistanceRva)};
        height = 0.04f;
    }
    const auto [x, y, z, w] = view.orientation;
    const float cx = y * offset[2] - z * offset[1];
    const float cy = z * offset[0] - x * offset[2];
    const float cz = x * offset[1] - y * offset[0];
    view.position = {
        head[0] + offset[0] + 2.0f * (w * cx + y * cz - z * cy),
        head[1] + offset[1] + 2.0f * (w * cy + z * cx - x * cz) + height,
        head[2] + offset[2] + 2.0f * (w * cz + x * cy - y * cx),
        1.0f,
    };
    const auto *rendered = std::all_of(view.position.begin(), view.position.end(),
        [](float value) { return std::isfinite(value); })
        ? &view : stock;
    setView(renderCamera, rendered);
}

bool InstallPequodRenderPosition(BYTE *base)
{
    constexpr BYTE signature[] = {0x48, 0x8B, 0x01, 0xFF, 0x50, 0x08};
    BYTE *site = base + 0x01118B14;
    if (std::memcmp(site, signature, sizeof(signature)) != 0)
        return false;
    BYTE *relay = AllocateNear(site);
    if (!relay)
        return false;

    // RCX and RDX carry the render camera and view. Pass RSI as the controller.
    std::vector<BYTE> code{0x4C, 0x8B, 0xC6, 0x48, 0xB8};
    AppendAddress(code, reinterpret_cast<uintptr_t>(&SetPlayerRenderView));
    AppendBytes(code, {0xFF, 0xE0});
    BYTE replacement[sizeof(signature)];
    MakeRelativeJump(replacement, sizeof(replacement), site, relay);
    replacement[0] = 0xE8;
    const CodePatch patch{site, signature, sizeof(signature), replacement, sizeof(replacement)};
    if (MakeRelayExecutable(relay, code) && PatchCodeSafely(&patch, 1))
        return true;
    VirtualFree(relay, 0, MEM_RELEASE);
    return false;
}

void WritePlayerRenderLens(BYTE *renderCamera, float stockLens, BYTE *controller) noexcept
{
    const LONG lens = renderLensMicrometres;
    if (lens > 0 && IsPublishedCameraFresh())
    {
        auto *player = NativeField<BYTE *>(proneGameImage, localPlayerPointerRva);
        auto *camera = controller + 0x20;
        const int demo = NativeField<int>(proneGameImage, nativeCutsceneFlagRva);
        if (player && NativeField<BYTE *>(player, 0xB8) == camera && demo != 1 && demo != 2 &&
            (headCameraAnchor == ActionHeadAnchor || !IsNativeFirstPerson(camera)))
            stockLens = lens / 1000.0f;
    }
    NativeField<float>(renderCamera, 0x0C) = stockLens;
}

bool InstallPlayerRenderLens(BYTE *base)
{
    constexpr BYTE signature[] = {0xF3, 0x0F, 0x11, 0x49, 0x0C};
    BYTE *site = base + 0x01118B98;
    if (std::memcmp(site, signature, sizeof(signature)) != 0)
        return false;
    BYTE *relay = AllocateNear(site);
    if (!relay)
        return false;

    // RCX and XMM1 already hold the camera and focal length. Pass RSI as the controller.
    std::vector<BYTE> code{0x9C, 0x50, 0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x41, 0x52,
        0x41, 0x53, 0x48, 0x81, 0xEC, 0x80, 0, 0, 0};
    for (BYTE reg = 0; reg < 6; ++reg)
        AppendBytes(code, {0x66, 0x0F, 0x7F, static_cast<BYTE>(0x44 + reg * 8),
            0x24, static_cast<BYTE>(0x20 + reg * 16)});
    AppendBytes(code, {0x4C, 0x8B, 0xC6, 0x48, 0xB8});
    AppendAddress(code, reinterpret_cast<uintptr_t>(&WritePlayerRenderLens));
    AppendBytes(code, {0xFF, 0xD0});
    for (BYTE reg = 0; reg < 6; ++reg)
        AppendBytes(code, {0x66, 0x0F, 0x6F, static_cast<BYTE>(0x44 + reg * 8),
            0x24, static_cast<BYTE>(0x20 + reg * 16)});
    AppendBytes(code, {0x48, 0x81, 0xC4, 0x80, 0, 0, 0, 0x41, 0x5B, 0x41, 0x5A,
        0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0x58, 0x9D});
    AppendRelativeJump(code, relay, site + sizeof(signature));
    BYTE replacement[sizeof(signature)];
    MakeRelativeJump(replacement, sizeof(replacement), site, relay);
    const CodePatch patch{site, signature, sizeof(signature), replacement, sizeof(replacement)};
    if (MakeRelayExecutable(relay, code) && PatchCodeSafely(&patch, 1))
        return true;
    VirtualFree(relay, 0, MEM_RELEASE);
    return false;
}

bool UsesUprightCamera(BYTE *camera) noexcept
{
    if (!InterlockedCompareExchange(&uprightCameraEnabled, 0, 0) ||
        !(NativeField<BYTE>(proneGameImage, aroundManualFlagsRva) & 1))
        return false;
    const int demo = NativeField<int>(proneGameImage, nativeCutsceneFlagRva);
    auto *player = NativeField<BYTE *>(proneGameImage, localPlayerPointerRva);
    if (demo == 1 || demo == 2 || !player || camera != NativeField<BYTE *>(player, 0xB8) ||
        IsNativeFirstPerson(camera))
        return false;
    if ((NativeField<DWORD>(camera, 0x204) & 0xF000004C) == 0x10000000)
        return true;

    // Carrying can use the alternate shoulder calculation while the manual pose is active.
    const auto mode = NativeField<DWORD>(camera, playerCameraModeOffset);
    const auto index = NativeField<DWORD>(proneGameImage, localPlayerStatusIndexRva);
    return (mode == 5 || mode == 2) && index < 16 &&
        (NativeField<DWORD>(proneGameImage,
            playerStatusTableRva + index * playerStatusStride + carryStatusWordOffset) & carryStatusMask) != 0;
}

bool UsesProneCamera(BYTE *camera) noexcept
{
    if (!nativeProneCamera.anchor || nativeProneCamera.camera != camera ||
        InterlockedCompareExchange(&nativeProneMode, 0, 0) == 0 ||
        !(NativeField<BYTE>(proneGameImage, aroundManualFlagsRva) & 1))
        return false;
    const int demo = NativeField<int>(proneGameImage, nativeCutsceneFlagRva);
    auto *player = NativeField<BYTE *>(proneGameImage, localPlayerPointerRva);
    return demo != 1 && demo != 2 && player && player == nativeProneCamera.player &&
        NativeField<BYTE *>(player, 0xB8) == camera && !IsNativeFirstPerson(camera);
}

bool UsesMountedCamera(BYTE *camera) noexcept
{
    if (!InterlockedCompareExchange(&mountedCameraEnabled, 0, 0))
        return false;
    const int demo = NativeField<int>(proneGameImage, nativeCutsceneFlagRva);
    auto *player = NativeField<BYTE *>(proneGameImage, localPlayerPointerRva);
    // The local camera selects mode 5 at rest and mode 2 in shoulder aim.
    const auto mode = NativeField<DWORD>(camera, playerCameraModeOffset);
    return demo != 1 && demo != 2 && player && camera == NativeField<BYTE *>(player, 0xB8) &&
        (mode == 5 || mode == 2) && (NativeField<DWORD>(camera, 0x204) & 0x3000) == 0x3000;
}

void ApplySharedCameraPose(BYTE *camera) noexcept
{
    const bool sharedTarget = UsesUprightCamera(camera) || UsesMountedCamera(camera);
    if (!sharedTarget && !UsesProneCamera(camera))
        return;
    const auto offset = NativeField<std::array<float, 4>>(proneGameImage, aroundOffsetRva);
    const float distance = NativeField<float>(proneGameImage, aroundDistanceRva);
    NativeField<std::array<float, 4>>(camera, 0x140) = offset;
    // The prone head constraint owns its target offset.
    if (sharedTarget)
        NativeField<std::array<float, 4>>(camera, 0x150) = offset;
    NativeField<float>(camera, 0x230) = distance;
    NativeField<float>(camera, 0x234) = distance;
    NativeField<float>(camera, 0x238) = distance;
    // Use the same pose on both sides of the engine's interpolation.
    NativeField<float>(camera, 0x258) = offset[0];
    NativeField<float>(camera, 0x578) = distance;
    NativeField<float>(camera, 0x638) = distance;
}

void ApplySharedCameraLens(BYTE *controller) noexcept
{
    auto *camera = controller + 0x20;
    if (!UsesUprightCamera(camera) && !UsesMountedCamera(camera) && !UsesProneCamera(camera))
        return;
    const float focalLength = NativeField<float>(proneGameImage, aroundFocalLengthRva);
    NativeField<float>(controller, 0x2FC) = focalLength;
    NativeField<float>(controller, 0x5C8) = focalLength;
}

void ApplyCustomDepthOfField(BYTE *controller) noexcept
{
    if (!InterlockedCompareExchange(&customCameraEnabled, 0, 0) ||
        !(NativeField<BYTE>(proneGameImage, aroundManualFlagsRva) & 1) ||
        !(NativeField<DWORD>(controller, 0x224) & 0x100))
        return;

    const int demo = NativeField<int>(proneGameImage, nativeCutsceneFlagRva);
    auto *player = NativeField<BYTE *>(proneGameImage, localPlayerPointerRva);
    if (demo == 1 || demo == 2 || !player || NativeField<BYTE *>(player, 0xB8) != controller + 0x20 ||
        IsNativeFirstPerson(controller + 0x20))
        return;

    auto *renderCamera = NativeField<BYTE *>(controller, 0x380);
    const float focusDistance = NativeField<float>(proneGameImage, aroundFocusDistanceRva);
    const float aperture = NativeField<float>(proneGameImage, aroundApertureRva);
    if (renderCamera && focusDistance > 0.0f && aperture > 0.0f)
    {
        // The aim camera has already resolved stock autofocus and aperture by this point.
        NativeField<float>(renderCamera, 0x08) = focusDistance;
        NativeField<float>(renderCamera, 0x14) = aperture;
    }
}

void ApplyConstraintPitch(BYTE *camera, float pitch) noexcept
{
    // Mouse and stick input are applied separately from this constraint correction.
    if (!UsesProneCamera(camera))
        NativeField<float>(camera, 0x270) = pitch;
    else
        InterlockedExchange(&pronePitchSuppressed, 1);
}

void AppendCameraCallRelay(std::vector<BYTE> &code, BYTE *relay, const BYTE *target,
    void (*callback)(BYTE *) noexcept)
{
    // Preserve the original call's return address and controller argument.
    AppendBytes(code, {0x51, 0x48, 0x83, 0xEC, 0x20, 0x48, 0xB8});
    AppendAddress(code, reinterpret_cast<uintptr_t>(callback));
    AppendBytes(code, {0xFF, 0xD0, 0x48, 0x83, 0xC4, 0x20, 0x59});
    AppendRelativeJump(code, relay, target);
}

bool InstallSharedCameraHooks(BYTE *base)
{
    constexpr BYTE distanceRead[] = {0xF3, 0x0F, 0x10, 0x8F, 0x58, 0x02, 0, 0};
    constexpr BYTE alternatePoseRead[] = {0x44, 0x0F, 0x28, 0x9F, 0xC0, 0, 0, 0};
    constexpr BYTE updateCall[] = {0xE8, 0x8C, 0x8B, 0xFF, 0xFF};
    constexpr BYTE constraintPitchStore[] = {0xF3, 0x0F, 0x11, 0xB7, 0x70, 0x02, 0, 0};
    constexpr BYTE constraintEntryPitchStore[] = {0xF3, 0x0F, 0x11, 0x87, 0x70, 0x02, 0, 0};
    constexpr size_t lensHook = 2;
    constexpr size_t pitchHook = 3;
    constexpr size_t entryPitchHook = 4;
    std::array<CodePatch, 5> patches{{
        {base + 0x01121A02, distanceRead, sizeof(distanceRead), nullptr, sizeof(distanceRead)},
        {base + 0x01121DE3, alternatePoseRead, sizeof(alternatePoseRead), nullptr, sizeof(alternatePoseRead)},
        {base + 0x0111D33F, updateCall, sizeof(updateCall), nullptr, sizeof(updateCall)},
        {base + 0x0112027E, constraintPitchStore, sizeof(constraintPitchStore), nullptr, sizeof(constraintPitchStore)},
        {base + 0x0111FFA8, constraintEntryPitchStore, sizeof(constraintEntryPitchStore), nullptr, sizeof(constraintEntryPitchStore)},
    }};
    std::array<BYTE *, patches.size()> relays{};
    std::array<std::array<BYTE, sizeof(distanceRead)>, patches.size()> replacements{};
    size_t index = 0;
    for (; index < patches.size(); ++index)
    {
        auto &patch = patches[index];
        auto *site = patch.target;
        if (std::memcmp(site, patch.expected, patch.expectedSize) != 0 ||
            !(relays[index] = AllocateNear(site)))
            break;
        auto *relay = relays[index];
        std::vector<BYTE> code;
        if (index == lensHook)
        {
            AppendCameraCallRelay(code, relay, base + 0x01115ED0, ApplySharedCameraLens);
        }
        else
        {
            const bool writesPitch = index == pitchHook || index == entryPitchHook;
            // Preserve volatile registers, flags and XMM0–5 at these mid-function sites.
            AppendBytes(code, {0x9C, 0x50, 0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x41, 0x52,
                0x41, 0x53, 0x48, 0x81, 0xEC, 0x80, 0, 0, 0});
            for (BYTE reg = 0; reg < 6; ++reg)
                AppendBytes(code, {0x66, 0x0F, 0x7F, static_cast<BYTE>(0x44 + reg * 8),
                    0x24, static_cast<BYTE>(0x20 + reg * 16)});
            AppendBytes(code, {0x48, 0x8B, 0xCF});
            if (writesPitch)
                AppendBytes(code, {0x0F, 0x28, static_cast<BYTE>(index == pitchHook ? 0xCE : 0xC8)});
            AppendBytes(code, {0x48, 0xB8});
            AppendAddress(code, writesPitch ? reinterpret_cast<uintptr_t>(&ApplyConstraintPitch)
                : reinterpret_cast<uintptr_t>(&ApplySharedCameraPose));
            AppendBytes(code, {0xFF, 0xD0});
            for (BYTE reg = 0; reg < 6; ++reg)
                AppendBytes(code, {0x66, 0x0F, 0x6F, static_cast<BYTE>(0x44 + reg * 8),
                    0x24, static_cast<BYTE>(0x20 + reg * 16)});
            AppendBytes(code, {0x48, 0x81, 0xC4, 0x80, 0, 0, 0, 0x41, 0x5B, 0x41, 0x5A,
                0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0x58, 0x9D});
            if (!writesPitch)
                code.insert(code.end(), patch.expected, patch.expected + patch.expectedSize);
            AppendRelativeJump(code, relay, site + patch.expectedSize);
        }
        if (!MakeRelayExecutable(relay, code))
            break;
        auto &replacement = replacements[index];
        MakeRelativeJump(replacement.data(), patch.replacementSize, site, relay);
        if (index == lensHook)
            replacement[0] = 0xE8;
        patch.replacement = replacement.data();
    }
    if (index == patches.size() && PatchCodeSafely(patches.data(), patches.size()))
        return true;
    for (auto *relay : relays)
        if (relay) VirtualFree(relay, 0, MEM_RELEASE);
    return false;
}

bool InstallDepthOfFieldHook(BYTE *base)
{
    constexpr BYTE signature[] = {0xE8, 0x02, 0x5E, 0, 0};
    auto *site = base + 0x01118C39;
    if (std::memcmp(site, signature, sizeof(signature)) != 0)
        return false;
    auto *relay = AllocateNear(site);
    if (!relay)
        return false;

    std::vector<BYTE> code;
    AppendCameraCallRelay(code, relay, base + 0x0111EA40, ApplyCustomDepthOfField);
    BYTE replacement[sizeof(signature)]{0xE8};
    SetJumpOffset(replacement + 1, site + sizeof(signature), relay);
    const CodePatch patch{site, signature, sizeof(signature), replacement, sizeof(replacement)};
    if (MakeRelayExecutable(relay, code) && PatchCodeSafely(&patch, 1))
        return true;
    VirtualFree(relay, 0, MEM_RELEASE);
    return false;
}

bool GameCodePointer(const void *address)
{
    const auto value = reinterpret_cast<uintptr_t>(address);
    const auto start = reinterpret_cast<uintptr_t>(proneGameImage);
    return value >= start + 0x1000 && value < start + 0x208D000;
}

void RestoreProneShoulder(BYTE *camera) noexcept
{
    auto &owned = nativeProneCamera;
    if (!owned.shoulder || !camera || camera != owned.camera)
        return;
    auto &offset = NativeField<std::array<float, 4>>(camera, 0x140);
    auto &targetOffset = NativeField<std::array<float, 4>>(camera, 0x150);
    auto &distance = NativeField<std::array<float, 2>>(camera, 0x230);
    if (offset == owned.appliedOffset) offset = owned.stockOffset;
    if (targetOffset == owned.appliedOffset) targetOffset = owned.stockTargetOffset;
    for (size_t index = 0; index < distance.size(); ++index)
        if (distance[index] == owned.appliedDistance) distance[index] = owned.stockDistance[index];
    owned.shoulder = false;
}

using NativeAnchorToggle = void (*)(void *, bool);
using NativeAnchorGetter = BYTE *(*)();

void ReleaseNativeProne(BYTE *player, BYTE *camera) noexcept
{
    InterlockedExchange64(&proneOffsetCamera, 0);
    auto &owned = nativeProneCamera;
    RestoreProneShoulder(camera);
    if (owned.anchor && player && player == owned.player)
    {
        auto getAnchor = reinterpret_cast<NativeAnchorGetter>(proneGameImage + constraintGetterRva);
        if (auto *anchor = getAnchor(); anchor && anchor == owned.anchor)
        {
            auto toggle = NativeField<NativeAnchorToggle *>(anchor, 0)[0x50 / sizeof(void *)];
            if (GameCodePointer(reinterpret_cast<const void *>(toggle)))
                toggle(anchor, false);
        }
    }
    owned = {};
}

bool StartNativeProneAnchor(BYTE *player) noexcept
{
    auto *root = proneGameImage + playerRootRva;
    using GetPlayerId = const WORD *(*)(void *, void *);
    auto getId = NativeField<GetPlayerId *>(root, 0)[1];
    if (!GameCodePointer(reinterpret_cast<const void *>(getId)))
        return false;
    uint64_t idBuffer = 0xFFFF;
    const WORD *id = getId(root, &idBuffer);
    if (!id || *id == 0xFFFF)
        return false;
    auto getAnchor = reinterpret_cast<NativeAnchorGetter>(proneGameImage + constraintGetterRva);
    auto *anchor = getAnchor();
    if (!anchor)
        return false;

    struct AnchorParams
    {
        float interpolation, recovery, area;
        DWORD cameraType, flags;
    };
    using SetAnchor = void (*)(void *, DWORD, uint64_t, const AnchorParams *);
    auto set = NativeField<SetAnchor *>(anchor, 0)[0x20 / sizeof(void *)];
    auto toggle = NativeField<NativeAnchorToggle *>(anchor, 0)[0x50 / sizeof(void *)];
    if (!GameCodePointer(reinterpret_cast<const void *>(set)) ||
        !GameCodePointer(reinterpret_cast<const void *>(toggle)))
        return false;
    using StringCode = uint64_t (*)(const char *, size_t);
    const auto code = reinterpret_cast<StringCode>(proneGameImage + stringCodeRva);
    constexpr char headBone[] = "SKL_004_HEAD";
    const uint64_t head = code(headBone, sizeof(headBone) - 1);
    const AnchorParams params{0.08f, 0.0f, NativeField<float>(proneGameImage, 0x020C1E08), 5, 0x21};
    NativeField<BYTE>(anchor, 0x43) = 1;
    NativeField<std::array<float, 4>>(anchor, 0x20) = {0.0f, 0.03f, 0.08f, 0.0f};
    NativeField<float>(anchor, 0x64) = 0.3f;
    NativeField<float>(anchor, 0x68) = 0.05f;
    NativeField<float>(anchor, 0x6C) = 0.05f;
    set(anchor, *id, head, &params);
    NativeField<float>(anchor, 0x4C) = 3600.0f;
    NativeField<BYTE>(anchor, 0x46) = 1;
    toggle(anchor, true);
    nativeProneCamera.anchor = anchor;
    nativeProneCamera.player = player;
    InterlockedExchange(&proneTargetId, *id);
    return true;
}

void NativeProneTick() noexcept
{
    auto *player = NativeField<BYTE *>(proneGameImage, localPlayerPointerRva);
    auto *camera = player ? NativeField<BYTE *>(player, 0xB8) : nullptr;
    const LONG mode = InterlockedCompareExchange(&nativeProneMode, 0, 0);
    const int demo = NativeField<int>(proneGameImage, nativeCutsceneFlagRva);
    if (!player || !camera || mode == 0 || demo == 1 || demo == 2 || IsNativeFirstPerson(camera))
    {
        if (nativeProneCamera.player)
            ReleaseNativeProne(player, camera);
        return;
    }
    auto &owned = nativeProneCamera;
    if (owned.player != player || owned.camera != camera)
    {
        if (owned.player) ReleaseNativeProne(player, camera);
        owned.player = player;
        owned.camera = camera;
    }
    if (!owned.anchor)
        StartNativeProneAnchor(player);

    if (mode != 2)
    {
        InterlockedExchange64(&proneOffsetCamera, 0);
        RestoreProneShoulder(camera);
        return;
    }
    auto &offset = NativeField<std::array<float, 4>>(camera, 0x140);
    auto &targetOffset = NativeField<std::array<float, 4>>(camera, 0x150);
    auto &distance = NativeField<std::array<float, 2>>(camera, 0x230);
    if (!owned.shoulder)
    {
        owned.stockOffset = offset;
        owned.stockTargetOffset = targetOffset;
        owned.stockDistance = distance;
        owned.shoulder = true;
    }
    owned.appliedOffset = NativeField<std::array<float, 4>>(proneGameImage, aroundOffsetRva);
    owned.appliedDistance = NativeField<float>(proneGameImage, aroundDistanceRva);
    offset = owned.appliedOffset;
    targetOffset = owned.appliedOffset;
    distance.fill(owned.appliedDistance);
    InterlockedExchange64(&proneOffsetCamera, reinterpret_cast<LONG64>(camera));
}

void NativeProneManualModeChanged() noexcept
{
    if (!nativeProneCamera.player || (NativeField<BYTE>(proneGameImage, aroundManualFlagsRva) & 1))
        return;
    auto *player = NativeField<BYTE *>(proneGameImage, localPlayerPointerRva);
    ReleaseNativeProne(player, player ? NativeField<BYTE *>(player, 0xB8) : nullptr);
}

void UpdateWeaponPose(BYTE *base, bool enabled)
{
    DWORD foreground = 0;
    if (enabled)
        GetWindowThreadProcessId(GetForegroundWindow(), &foreground);
    const LONG64 controlled = InterlockedCompareExchange64(&weaponPoseControlled, 0, 0);
    if (!enabled || foreground != GetCurrentProcessId())
    {
        if (controlled)
            InterlockedExchange64(&weaponPoseControlled, 0);
        return;
    }
    const LONG64 helper = InterlockedCompareExchange64(&weaponPoseCandidate, 0, 0);
    const LONG64 confirmed = InterlockedCompareExchange64(&weaponPoseConfirmed, 0, 0);
    const LONG64 fallback = InterlockedCompareExchange64(&weaponPoseFallback, 0, 0);
    LONG64 candidate = 0;
    if (helper && helper == confirmed)
        candidate = helper;
    if (!candidate && fallback)
    {
        constexpr DWORD expected[] = {0x192, 0x49311, 0x176, 0x689CDEAD};
        DWORD context[4];
        if (ReadGameMemory(static_cast<uintptr_t>(fallback) - sizeof(context), context, sizeof(context)) &&
            std::memcmp(context, expected, sizeof(context)) == 0)
            candidate = fallback;
    }
    if (!candidate && helper > weaponPoseValueOffset)
    {
        uintptr_t vtable = 0;
        const auto object = static_cast<uintptr_t>(helper) - weaponPoseValueOffset;
        if (ReadGameMemory(object, &vtable, sizeof(vtable)) &&
            vtable == reinterpret_cast<uintptr_t>(base + weaponPoseObjectVtableRva))
            candidate = helper;
    }
    if (candidate == controlled)
        return;
    InterlockedExchange64(&weaponPoseControlled, 0);
    if (!candidate)
        return;
    const auto address = static_cast<uintptr_t>(candidate);
    float stock;
    if (!ReadGameMemory(address, &stock, sizeof(stock)) || !(stock >= 0.0f && stock <= 1.0f))
        return;
    constexpr float raised = 1.0f;
    if (stock == raised || WriteGameMemory(address, &raised, sizeof(raised)))
        InterlockedExchange64(&weaponPoseControlled, candidate);
}

bool PublishVisibilityRelay(BYTE *block, const BYTE *signature, size_t start,
    BYTE *relay, const BYTE *code, size_t codeSize)
{
    std::memcpy(relay, code, codeSize);
    alignas(16) LONG64 expected[2], replacement[2];
    std::memcpy(expected, signature, sizeof(expected));
    std::memcpy(replacement, expected, sizeof(replacement));
    BYTE *jump = reinterpret_cast<BYTE *>(replacement) + start;
    *jump = 0xE9;
    SetJumpOffset(jump + 1, block + start + 5, relay);

    DWORD previous;
    if (!VirtualProtect(relay, codeSize, PAGE_EXECUTE_READ, &previous) ||
        !FlushInstructionCache(GetCurrentProcess(), relay, codeSize) ||
        !VirtualProtect(block, sizeof(expected), PAGE_EXECUTE_READWRITE, &previous))
    {
        VirtualFree(relay, 0, MEM_RELEASE);
        return false;
    }
    const bool installed = InterlockedCompareExchange128(reinterpret_cast<volatile LONG64 *>(block),
        replacement[1], replacement[0], expected) != 0;
    if (installed)
        FlushInstructionCache(GetCurrentProcess(), block, sizeof(expected));
    else
        VirtualFree(relay, 0, MEM_RELEASE);
    DWORD ignored;
    VirtualProtect(block, sizeof(expected), previous, &ignored);
    return installed;
}

volatile LONG mouseMultiplierBits = 0x447A0000; // 1000.0f

bool InstallMouseAxis(BYTE *block, const BYTE *signature, size_t length, size_t start, size_t prefix)
{
    if (std::memcmp(block, signature, length) != 0)
        return false;
    BYTE *relay = AllocateNear(block);
    if (relay == nullptr)
        return false;

    BYTE code[25]{};
    std::memcpy(code, signature + start, prefix);
    BYTE multiply[] = {
        0x50,                                           // push rax
        0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0,             // mov rax,&mouseMultiplierBits
        0xF3, 0x0F, 0x59, 0x00,                         // mulss xmm0,[rax]
        0x58,                                           // pop rax
        0xE9, 0, 0, 0, 0,
    };
    const auto address = reinterpret_cast<uintptr_t>(&mouseMultiplierBits);
    std::memcpy(multiply + 3, &address, sizeof(address));
    const size_t size = prefix + sizeof(multiply);
    SetJumpOffset(multiply + 17, relay + size, block + start + prefix + 8);
    std::memcpy(code + prefix, multiply, sizeof(multiply));
    return PublishVisibilityRelay(block, signature, start, relay, code, size);
}

bool InstallMouseSensitivity(BYTE *base)
{
    constexpr BYTE vertical[] = {
        0x48, 0x89, 0x51, 0x20, 0x48, 0x8B, 0xD9, 0x48, 0x83, 0xC1, 0x28,
        0xF3, 0x0F, 0x59, 0x05, 0xE9, 0x01, 0x6F, 0x01
    };
    constexpr BYTE horizontal[] = {
        0x24, 0x44, 0x48, 0x8D, 0x4B, 0x2C, 0xF3, 0x0F,
        0x59, 0x05, 0xCE, 0x01, 0x6F, 0x01, 0xF3, 0x0F
    };
    BYTE *first = base + 0x009C5E20;
    BYTE *second = base + 0x009C5E40;
    if (std::memcmp(first, vertical, sizeof(vertical)) != 0 ||
        std::memcmp(second, horizontal, sizeof(horizontal)) != 0)
        return false;
    return InstallMouseAxis(first, vertical, sizeof(vertical), 7, 4) &&
        InstallMouseAxis(second, horizontal, sizeof(horizontal), 6, 0);
}

bool InstallBodyVisibility(BYTE *block)
{
    if (std::memcmp(block, bodyDitherCode, sizeof(bodyDitherCode)) != 0)
        return false;
    BYTE *relay = AllocateNear(block);
    if (relay == nullptr)
        return false;

    // Keep the body opaque in custom view, including prone. The game supplies
    // the opacity outside custom view.
    BYTE code[] = {
        0x9C, 0x50,                                     // pushfq; push rax
        0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0,             // mov rax,&customBodyVisible
        0x83, 0x38, 0,                                  // cmp dword ptr [rax],0
        0x58, 0x74, 0x09,                               // pop rax; je stock
        0x9D, 0xC7, 0x03, 0, 0, 0x80, 0x3F,             // popfq; mov dword ptr [rbx],1.0
        0xEB, 0x05,                                     // jmp dec
        0x9D, 0xF3, 0x0F, 0x11, 0x33,                   // stock: popfq; movss [rbx],xmm6
        0xFF, 0xC8,                                     // dec eax
        0xE9, 0, 0, 0, 0,                               // continue stock
    };
    const auto stateAddress = reinterpret_cast<uintptr_t>(&customBodyVisible);
    std::memcpy(code + 4, &stateAddress, sizeof(stateAddress));
    SetJumpOffset(code + 35, relay + sizeof(code), block + 13);
    return PublishVisibilityRelay(block, bodyDitherCode, 7, relay, code, sizeof(code));
}

bool InstallCharacterProximityFade(BYTE *block, const BYTE (&signature)[16], size_t start,
    BYTE *continueFade, std::initializer_list<BYTE> setOpaque)
{
    if (std::memcmp(block, signature, sizeof(signature)) != 0)
        return false;
    BYTE *relay = AllocateNear(block);
    if (!relay)
        return false;

    constexpr size_t displaced = 9;
    std::vector<BYTE> code{0x9C, 0x50, 0x48, 0xB8};     // pushfq; push rax; mov rax,&customNearbyModelsVisible
    AppendAddress(code, reinterpret_cast<uintptr_t>(&customNearbyModelsVisible));
    AppendBytes(code, {0x83, 0x38, 0, 0x58, 0x75, 0x0F, 0x9D}); // cmp [rax],0; pop rax; jne override; popfq
    code.insert(code.end(), signature + start, signature + start + displaced);
    AppendRelativeJump(code, relay, block + start + displaced);
    code.push_back(0x9D);                               // override: popfq
    AppendBytes(code, setOpaque);
    AppendRelativeJump(code, relay, continueFade);
    return PublishVisibilityRelay(block, signature, start, relay, code.data(), code.size());
}

bool InstallLivingCharacterProximityFade(BYTE *image)
{
    constexpr BYTE signature[] = {0xD4, 0x49, 0x8B, 0xCF, 0xFF, 0x90, 0x88, 3, 0, 0, 0x0F, 0x28, 0x50, 0x20, 0x48, 0x8B};
    // Supply the camera-fade target used by the stock model, attachments and draw flags.
    return InstallCharacterProximityFade(image + 0x00B19530, signature, 1, image + 0x00B196EF,
        {0xF3, 0x44, 0x0F, 0x11, 0x44, 0xFE, 0x0C});   // movss [rsi+rdi*8+0Ch],xmm8 (1.0)
}

bool InstallCorpseProximityFade(BYTE *image)
{
    constexpr BYTE signature[] = {0x49, 0x8B, 7, 0x41, 0x8B, 0xD0, 0x49, 0x8B, 0xCF, 0x41, 0x0F, 0x28, 0xF1, 0xFF, 0x90, 0x88};
    return InstallCharacterProximityFade(image + 0x00B4A7C0, signature, 0, image + 0x00B4A9D1,
        {0xF3, 0x44, 0x0F, 0x11, 0x4C, 0x9F, 0x04});   // movss [rdi+rbx*4+4],xmm9 (1.0)
}

float PequodModelOpacity(BYTE *component, DWORD id, float opacity, BYTE *image) noexcept
{
    if (!customNearbyModelsVisible || opacity >= 1.0f)
        return opacity;

    const auto entries = NativeField<BYTE *>(component, 0x40);
    const auto firstId = NativeField<DWORD>(component, 0x6C);
    const auto count = NativeField<DWORD>(component, 0x74);
    if (!entries || id < firstId || !count)
        return opacity;
    const auto entry = entries + static_cast<size_t>(id - firstId) * 0x38;
    auto *models = NativeField<BYTE **>(entry, 8);
    if (!models)
        return opacity;

    constexpr uintptr_t pequodAssets[] = {
        0x84A12883D81EA5E3, // uth0_main0_def.fmdl
        0x84A3BB4336FDB1D9, // uth0_logo0_def.fmdl
        0x84A3A669B70D17DF, // uth0_arms0_def.fmdl
        0x84A045878D21335B, // uth0_arms1_def.fmdl
    };
    for (DWORD index = 0; index < count; ++index)
    {
        auto *model = models[index];
        if (!model || NativeField<BYTE *>(model, 0) != image + 0x020F4D90)
            continue;
        auto *resource = NativeField<BYTE *>(model, 0x118);
        if (!resource || NativeField<BYTE *>(resource, 0) != image + 0x021027C0)
            continue;
        const auto asset = NativeField<uintptr_t>(resource, 0x30);
        if (std::find(std::begin(pequodAssets), std::end(pequodAssets), asset) != std::end(pequodAssets))
            return 1.0f;
    }
    return opacity;
}

bool InstallPequodOpacity(BYTE *image)
{
    BYTE *block = image + 0x00B90E50;
    constexpr BYTE signature[] = {0x2B, 0x51, 0x6C, 0x44, 0x8B, 0x51, 0x74, 0xF3, 0x0F, 0x10, 0x05, 0x6D, 0x64, 0x51, 1, 0x44};
    if (std::memcmp(block, signature, sizeof(signature)) != 0)
        return false;
    BYTE *relay = AllocateNear(block);
    if (!relay)
        return false;

    // TppHeli2 passes one opacity into its model writer. Set it before the
    // stock loop updates all submodels and their dither flags.
    std::vector<BYTE> code{
        0x48, 0x83, 0xEC, 0x38,                         // sub rsp,38h
        0x48, 0x89, 0x4C, 0x24, 0x20,                   // mov [rsp+20h],rcx
        0x89, 0x54, 0x24, 0x28,                         // mov [rsp+28h],edx
        0x49, 0xB9,                                     // mov r9,image
    };
    AppendAddress(code, reinterpret_cast<uintptr_t>(image));
    AppendBytes(code, {0x48, 0xB8});
    AppendAddress(code, reinterpret_cast<uintptr_t>(&PequodModelOpacity));
    AppendBytes(code, {
        0xFF, 0xD0,                                     // call rax
        0x0F, 0x28, 0xD0,                               // movaps xmm2,xmm0
        0x8B, 0x54, 0x24, 0x28,                         // mov edx,[rsp+28h]
        0x48, 0x8B, 0x4C, 0x24, 0x20,                   // mov rcx,[rsp+20h]
        0x48, 0x83, 0xC4, 0x38,                         // add rsp,38h
    });
    constexpr size_t displaced = 7;
    code.insert(code.end(), signature, signature + displaced);
    AppendRelativeJump(code, relay, block + displaced);
    return PublishVisibilityRelay(block, signature, 0, relay, code.data(), code.size());
}

bool InstallBionicArmOpacity(BYTE *image)
{
    BYTE *site = image + 0x004E752D;
    constexpr BYTE signature[] = {0xF3, 0x0F, 0x11, 0x87, 0xB8, 0x01, 0, 0};
    if (std::memcmp(site, signature, sizeof(signature)) != 0)
        return false;
    BYTE *relay = AllocateNear(site);
    if (!relay)
        return false;
    std::vector<BYTE> code{0x9C, 0x52, 0x48, 0xBA};         // pushfq; push rdx; mov rdx,
    AppendAddress(code, reinterpret_cast<uintptr_t>(&opaqueBionicArm));
    AppendBytes(code, {
        0x48, 0x39, 0x3A, 0x75, 0x09,                    // cmp [rdx],rdi; jne stock
        0xBA, 0, 0, 0x80, 0x3F, 0x66, 0x0F, 0x6E, 0xC2, // mov edx,3F800000h; movd xmm0,edx
        0x5A, 0x9D,                                     // stock: pop rdx; popfq
    });
    code.insert(code.end(), std::begin(signature), std::end(signature));
    AppendRelativeJump(code, relay, site + sizeof(signature));
    BYTE replacement[sizeof(signature)];
    MakeRelativeJump(replacement, sizeof(replacement), site, relay);
    const CodePatch patch{site, signature, sizeof(signature), replacement, sizeof(replacement)};
    if (MakeRelayExecutable(relay, code) && PatchCodeSafely(&patch, 1))
        return true;
    VirtualFree(relay, 0, MEM_RELEASE);
    return false;
}

bool InstallFaceVisibilityRefresh(BYTE *image)
{
    // The stock attachment update tries to show both draw passes after the Lua update.
    BYTE *const primary = image + 0x004E7572;
    BYTE *const secondary = image + 0x004E758A;
    constexpr BYTE primaryCall[] = {0xE8, 0xB9, 0x78, 0xCE, 0xFF};
    constexpr BYTE secondaryCall[] = {0xE8, 0x71, 0x79, 0xCE, 0xFF};
    if (std::memcmp(primary, primaryCall, sizeof(primaryCall)) ||
        std::memcmp(secondary, secondaryCall, sizeof(secondaryCall)))
        return false;

    BYTE *relay = AllocateNear(primary);
    if (!relay)
        return false;
    const auto makeRelay = [&](BYTE *location, BYTE *showGroup) {
        std::vector<BYTE> code{0x48, 0xB8};                  // mov rax,&hiddenFaceModel
        AppendAddress(code, reinterpret_cast<uintptr_t>(&hiddenFaceModel));
        AppendBytes(code, {0x48, 0x39, 0x08, 0x75, 0x14,   // cmp [rax],rcx; jne stock
            0x48, 0xB8});                                   // mov rax,cutscene flag address
        AppendAddress(code, reinterpret_cast<uintptr_t>(image + nativeCutsceneFlagRva));
        AppendBytes(code, {0x8B, 0x00, 0xFF, 0xC8,         // mov eax,[rax]; dec eax
            0x83, 0xF8, 1, 0x76, 1, 0xC3});                // cmp eax,1; jbe stock; ret
        AppendRelativeJump(code, location, showGroup);
        return code;
    };

    auto code = makeRelay(relay, image + 0x001CEE30);
    BYTE *const secondaryRelay = relay + code.size();
    const auto secondaryCode = makeRelay(secondaryRelay, image + 0x001CEF00);
    code.insert(code.end(), secondaryCode.begin(), secondaryCode.end());
    BYTE primaryReplacement[sizeof(primaryCall)], secondaryReplacement[sizeof(secondaryCall)];
    MakeRelativeJump(primaryReplacement, sizeof(primaryReplacement), primary, relay);
    MakeRelativeJump(secondaryReplacement, sizeof(secondaryReplacement), secondary, secondaryRelay);
    primaryReplacement[0] = secondaryReplacement[0] = 0xE8;
    const CodePatch patches[]{
        {primary, primaryCall, sizeof(primaryCall), primaryReplacement, sizeof(primaryReplacement)},
        {secondary, secondaryCall, sizeof(secondaryCall), secondaryReplacement, sizeof(secondaryReplacement)},
    };
    if (MakeRelayExecutable(relay, code) && PatchCodeSafely(patches, std::size(patches)))
        return true;
    VirtualFree(relay, 0, MEM_RELEASE);
    return false;
}

bool InstallHorseVisibility(BYTE *block)
{
    if (std::memcmp(block, horseDitherCode, sizeof(horseDitherCode)) != 0)
        return false;
    BYTE *relay = AllocateNear(block);
    if (relay == nullptr)
        return false;

    BYTE code[] = {
        0x9C, 0x50,                                     // pushfq; push rax
        0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0,             // mov rax,&customHorseVisible
        0x83, 0x38, 0, 0x58, 0x75, 0x06,                // cmp state,0; pop rax; jne override
        0x9D, 0x8B, 0x4B, 0x1C, 0xEB, 0x09,             // stock opacity
        0x9D, 0xB9, 0, 0, 0x80, 0x3F,                   // override opacity
        0x89, 0x4B, 0x1C,                               // same opacity at the second stock read
        0x48, 0x8B, 0x44, 0x24, 0x68,                   // restore stock pointer load
        0xE9, 0, 0, 0, 0,
    };
    const auto stateAddress = reinterpret_cast<uintptr_t>(&customHorseVisible);
    std::memcpy(code + 4, &stateAddress, sizeof(stateAddress));
    SetJumpOffset(code + 39, relay + sizeof(code), block + 8);
    return PublishVisibilityRelay(block, horseDitherCode, 0, relay, code, sizeof(code));
}

bool InstallJeepCamera(BYTE *block)
{
    if (std::memcmp(block, jeepCameraCode, sizeof(jeepCameraCode)) != 0)
        return false;
    BYTE *relay = AllocateNear(block);
    if (relay == nullptr)
        return false;
    BYTE code[] = {
        0x9C, 0x52,                                     // pushfq; push rdx
        0x48, 0xBA, 0, 0, 0, 0, 0, 0, 0, 0,             // mov rdx,&customCameraEnabled
        0x83, 0x3A, 0, 0x5A, 0x74, 0x10,                // custom mode only
        0x50, 0x66, 0xFF, 0xC0,                         // preserve and increment ax
        0x66, 0x42, 0x89, 0x04, 0x71,                   // stock store
        0x58, 0x9D,                                     // pop rax; popfq
        0xE9, 0, 0, 0, 0,
        0x9D, 0x66, 0x42, 0x89, 0x04, 0x71,             // stock branch
        0xE9, 0, 0, 0, 0,
    };
    const auto stateAddress = reinterpret_cast<uintptr_t>(&customCameraEnabled);
    std::memcpy(code + 4, &stateAddress, sizeof(stateAddress));
    SetJumpOffset(code + 30, relay + 34, block + 7);
    SetJumpOffset(code + 41, relay + sizeof(code), block + 7);
    return PublishVisibilityRelay(block, jeepCameraCode, 2, relay, code, sizeof(code));
}

bool InstallCqcCamera(BYTE *block, const BYTE (&signature)[16], size_t start)
{
    if (std::memcmp(block, signature, sizeof(signature)) != 0)
        return false;
    BYTE *relay = AllocateNear(block);
    if (relay == nullptr)
        return false;
    BYTE code[] = {
        0x9C,                                           // pushfq
        0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0,             // mov rax,&customCameraEnabled
        0x83, 0x38, 0, 0x74, 0x0B,                      // use stock selector outside custom mode
        0x9D, 0xB8, 0x10, 0, 0, 0,                     // trainer's CQC selector
        0xE9, 0, 0, 0, 0,
        0x9D, 0xB8, 0x72, 0, 0, 0,                     // stock CQC selector
        0xE9, 0, 0, 0, 0,
    };
    const auto stateAddress = reinterpret_cast<uintptr_t>(&customCameraEnabled);
    std::memcpy(code + 3, &stateAddress, sizeof(stateAddress));
    SetJumpOffset(code + 23, relay + 27, block + start + 5);
    SetJumpOffset(code + 34, relay + sizeof(code), block + start + 5);
    return PublishVisibilityRelay(block, signature, start, relay, code, sizeof(code));
}

bool InstallHeadVisibility(BYTE *block, const BYTE *cutsceneFlag)
{
    if (std::memcmp(block, headGroupCode, sizeof(headGroupCode)) != 0)
        return false;
    BYTE *relay = AllocateNear(block);
    if (relay == nullptr)
        return false;

    // Remember the exact model whose head was hidden. On release, restore that
    // same group through the native visibility call on the game thread.
    BYTE code[] = {
        0xB8, 0x01, 0x85, 0xE8, 0xA9, 0x4C, 0x3B, 0xC0, // original head hash comparison
        0x75, 0x75,                                     // jne stock
        0x9C, 0x51, 0x50,                               // pushfq; push rcx; push rax
        0x48, 0xB9, 0, 0, 0, 0, 0, 0, 0, 0,             // mov rcx,&headState
        0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0,             // mov rax,cutsceneFlag
        0x8B, 0x00, 0xFF, 0xC8, 0x83, 0xF8, 0x01,       // flags 1 and 2 are native cutscenes
        0x76, 0x5A,                                     // go directly to restore check in cutscenes
        0x48, 0x8B, 0x46, 0x40,                         // mov rax,[rsi+40h]
        0x83, 0x39, 0, 0x74, 0x0C,                      // cmp enabled,0; je restore check
        0x48, 0x89, 0x41, 0x08,                         // remember model
        0x58, 0x59, 0x9D,                               // restore original registers and flags
        0xE9, 0, 0, 0, 0,                               // native hide branch
        0x48, 0x3B, 0x41, 0x08, 0x75, 0x37,             // restore check: same model only
        0x48, 0x85, 0xC0, 0x74, 0x32,                   // skip an empty model
        0x48, 0xC7, 0x41, 0x08, 0, 0, 0, 0,             // clear remembered model
        0x58, 0x59, 0x9D,                               // restore original registers and flags
        0x48, 0x8B, 0x4E, 0x40, 0x48, 0x8D, 0x55, 0x80, // native model and visibility arguments
        0x41, 0xB9, 0x01, 0, 0, 0,                      // visible
        0x44, 0x0F, 0x11, 0x45, 0x80, 0x0F, 0x11, 0x7D, 0x90,
        0x48, 0x8B, 0x01, 0xC6, 0x44, 0x24, 0x20, 0x01, // enable secondary visibility
        0xFF, 0x50, 0x30,                               // call existing visibility method
        0xE9, 0, 0, 0, 0,                               // continue mesh loop
        0x58, 0x59, 0x9D,                               // fallback: restore registers and flags
        0xE9, 0, 0, 0, 0,                               // stock branch
        0x48, 0x8B, 0x46, 0x40, 0xEB, 0xB5,             // cutscene: load model and jump to restore check
    };
    const auto stateAddress = reinterpret_cast<uintptr_t>(&headState);
    std::memcpy(code + 15, &stateAddress, sizeof(stateAddress));
    const auto cutsceneAddress = reinterpret_cast<uintptr_t>(cutsceneFlag);
    std::memcpy(code + 25, &cutsceneAddress, sizeof(cutsceneAddress));
    SetJumpOffset(code + 59, relay + 63, block + 26);
    SetJumpOffset(code + 120, relay + 124, block + 0x94);
    SetJumpOffset(code + 128, relay + 132, block + 8);
    return PublishVisibilityRelay(block, headGroupCode, 0, relay, code, sizeof(code));
}

bool InstallHeadRefresh(BYTE *block, const BYTE *cutsceneFlag)
{
    if (std::memcmp(block, headRefreshCode, sizeof(headRefreshCode)) != 0)
        return false;
    BYTE *relay = AllocateNear(block);
    if (relay == nullptr)
        return false;

    // The head may be rebuilt without changing the native mesh flags. Evaluate
    // the head in custom mode, or evaluate the pending restore in stock mode.
    BYTE code[] = {
        0x75, 0x41,                                     // jne evaluate
        0x9C, 0x51, 0x50,                               // pushfq; push rcx; push rax
        0x48, 0xB9, 0, 0, 0, 0, 0, 0, 0, 0,             // mov rcx,&headState
        0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0,             // mov rax,cutsceneFlag
        0x8B, 0x00, 0xFF, 0xC8, 0x83, 0xF8, 0x01,       // flags 1 and 2 are native cutscenes
        0x76, 0x05,                                     // check for a pending restore during cutscenes
        0x83, 0x39, 0, 0x75, 0x29,                      // if override active, check current head
        0x41, 0x81, 0x7D, 0, 0x01, 0x85, 0xE8, 0xA9,    // cmp dword ptr [r13], head hash
        0x75, 0x17,                                     // jne skip
        0x48, 0x8B, 0x46, 0x40,                         // mov rax,[rsi+40h]
        0x48, 0x85, 0xC0, 0x74, 0x0E,                   // skip an empty model
        0x48, 0x3B, 0x41, 0x08, 0x75, 0x08,             // same model as the pending restore
        0x58, 0x59, 0x9D,                               // restore registers and flags
        0xE9, 0, 0, 0, 0,                               // evaluate
        0x58, 0x59, 0x9D,                               // skip: restore registers and flags
        0xE9, 0, 0, 0, 0,                               // stock early-out
        0x41, 0x81, 0x7D, 0, 0x01, 0x85, 0xE8, 0xA9,    // current group must be the head
        0x75, 0xEE,                                     // jne skip
        0x48, 0x83, 0x7E, 0x40, 0,                      // valid model required
        0x74, 0xE7,                                     // je skip
        0xEB, 0xDD,                                     // evaluate
    };
    const auto stateAddress = reinterpret_cast<uintptr_t>(&headState);
    std::memcpy(code + 7, &stateAddress, sizeof(stateAddress));
    const auto cutsceneAddress = reinterpret_cast<uintptr_t>(cutsceneFlag);
    std::memcpy(code + 17, &cutsceneAddress, sizeof(cutsceneAddress));
    SetJumpOffset(code + 68, relay + 72, block + 12);
    SetJumpOffset(code + 76, relay + 80, block + 0xA4);
    return PublishVisibilityRelay(block, headRefreshCode, 6, relay, code, sizeof(code));
}

bool InstallProbe(BYTE *entry)
{
    BYTE *relay = AllocateNear(entry);
    if (relay == nullptr)
        return false;

    std::vector<BYTE> code;
    AppendBytes(code, {0x48, 0xB8});
    AppendAddress(code, reinterpret_cast<uintptr_t>(&WriteEquipmentOpacity));
    AppendBytes(code, {0xFF, 0xE0});                           // tail-call with RCX, EDX and XMM2

    BYTE jump[] = { 0xE9, 0, 0, 0, 0 };
    BYTE *padding = entry - sizeof(jump);
    const auto displacement = static_cast<int32_t>(
        reinterpret_cast<intptr_t>(relay) - reinterpret_cast<intptr_t>(entry));
    std::memcpy(jump + 1, &displacement, sizeof(displacement));

    DWORD previous;
    if (!MakeRelayExecutable(relay, code) ||
        !VirtualProtect(padding, 7, PAGE_EXECUTE_READWRITE, &previous))
    {
        VirtualFree(relay, 0, MEM_RELEASE);
        return false;
    }

    // Publish the long jump in the unused padding, then redirect the entry
    // with one aligned two-byte store. Keep the relay for the process lifetime.
    std::memcpy(padding, jump, sizeof(jump));
    if (!FlushInstructionCache(GetCurrentProcess(), padding, sizeof(jump)))
    {
        std::memset(padding, 0xCC, sizeof(jump));
        DWORD ignored;
        VirtualProtect(padding, 7, previous, &ignored);
        VirtualFree(relay, 0, MEM_RELEASE);
        return false;
    }
    InterlockedExchange16(reinterpret_cast<volatile SHORT *>(entry), static_cast<SHORT>(0xF9EB));
    FlushInstructionCache(GetCurrentProcess(), padding, 7);
    DWORD ignored;
    VirtualProtect(padding, 7, previous, &ignored);
    return true;
}

DWORD WINAPI RunProbe(void *module)
{
    FILETIME started;
    GetSystemTimeAsFileTime(&started);
    BYTE *base = FindGameImage();
    BYTE *entry = base ? FindEquipmentWriter(base) : nullptr;
    if (entry == nullptr)
    {
        WriteDiagnostic(DiagnosticFile::NativeLog,
            "Unsupported MGSV executable or altered equipment writer. Probe inactive.\r\n");
        return 0;
    }
    HMODULE pinned;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
        reinterpret_cast<LPCWSTR>(module), &pinned) || !InstallProbe(entry))
    {
        WriteDiagnostic(DiagnosticFile::NativeLog, "Could not install equipment probe.\r\n");
        return 0;
    }

    if (HANDLE diagnostics = CreateThread(nullptr, 0, RunDiagnostics, nullptr, 0, nullptr))
        CloseHandle(diagnostics);
    else
        WriteDiagnostic(DiagnosticFile::NativeLog, "Could not start the diagnostic writer.\r\n");

    if (HANDLE wheel = CreateThread(nullptr, 0, ListenForLeanWheel, pinned, 0, nullptr))
        CloseHandle(wheel);
    else
        Log("Could not start mouse-wheel lean listener thread.\r\n");

    const bool bodyInstalled = InstallBodyVisibility(base + bodyDitherBlockRva);
    if (!InstallBionicArmOpacity(base))
        Log("Bionic arm opacity writer signature or patch failed.\r\n");
    Log(InstallPequodOpacity(base) ? "Pequod opacity writer hook ready.\r\n"
        : "Pequod opacity writer signature or patch failed.\r\n");
    const bool horseInstalled = InstallHorseVisibility(base + horseDitherBlockRva);
    Log(InstallLivingCharacterProximityFade(base) ? "Living-character camera fade hook ready.\r\n"
        : "Living-character camera fade signature or patch failed.\r\n");
    Log(InstallCorpseProximityFade(base) ? "Corpse camera fade hook ready.\r\n"
        : "Corpse camera fade signature or patch failed.\r\n");
    bool cutInHooksInstalled = false;
    bool attemptedCutInInstall = false;
    const bool slungWeaponHooksInstalled = InstallSlingWeaponHooks(base);
    if (!slungWeaponHooksInstalled)
        Log("Slung-primary weapon visibility signatures or patches failed.\r\n");
    Log(InstallAutomaticCoverHook(base) ? "Automatic cover entry hook ready.\r\n"
        : "Automatic cover entry signature or patch failed.\r\n");
    const bool climbCameraHooksInstalled = InstallClimbCameraHooks(base);
    if (!climbCameraHooksInstalled)
        Log("Climb camera signatures or patches failed.\r\n");
    const bool proneObserverInstalled = InstallProneTargetDispatch(base + proneTargetDispatchRva);
    if (!proneObserverInstalled)
        Log("Prone anchor target dispatch signature or patch failed.\r\n");
    proneGameImage = base;
    const bool sharedCameraInstalled = InstallSharedCameraHooks(base);
    Log(sharedCameraInstalled ? "Standing, crouched and prone camera hooks ready.\r\n"
        : "Shared camera signatures or patches failed.\r\n");
    Log(InstallDepthOfFieldHook(base) ? "Depth of field camera output hook ready.\r\n"
        : "Depth of field camera output signature or patch failed.\r\n");
    const bool renderPositionInstalled = InstallPequodRenderPosition(base);
    Log(renderPositionInstalled ? "Pequod render position hook ready.\r\n"
        : "Pequod render position signature or patch failed.\r\n");
    if (!InstallPlayerRenderLens(base))
        Log("Player render focal length signature or patch failed.\r\n");
    const bool nativeProneInstalled =
        InstallCameraTailCallback(base + aroundModeTailRva, 0x38, NativeProneManualModeChanged) &&
        InstallCameraTailCallback(base + aroundUpdateTailRva, 0x28, NativeProneTick);
    Log(nativeProneInstalled ? "Native prone camera and head anchor ready.\r\n"
        : "Native prone camera signature or patch failed.\r\n");
    const bool proneReadsInstalled = nativeProneInstalled && InstallProneOffsetReaders(base);
    if (!proneReadsInstalled)
        Log("Prone camera offset reader signatures or patches failed.\r\n");
    bool reportedProneOffsetRead = false;
    bool reportedPronePitchSuppressed = false;
    if (!InstallJeepCamera(base + jeepCameraBlockRva))
        Log("Jeep camera signature or patch failed.\r\n");
    if (!InstallCqcCamera(base + cqcHoldCameraBlockRva, cqcHoldCameraCode, 5))
        Log("CQC hold camera signature or patch failed.\r\n");
    if (!InstallCqcCamera(base + cqcStartCameraBlockRva, cqcStartCameraCode, 2))
        Log("CQC start camera signature or patch failed.\r\n");
    const BYTE *nativeCutsceneFlag = base + nativeCutsceneFlagRva;
    const bool headInstalled = InstallHeadVisibility(base + headGroupBlockRva, nativeCutsceneFlag);
    if (headInstalled)
        Log(InstallHeadRefresh(base + headRefreshBlockRva, nativeCutsceneFlag)
            ? "Head refresh supported at the native early-out.\r\n"
            : "Head refresh signature or patch failed.\r\n");
    Log(headInstalled
        ? "Head-group override supports the custom camera and native first-person views.\r\n"
        : "Head-group override signature or patch failed.\r\n");
    Log(InstallFaceVisibilityRefresh(base) ? "Face attachment visibility refresh hook ready.\r\n"
        : "Face attachment visibility refresh signature or patch failed.\r\n");
    Log(bodyInstalled
        ? "Equipment override enabled. Full body opacity follows custom mode.\r\n"
        : "Equipment override enabled. Body opacity signature or patch failed.\r\n");
    if (!horseInstalled)
        Log("D-Horse opacity signature or patch failed.\r\n");

    ULONGLONG lastStateRead = 0;
    CameraState previousState = CameraState::Inactive;
    LONG previousProneTarget = -1;
    int previousPlayerType = -1;
    LONG previousCinematicCamera = 0;
    LONG previousHideSling = 0;
    LONG previousClimbing = 0;
    LONG previousKeepHolding = 0;
    LONG previousProneMode = 0;
    bool previousCoverSticking = false;
    bool previousTraceCover = false;
    bool reportedBlockedCover = false;
    bool weaponPoseHooksInstalled = false;
    bool attemptedWeaponPoseInstall = false;
    const bool mouseInstalled = InstallMouseSensitivity(base);
    if (!mouseInstalled)
        Log("Mouse sensitivity signatures or patches failed.\r\n");
    unsigned previousSensitivity = 1000;
    CameraStateLine lastSnapshot{};
    for (;;)
    {
        const auto now = GetTickCount64();
        int playerType = -1;
        unsigned mouseSensitivity = 1000;
        LONG cinematicCamera = 0;
        LONG hideSling = 0;
        LONG climbing = 0;
        LONG keepHolding = 0;
        LONG proneMode = 0;
        bool coverSticking = false;
        bool traceCover = false;
        CameraStateLine snapshot{};
        auto state = ReadCameraState(FileTimeTicks(started), playerType, mouseSensitivity,
            cinematicCamera, hideSling, climbing, keepHolding, proneMode, coverSticking, traceCover, snapshot);
        // A writer refreshing the state file can momentarily interrupt a read.
        if (state == CameraState::Unavailable)
        {
            if (now - lastStateRead < 100)
            {
                state = previousState;
                playerType = previousPlayerType;
                mouseSensitivity = previousSensitivity;
                cinematicCamera = previousCinematicCamera;
                hideSling = previousHideSling;
                climbing = previousClimbing;
                keepHolding = previousKeepHolding;
                proneMode = previousProneMode;
                coverSticking = previousCoverSticking;
                traceCover = previousTraceCover;
            }
            else
            {
                state = CameraState::Inactive;
                cinematicCamera = 0;
                hideSling = 0;
                climbing = 0;
                keepHolding = 0;
                proneMode = 0;
                coverSticking = false;
                traceCover = false;
            }
        }
        else
            lastStateRead = now;

        UpdateCoverTrace(base, traceCover);
        if (!reportedBlockedCover && InterlockedCompareExchange(&automaticCoverBlocked, 0, 0))
        {
            Log("Automatic wall snap blocked for the local player.\r\n");
            reportedBlockedCover = true;
        }
        const bool mountedCamera = state == CameraState::Horse || state == CameraState::HorseStockDither;
        const bool customCamera = state == CameraState::Active || state == CameraState::Upright ||
            state == CameraState::Prone || mountedCamera;
        const bool nativeView = state == CameraState::NativeView;
        const LONG targetId = InterlockedCompareExchange(&proneTargetId, -1, -1);
        if (proneObserverInstalled && state == CameraState::Prone &&
            (previousState != CameraState::Prone || targetId != previousProneTarget))
        {
            char message[112];
            if (targetId < 0)
                Log("Prone anchor target: no named request reached the native dispatch yet.\r\n");
            else if (sprintf_s(message, "Prone anchor target: native game-object ID 0x%04lX.\r\n",
                static_cast<unsigned long>(targetId)) > 0)
                Log(message);
        }
        previousProneTarget = targetId;
        int cutsceneFlag = 0;
        const bool nativeCutscene = (customCamera || nativeView) &&
            ReadGameMemory(reinterpret_cast<uintptr_t>(base + nativeCutsceneFlagRva),
                &cutsceneFlag, sizeof(cutsceneFlag)) && (cutsceneFlag == 1 || cutsceneFlag == 2);
        const bool customPlay = customCamera && !nativeCutscene;
        InterlockedExchange(&suppressAutomaticCover, customPlay && !coverSticking);
        InterlockedExchange(&uprightCameraEnabled,
            sharedCameraInstalled && customPlay && state == CameraState::Upright);
        InterlockedExchange(&mountedCameraEnabled, sharedCameraInstalled && customPlay && mountedCamera);
        InterlockedExchange(&nativeProneMode, nativeProneInstalled && customPlay ? proneMode : 0);
        if ((!customPlay || proneMode != 2) &&
            InterlockedCompareExchange64(&proneOffsetCamera, 0, 0) != 0)
            InterlockedExchange64(&proneOffsetCamera, 0);
        if (proneReadsInstalled && !reportedProneOffsetRead &&
            InterlockedCompareExchange(&proneOffsetReadHits, 0, 0))
        {
            Log("Prone shoulder offset consumed at the native camera read.\r\n");
            reportedProneOffsetRead = true;
        }
        if (!reportedPronePitchSuppressed &&
            InterlockedCompareExchange(&pronePitchSuppressed, 0, 0))
        {
            Log("Automatic head-constraint pitch suppressed for the prone camera.\r\n");
            reportedPronePitchSuppressed = true;
        }
        const bool requestWeaponPose = customPlay && keepHolding;
        if (!requestWeaponPose)
            attemptedWeaponPoseInstall = false;
        else if (!weaponPoseHooksInstalled && !attemptedWeaponPoseInstall)
        {
            attemptedWeaponPoseInstall = true;
            weaponPoseHooksInstalled = InstallWeaponPoseHooks(base);
            InterlockedExchange(&weaponPoseHooksReady, weaponPoseHooksInstalled ? 1 : 0);
            Log(weaponPoseHooksInstalled ? "Weapon pose hooks installed.\r\n"
                : "Weapon pose signatures or patches failed.\r\n");
        }
        if (!requestWeaponPose && InterlockedCompareExchange64(&weaponPoseControlled, 0, 0))
            InterlockedExchange64(&weaponPoseControlled, 0);
        const bool verifiedModelTypes = playerType >= 0 && playerType <= 3;
        InterlockedExchange(&customCameraEnabled, customPlay);
        const LONG headEnabled = headInstalled && (customCamera || nativeView) && !nativeCutscene &&
            playerType >= 0 && playerType <= 6;
        if (InterlockedExchange(&headState.enabled, headEnabled) != headEnabled)
            Log(headEnabled ? "Head-group override active.\r\n"
                            : "Head-group override inactive.\r\n");

        const LONG bodyVisible = bodyInstalled && customPlay && verifiedModelTypes;
        if (InterlockedExchange(&customBodyVisible, bodyVisible) != bodyVisible)
            Log(bodyVisible ? "Full body opacity active in the custom camera.\r\n"
                            : "Stock body opacity active.\r\n");
        InterlockedExchange(&customHorseVisible, horseInstalled && !nativeCutscene &&
            (customCamera || nativeView) && state != CameraState::HorseStockDither);
        InterlockedExchange(&customNearbyModelsVisible, !nativeCutscene && (customCamera || nativeView));
        const LONG hideSlingEnabled = slungWeaponHooksInstalled && hideSling;
        if (hideSlingEnabled)
            RefreshSlungWeaponMeshes(base);
        if (InterlockedExchange(&hideSlungPrimary, hideSlingEnabled) != hideSlingEnabled)
        {
            if (!hideSlingEnabled)
                SetWeaponMeshes(slungWeaponMeshes, {});
            Log(hideSlingEnabled ? "Slung-primary weapon visibility override active.\r\n"
                                 : "Slung-primary weapon visibility override inactive.\r\n");
        }
        const bool requestCinematicOverride = cinematicCamera && !nativeCutscene;
        if (!requestCinematicOverride)
            attemptedCutInInstall = false;
        else if (!cutInHooksInstalled && !attemptedCutInInstall)
        {
            attemptedCutInInstall = true;
            cutInHooksInstalled = InstallCutInHooks(base);
            if (!cutInHooksInstalled)
                Log("Gameplay camera cut-in signatures or patches failed.\r\n");
        }
        const LONG cinematicEnabled = cutInHooksInstalled && requestCinematicOverride;
        if (InterlockedExchange(&disableCinematicCamera, cinematicEnabled) != cinematicEnabled)
            Log(cinematicEnabled ? "Gameplay camera cut-ins suppressed.\r\n"
                                 : "Gameplay camera cut-ins restored.\r\n");
        const LONG climbEnabled = climbCameraHooksInstalled && customPlay && climbing;
        if (InterlockedExchange(&climbCameraCorrection, climbEnabled) != climbEnabled)
            Log(climbEnabled ? "Climb camera correction active.\r\n"
                             : "Climb camera correction inactive.\r\n");
        if (mouseInstalled && mouseSensitivity != previousSensitivity)
        {
            LONG bits;
            const float multiplier = static_cast<float>(mouseSensitivity);
            std::memcpy(&bits, &multiplier, sizeof(bits));
            InterlockedExchange(&mouseMultiplierBits, bits);
        }
        previousSensitivity = mouseSensitivity;

        previousCinematicCamera = cinematicCamera;
        previousHideSling = hideSling;
        previousClimbing = climbing;
        previousKeepHolding = keepHolding;
        previousCoverSticking = coverSticking;
        previousTraceCover = traceCover;
        previousProneMode = proneMode;
        previousState = state;
        previousPlayerType = playerType;
        if (snapshot[0] && std::strcmp(snapshot.data(), lastSnapshot.data()) != 0)
        {
            QueueDiagnostic(DiagnosticFile::CameraState, snapshot.data());
            lastSnapshot = snapshot;
        }
        Sleep(30);
    }
}
}

namespace
{
using LuaPushInteger = void (*)(void *, intptr_t);
using LuaToInteger = intptr_t (*)(void *, int);

struct LeanLuaApi
{
    LuaPushInteger pushInteger = nullptr;
    LuaToInteger toInteger = nullptr;
};

LeanLuaApi FindLeanLuaApi()
{
    constexpr DWORD pushIntegerRva = 0x01A11880;
    constexpr DWORD toIntegerRva = 0x01A12120;
    constexpr BYTE pushSignature[] = {0x48, 0x8B, 0x41, 0x10, 0x0F, 0x57, 0xC0, 0xF2, 0x48, 0x0F, 0x2A, 0xC2};
    constexpr BYTE toSignature[] = {0x48, 0x83, 0xEC, 0x38, 0xE8, 0x77, 0x15, 0x00, 0x00, 0x83, 0x78, 0x08, 0x03};
    const BYTE *base = FindGameImage();
    if (!base || std::memcmp(base + pushIntegerRva, pushSignature, sizeof(pushSignature)) != 0 ||
        std::memcmp(base + toIntegerRva, toSignature, sizeof(toSignature)) != 0)
    {
        Log("Unsupported Lua API for native lean input.\r\n");
        return {};
    }
    return {reinterpret_cast<LuaPushInteger>(base + pushIntegerRva),
        reinterpret_cast<LuaToInteger>(base + toIntegerRva)};
}

const LeanLuaApi &GetLeanLuaApi()
{
    static const auto api = FindLeanLuaApi();
    return api;
}

bool GameHasInputFocus()
{
    DWORD foreground = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &foreground);
    return foreground == GetCurrentProcessId();
}

struct LeanCapture
{
    ULONGLONG deadline = 0;
    unsigned pressed = 0;
    bool armed = false;
};

LeanCapture leanCapture;
}

extern "C" __declspec(dllexport) int FoxGlass_BeginLeanCapture(void *lua)
{
    const auto &api = GetLeanLuaApi();
    if (!api.pushInteger)
        return 0;
    leanCapture = {GetTickCount64() + 8000, 0, false};
    api.pushInteger(lua, 1);
    return 1;
}

extern "C" __declspec(dllexport) int FoxGlass_PollLeanCapture(void *lua)
{
    const auto now = GetTickCount64();
    if (now >= leanCapture.deadline)
        return 0;
    if (!GameHasInputFocus())
    {
        leanCapture.armed = false;
        leanCapture.pressed = 0;
        return 0;
    }
    const DWORD controllerButtons = ReadLeanControllerButtons();
    if (!leanCapture.pressed)
    {
        unsigned pressed = 0;
        for (unsigned key = VK_LBUTTON; key <= lastLeanBinding; ++key)
        {
            if (IsLeanKey(key) && IsLeanInputDown(key, controllerButtons, now))
            {
                pressed = key;
                break;
            }
        }
        if (!pressed)
            leanCapture.armed = true;
        else if (leanCapture.armed)
            leanCapture.pressed = pressed;
        return 0;
    }
    if (IsLeanInputDown(leanCapture.pressed, controllerButtons, now))
        return 0;
    GetLeanLuaApi().pushInteger(lua, leanCapture.pressed);
    leanCapture = {};
    return 1;
}

extern "C" __declspec(dllexport) int FoxGlass_ReadLeanInputs(void *lua)
{
    const auto &api = GetLeanLuaApi();
    if (!api.toInteger || !GameHasInputFocus())
        return 0;
    const auto getBinding = [&](int index) -> unsigned {
        const auto value = api.toInteger(lua, index);
        if (value < 0 || value > lastLeanBinding || !IsLeanKey(static_cast<unsigned>(value)))
            return 0;
        return static_cast<unsigned>(value);
    };
    const auto left = getBinding(1);
    const auto right = getBinding(2);
    const DWORD controllerButtons = (left >= 256 && left < firstWheelLeanBinding) ||
        (right >= 256 && right < firstWheelLeanBinding) ? ReadLeanControllerButtons() : 0;
    const auto now = GetTickCount64();
    const unsigned mask = (IsLeanInputDown(left, controllerButtons, now) ? 1u : 0u) |
        (IsLeanInputDown(right, controllerButtons, now) ? 2u : 0u);
    api.pushInteger(lua, mask);
    return 1;
}

namespace
{
using LuaToString = const char *(*)(void *, int, size_t *);

LuaToString GetLuaToString()
{
    static const auto toString = []() -> LuaToString {
        constexpr DWORD toStringRva = 0x01A12150;
        constexpr BYTE signature[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10,
            0x57, 0x48, 0x83, 0xEC, 0x20, 0x49, 0x8B, 0xD8};
        const auto *image = FindGameImage();
        return image && std::memcmp(image + toStringRva, signature, sizeof(signature)) == 0
            ? reinterpret_cast<LuaToString>(image + toStringRva) : nullptr;
    }();
    return toString;
}
}

extern "C" __declspec(dllexport) int FoxGlass_PublishCameraState(void *lua)
{
    const auto toString = GetLuaToString();
    const auto &api = GetLeanLuaApi();
    if (!toString || !api.pushInteger)
        return 0;
    size_t length = 0;
    const char *line = toString(lua, 1, &length);
    if (!line || !length || length >= publishedCameraState.size())
        return 0;
    const bool vehicleCamera = std::strstr(line, " camera=vehicle ") != nullptr;
    const bool anchorToAction = vehicleCamera || std::strstr(line, " camera=toilet ");
    if (std::strstr(line, " camera=prep") || std::strstr(line, " camera=customize") ||
        std::strstr(line, " camera=vehicle-idroid") || vehicleCamera)
        InterlockedExchange(&disableCinematicCamera, 0);
    int lens = 0, headDistance = 0;
    const char *lensSettings = std::strstr(line, " lens=");
    if (!lensSettings || sscanf_s(lensSettings, " lens=%d headDistance=%d", &lens, &headDistance) != 2 ||
        lens < 157 || lens > 2063000 || headDistance < -1220 || headDistance > 780)
    {
        lens = 0;
        headDistance = 0;
    }
    if (renderLensMicrometres != lens)
        InterlockedExchange(&renderLensMicrometres, lens);
    if (headDistanceMillimetres != headDistance)
        InterlockedExchange(&headDistanceMillimetres, headDistance);
    LONG anchor = NoHeadAnchor;
    if (anchorToAction)
        anchor = ActionHeadAnchor;
    else if (std::strstr(line, " camera=pequod "))
        anchor = PequodHeadAnchor;
    else if (lens > 0 && std::strstr(line, " camera=custom "))
        anchor = GameplayHeadAnchor;
    if (anchor == GameplayHeadAnchor)
    {
        int offset[3]{};
        const char *position = std::strstr(line, " headOffset=");
        if (position)
            sscanf_s(position, " headOffset=%d,%d,%d", &offset[0], &offset[1], &offset[2]);
        for (size_t axis = 0; axis < std::size(offset); ++axis)
        {
            const LONG value = std::clamp(offset[axis], -1200, 1200);
            if (headOffsetMillimetres[axis] != value)
                InterlockedExchange(&headOffsetMillimetres[axis], value);
        }
    }
    if (headCameraAnchor != anchor)
        InterlockedExchange(&headCameraAnchor, anchor);
    const LONG aiming = std::strstr(line, " camera=native") ||
        std::strstr(line, " hold=1 ") || std::strstr(line, " moveAim=1 ");
    if (showSlungPrimaryWhileAiming != aiming)
        InterlockedExchange(&showSlungPrimaryWhileAiming, aiming);
    PublishCameraState(line, length);
    static BYTE *const image = FindGameImage();
    if (image && weaponPoseHooksReady)
        UpdateWeaponPose(image, std::strstr(line, " raised=1 ") != nullptr);
    api.pushInteger(lua, 1);
    return 1;
}

extern "C" __declspec(dllexport) int FoxGlass_QueueLuaLog(void *lua)
{
    const auto toString = GetLuaToString();
    const auto &api = GetLeanLuaApi();
    if (!toString || !api.pushInteger)
        return 0;
    size_t length = 0;
    const char *line = toString(lua, 1, &length);
    if (!line || !length || length >= CameraStateLine{}.size())
        return 0;
    QueueDiagnostic(DiagnosticFile::LuaLog, line);
    api.pushInteger(lua, 1);
    return 1;
}

extern "C" __declspec(dllexport) int FoxGlass_ReadHeadCameraPosition(void *lua)
{
    using LuaPushNumber = void (*)(void *, double);
    static BYTE *const image = FindGameImage();
    constexpr DWORD pushNumberRva = 0x01A11950;
    constexpr BYTE signature[] = {0x48, 0x8B, 0x41, 0x10, 0xF2, 0x0F, 0x11, 0x08, 0xC7, 0x40, 0x08, 0x03};
    static const auto push = image && std::memcmp(image + pushNumberRva, signature, sizeof(signature)) == 0
        ? reinterpret_cast<LuaPushNumber>(image + pushNumberRva) : nullptr;
    std::array<float, 3> position;
    const auto camera = push ? ReadCameraHeadPosition(image, position) : 0;
    if (!camera)
        return 0;
    for (const float value : position)
        push(lua, value);
    // Continue can leave camera mode 4 active for another update. It discards
    // the stock rotation packet even when the request writer accepts it.
    std::array<float, 2> rotation{};
    const bool rotationReady = ReadModelField<DWORD>(camera, playerCameraModeOffset) == 5 &&
        (ReadModelField<DWORD>(camera, 0xD38) & 0x3003) == 0 &&
        (ReadModelField<DWORD>(camera, 0x204) & 0x200) == 0 &&
        ReadGameMemory(camera + 0x270, rotation.data(), sizeof(rotation)) &&
        std::isfinite(rotation[0]) && std::isfinite(rotation[1]);
    push(lua, rotationReady ? 1.0 : 0.0);
    push(lua, rotation[0]);
    push(lua, rotation[1]);
    return 6;
}

extern "C" __declspec(dllexport) int FoxGlass_UpdateAttachedVisibility(void *lua)
{
    static BYTE *const image = FindGameImage();
    const auto &api = GetLeanLuaApi();
    if (image && api.toInteger)
    {
        const int demo = NativeField<int>(image, nativeCutsceneFlagRva);
        const bool gameplay = demo != 1 && demo != 2;
        const bool hideFace = gameplay && api.toInteger(lua, 1) == 1;
        const bool opaqueArm = gameplay && api.toInteger(lua, 2) == 1;
        const bool hideGoggles = gameplay && api.toInteger(lua, 3) == 1;
        const bool hideChest = gameplay && api.toInteger(lua, 4) == 1;
        static bool visibilityPending = false;
        static HeadMeshVisibility faceVisibility, bodyHeadVisibility;
        if (hideFace || opaqueArm || hideGoggles || hideChest || visibilityPending)
        {
            const auto models = FindPlayerModels(image);
            const auto face = FindPlayerFaceModel(image, models);
            const auto body = ReadModelField<uintptr_t>(models, 0x2D0);
            const auto previousFace = static_cast<uintptr_t>(InterlockedCompareExchange64(&hiddenFaceModel, 0, 0));
            if (previousFace && (!hideFace || previousFace != face))
                InterlockedExchange64(&hiddenFaceModel, 0);
            const bool faceHidden = UpdateHeadMeshVisibility(image, face, hideFace, true, faceVisibility);
            if (hideFace && faceHidden && faceVisibility.identity[0] == face && previousFace != face)
                InterlockedExchange64(&hiddenFaceModel, static_cast<LONG64>(face));
            const bool bodyHeadHidden = UpdateHeadMeshVisibility(image, body, hideFace, false, bodyHeadVisibility);
            UpdateBionicArmOpacity(image, face, opaqueArm);
            const bool gogglesHidden = UpdateGogglesVisibility(image, models, hideGoggles);
            const bool chestHidden = UpdateChestVisibility(image, models, hideChest);
            visibilityPending = faceHidden || bodyHeadHidden || opaqueArm || gogglesHidden || chestHidden;
        }
    }
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        HANDLE thread = CreateThread(nullptr, 0, RunProbe, instance, 0, nullptr);
        if (thread == nullptr)
            return FALSE;
        CloseHandle(thread);
    }
    return TRUE;
}
