// KMRP's art, unpacked from its art pack into a cache of KMRP's own and registered
// through the game's resource manager. Never writes the player's Override.
//
// The pack, kmrp-assets.pack beside this module in the game's patches folder
// (tools/kmrp_pack.py writes it, K1AssetPack.cpp reads it), names every file of every
// resolution's set with its SHA-256, and stores only the files this module cannot
// make: the build ran the blend helper below for every set and left out each file the
// helper writes exactly as the set has it (tools/build_native_assets.py). So a set is
// produced in three steps (BuildSet): the files the pack holds are written, the helper
// writes the rest, and every file is held against the set's index. Until 2026-10-05
// every file was stored (KNAST001, 243 MB of a 249 MB patch); until 2026-10-19 the
// stored files were a bank inside this module (KNAST002, XPRESS, 109 MB of 113 MB),
// which the pack replaced at 56 MB, so the installer that carries it is half the size
// (the maintainer, 2026-10-19: "have the smallest possible installer"). The installer
// also has every size the display offers made before the game first starts
// (KmrpRuntimeAssetsPrepare), and the game does the same for any it has not
// (Prebuild).
//
// The cache is kept between runs (2026-10-19, as the Mac's since 2026-10-08,
// macos/patches/kmrp-assets/assets.cpp, whose design this follows):
// %LOCALAPPDATA%\KMRP\cache\<build>\, <build> being the first 16 characters of the
// bank's identity, so a new build starts a new cache and the old ones are removed.
//
//     store\            the common files, unpacked once
//     sets\<W>x<H>\     a size's set, made the first time the size is used: the bank's
//                       files, the helper's, the bank's again where the helper's differ,
//                       and what KMRP makes from the player's own game for that height
//     fonts\            the fonts at each size they have been drawn at, made once each
//     gui-blend.bin     the blend helper's table, which it reads from a file
//     art-<pid>\        this run's links to store\, but for what Override has
//     fonts-<pid>\      this run's fonts at the sizes in use (links to fonts\)
//     set-<pid>-<n>\    this run's links to a set, one folder for each registration
//
// Until then every launch unpacked and checked every common file into a new folder in
// %TEMP%, and every change of resolution did it again: measured on the maintainer's PC
// on 2026-10-19, 14.0 s for the files at a start at 3440x1440 and 7.0 to 9.5 s at a
// change of size, 2.9 s of each change going to common files that never change. A
// set's layouts are made with the fonts at the default text size, as the build makes
// them (build_native_assets.shared_font_txi), so a set depends on its size alone; the
// text size is the fonts' business (the maintainer, 2026-10-19: "these should be
// independent"). Until then the helper measured captions with the fonts at the text
// size in use, which made a set's helper-made files differ from the build's.
#include "K1RuntimeAssets.h"
#include "K1RuntimeEngine.h"
#include "NativeAssets.generated.h"
#include "KmrpOptions.h"
#include "K1AssetPack.h"
#include "K1CodePage.h"
#include "K1AtlasCompact.h"
#include "K1PartyRosterGui.h"
#include "K1PartyRosterState.h"
#include "K1ResourceFolder.h"
#include "K1TextOptions.h"
#include "K1TextOptionsPolicy.h"
#include <windows.h>
#include <bcrypt.h>
#include "K1Sha256.h"
#include "K1TempFolders.h"
#include <array>
#include <list>
#include <map>
#include <memory>
#include <new>
#include <set>
#include <vector>
#include <string>
#include <cctype>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <sstream>
#include <iomanip>

#include "../../macos/tools/kmrp-embedded.h"

namespace {
using Key = KmrpPack::Key;
using Entry = KmrpPack::Entry;
using Group = KmrpPack::Group;
// The art pack's index (Initialize), and the pack, open for the run.
std::map<Key, KmrpPack::Object> objects;
std::vector<Group> groups;
std::vector<KmrpPack::Block> blocks;
Key tableKey{};
HANDLE packFile = INVALID_HANDLE_VALUE;
bool packTried = false;                  // looked for once, until ClosePack
HANDLE runLock = INVALID_HANDLE_VALUE;   // root\run-<pid>.lock (Running)
std::wstring root;        // %LOCALAPPDATA%\KMRP\cache\<build>
std::wstring store;       // root\store
std::wstring cache;       // root\art-<pid>: this run's common files (KmrpRuntimeAssetDirectory)
std::wstring fontsView;   // root\fonts-<pid>
std::wstring setView;     // the newest size's folder as the game is shown it (KmrpRuntimeLayoutDirectory):
                          // root\sets\<W>x<H>, or root\set-<pid>-<n> of links
std::wstring rosterView;  // root\roster-<pid>-<n>: the party roster adapted for it, when there is one
int generation = 0;
int currentWidth = 0, currentHeight = 0;
// The sizes whose set this run has made for the game, under buildLock. Prebuild leaves
// them alone: a set not sealed (an art helper failed) is remade from scratch, and Build
// first empties the folder, which the game lists once and reads while that thread works
// (docs/crash-audit-2026-12.md, C-04). The game's own thread remakes it when it returns
// to the size, with nothing reading meanwhile.
std::vector<std::pair<int, int>> givenSizes;
bool registered = false;  // the common files and the fonts given to the game
// The blend helper and the game-art helpers keep their state in globals, so one size is
// made at a time, by the game's thread or the one that makes sizes ahead (Prebuild).
SRWLOCK buildLock = SRWLOCK_INIT;
struct Locked {
    Locked() { AcquireSRWLockExclusive(&buildLock); }
    ~Locked() { ReleaseSRWLockExclusive(&buildLock); }
};
// True only after adapting the supplied roster GUI successfully for this size.
bool managedPartyRoster = false;

const wchar_t kLockSuffix[] = L".lock";

std::wstring Pid() { return std::to_wstring(GetCurrentProcessId()); }

bool IsDirectory(const std::wstring& path)
{
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) &&
           !(attributes & FILE_ATTRIBUTE_REPARSE_POINT);
}

// The plain files directly in a folder, or its folders.
std::vector<std::wstring> Names(const std::wstring& directory, bool folders = false)
{
    std::vector<std::wstring> names;
    WIN32_FIND_DATAW found{};
    HANDLE search = FindFirstFileW((directory + L"\\*").c_str(), &found);
    if (search == INVALID_HANDLE_VALUE) return names;
    do {
        const bool folder = (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        if (folder && (!wcscmp(found.cFileName, L".") || !wcscmp(found.cFileName, L".."))) continue;
        if (folder == folders && !(found.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) names.push_back(found.cFileName);
    } while (FindNextFileW(search, &found));
    FindClose(search);
    return names;
}

// One of the cache's folders, which hold plain files only, and the folder itself.
void RemoveFlat(const std::wstring& directory)
{
    if (!IsDirectory(directory)) return;
    for (const auto& name : Names(directory)) {
        const std::wstring path = directory + L"\\" + name;
        SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
        DeleteFileW(path.c_str());
    }
    RemoveDirectoryW(directory.c_str());
}

// Whether a game is running that made a folder of the cache: it holds run-<pid>.lock
// open, delete on close, for its life. A lock that can be deleted is a game's that is
// gone (and is deleted with that).
bool Running(const std::wstring& folder, const std::wstring& pid)
{
    if (pid == Pid()) return true;
    const std::wstring lock = folder + L"\\run-" + pid + L".lock";
    return GetFileAttributesW(lock.c_str()) != INVALID_FILE_ATTRIBUTES && !DeleteFileW(lock.c_str());
}

// The caches of other builds, once no game of theirs runs, and this cache's folders of
// games that are no longer running: their links, and a set or font they left half made.
void RemoveStale(const std::wstring& parent, const std::wstring& build)
{
    for (const auto& name : Names(parent, true)) {
        if (name == build || name.size() != 16 || name.find_first_not_of(L"0123456789abcdef") != std::wstring::npos) continue;
        const std::wstring old = parent + L"\\" + name;
        bool busy = false;
        for (const auto& file : Names(old)) {
            if (file.compare(0, 4, L"run-") != 0) continue;
            const std::wstring pid = file.substr(4, file.find(L'.') - 4);
            if (Running(old, pid)) busy = true;
        }
        if (busy) continue;
        for (const auto& inner : Names(old, true)) {
            const std::wstring path = old + L"\\" + inner;
            for (const auto& deeper : Names(path, true)) RemoveFlat(path + L"\\" + deeper);
            RemoveFlat(path);
        }
        RemoveFlat(old);
    }
    const std::wstring here = parent + L"\\" + build;
    for (const auto& name : Names(here, true)) {
        std::wstring pid;
        if (!name.compare(0, 4, L"art-")) pid = name.substr(4);
        else if (!name.compare(0, 6, L"fonts-")) pid = name.substr(6);
        else if (!name.compare(0, 4, L"set-")) pid = name.substr(4, name.find(L'-', 4) - 4);
        else if (!name.compare(0, 7, L"roster-")) pid = name.substr(7, name.find(L'-', 7) - 7);
        else continue;
        if (!Running(here, pid)) RemoveFlat(here + L"\\" + name);
    }
    for (const auto* folder : {L"\\sets", L"\\fonts"}) {
        const std::wstring path = here + folder;
        for (const auto& name : Names(path, true)) {
            const std::size_t at = name.find(L".tmp");
            if (at != std::wstring::npos && !Running(here, name.substr(at + 4))) RemoveFlat(path + L"\\" + name);
        }
        for (const auto& name : Names(path)) {
            const std::size_t at = name.find(L".tmp");
            if (at != std::wstring::npos && !Running(here, name.substr(at + 4))) DeleteFileW((path + L"\\" + name).c_str());
        }
    }
}

// The old caches removed on a thread of their own, at background priority: the per-launch
// folders in %TEMP% of builds before 2026-10-19 (each with the font atlas every size has), and
// RemoveStale's. The game calls Initialize from DllMain, under the loader lock, and the first
// start after an update can have a whole build's cache to delete. A thread made in DllMain
// starts only once the lock is let go. Until 2026-12-05 both ran there (audit F-01). Nothing
// waits for the sweep: it skips this run's own folders (Running), and a sweep cut short by the
// process ending is finished by the next start.
struct StaleSweep { std::wstring temp, parent, build; };

DWORD WINAPI SweepStale(void* argument)
{
    const std::unique_ptr<StaleSweep> sweep(static_cast<StaleSweep*>(argument));
    SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);
    if (!sweep->temp.empty())
        KmrpRemoveStaleCaches(sweep->temp, L"KMR*.tmp", L"dialogfont16x16.txi", kLockSuffix, L".reserved.txt");
    RemoveStale(sweep->parent, sweep->build);
    return 0;
}

void SweepStaleLater(const std::wstring& temp, const std::wstring& parent, const std::wstring& build)
{
    auto* sweep = new (std::nothrow) StaleSweep{temp, parent, build};
    if (!sweep) return;
    if (HANDLE thread = CreateThread(nullptr, 64 * 1024, SweepStale, sweep, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr))
        CloseHandle(thread);
    else
        SweepStale(sweep);   // no thread: as before, here
}

// Bytes of the pack from `offset`, as many as `out` holds.
bool ReadAt(HANDLE file, std::uint32_t offset, std::vector<unsigned char>& out)
{
    OVERLAPPED at{};
    at.Offset = offset;
    DWORD got = 0;
    return ReadFile(file, out.data(), static_cast<DWORD>(out.size()), &got, &at) && got == out.size();
}

bool Initialize()
{
    if (!groups.empty()) return true;
    // Looked for once a run: a pack that is missing or another build's stays so.
    if (packTried) return false;
    packTried = true;
    // The art pack beside this module, in the game's patches folder, where the installer
    // writes it (tools/kmrp_pack.py); or in the game's patches folder when the module is
    // elsewhere, as the installer's copy is when it prepares the art
    // (KmrpRuntimeAssetsPrepare). Its index read now, a file's block when the file is
    // needed (Decode). Held open for the run, shared for deleting: an installer may remove
    // or replace it while a game runs, and this run keeps the file it opened.
    HMODULE module = nullptr;
    wchar_t path[MAX_PATH];
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&Initialize), &module)) return false;
    const DWORD named = GetModuleFileNameW(module, path, MAX_PATH);
    wchar_t* slash = named && named < MAX_PATH ? wcsrchr(path, L'\\') : nullptr;
    if (!slash || !KmrpSetFileName(path, slash, L"kmrp-assets.pack")) return false;
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                              FILE_FLAG_RANDOM_ACCESS, nullptr);
    if (file == INVALID_HANDLE_VALUE && KmrpGamePath(path, L"patches\\kmrp-assets.pack"))
        file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                           FILE_FLAG_RANDOM_ACCESS, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        KmrpRuntimeLog("[KMRP] kmrp-assets.pack is not in the patches folder beside kmrp.dll, so KMRP's interface "
                       "cannot be made: install KMRP with its installer, which writes it");
        return false;
    }
    LARGE_INTEGER fileSize{};
    std::vector<unsigned char> index(KmrpPack::kHeaderSize);
    Key identity{};
    std::uint32_t start = 0;
    KmrpPack::Index parsed;
    bool ok = GetFileSizeEx(file, &fileSize) && ReadAt(file, 0, index) &&
              KmrpPack::ReadHeader(index.data(), index.size(), identity, start) && start <= fileSize.QuadPart;
    if (ok) {
        // The pack this module was built with, and no other: a module put in by hand beside
        // an older pack would name files the pack does not have.
        const std::string text = KmrpPack::IdentityText(identity);
        ok = std::wstring(text.begin(), text.end()) == KMRP_ASSET_BUILD;
        if (!ok) KmrpRuntimeLog("[KMRP] kmrp-assets.pack is from another build of KMRP than kmrp.dll: install KMRP again");
    }
    if (ok) {
        index.resize(start);
        ok = ReadAt(file, 0, index) &&
             KmrpPack::ReadIndex(index.data(), index.size(), static_cast<std::uint64_t>(fileSize.QuadPart), parsed) &&
             parsed.groups.size() == 67;
    }
    // The common files are all stored. A set's may be left to the blend helper.
    for (const auto& group : parsed.groups) {
        if (!ok || group.width != 0) continue;
        for (const auto& entry : group.entries) if (!parsed.objects.count(entry.key)) ok = false;
    }
    if (!ok) {
        CloseHandle(file);
        KmrpRuntimeLog("[KMRP] kmrp-assets.pack cannot be read");
        return false;
    }
    wchar_t temp[MAX_PATH]{};
    GetTempPathW(MAX_PATH, temp);
    // The cache, under %LOCALAPPDATA% (or %TEMP% where that is not set), named after
    // the pack, so a new build starts a new one (RemoveStale removes the old).
    wchar_t local[MAX_PATH];
    const DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH);
    std::wstring parent = length && length < MAX_PATH ? std::wstring(local) : std::wstring(temp);
    if (parent.empty()) { CloseHandle(file); return false; }
    if (parent.back() != L'\\') parent += L'\\';
    parent += L"KMRP";
    CreateDirectoryW(parent.c_str(), nullptr);
    parent += L"\\cache";
    CreateDirectoryW(parent.c_str(), nullptr);
    const std::wstring build = std::wstring(KMRP_ASSET_BUILD).substr(0, 16);
    root = parent + L"\\" + build;
    // Created first and looked for after: the installer's workers start together, and one
    // that saw no folder lost the race to create it and gave up its share (2026-11-03).
    if (!CreateDirectoryW(root.c_str(), nullptr) && !IsDirectory(root)) { CloseHandle(file); return false; }
    CreateDirectoryW((root + L"\\sets").c_str(), nullptr);
    CreateDirectoryW((root + L"\\fonts").c_str(), nullptr);
    // Held for the life of the process and deleted with it, even on a crash: a later
    // run reads a lock it can delete as "that game is gone" (Running).
    runLock = CreateFileW((root + L"\\run-" + Pid() + kLockSuffix).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                          FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    // After the run lock, so that the sweep sees this run as running.
    SweepStaleLater(temp, parent, build);
    store = root + L"\\store";
    cache = root + L"\\art-" + Pid();
    fontsView = root + L"\\fonts-" + Pid();
    objects.swap(parsed.objects);
    groups.swap(parsed.groups);
    blocks.swap(parsed.blocks);
    tableKey = parsed.table;
    packFile = file;
    return true;
}

// Blocks that hold several files, kept unpacked while their files are asked for one at a
// time (a size's set, the common files), newest first, up to kKeepUnpacked bytes; let go
// once the work is done (ForgetUnpacked). A file that is a block of its own is unpacked
// straight into the caller's buffer.
SRWLOCK packLock = SRWLOCK_INIT;
std::list<std::pair<std::uint32_t, std::vector<unsigned char>>> unpacked;
std::size_t unpackedBytes = 0;
const std::size_t kKeepUnpacked = 48u << 20;

bool UnpackBlock(std::uint32_t number, std::vector<unsigned char>& out)
{
    const auto& block = blocks[number];
    std::vector<unsigned char> stored(block.stored);
    out.resize(block.size);
    return ReadAt(packFile, block.offset, stored) && KmrpPack::Unpack(block, stored.data(), out.data());
}

bool Decode(const Key& key, std::vector<unsigned char>& output)
{
    auto found = objects.find(key);
    if (found == objects.end()) return false;
    const auto& object = found->second;
    const auto& block = blocks[object.block];
    bool ok = false;
    AcquireSRWLockExclusive(&packLock);
    if (object.offset == 0 && object.size == block.size) {
        ok = UnpackBlock(object.block, output);
    } else {
        auto kept = std::find_if(unpacked.begin(), unpacked.end(),
                                 [&](const std::pair<std::uint32_t, std::vector<unsigned char>>& b) { return b.first == object.block; });
        if (kept != unpacked.end()) {
            unpacked.splice(unpacked.begin(), unpacked, kept);
            ok = true;
        } else {
            std::vector<unsigned char> data;
            if (UnpackBlock(object.block, data)) {
                unpackedBytes += data.size();
                unpacked.emplace_front(object.block, std::move(data));
                while (unpackedBytes > kKeepUnpacked && unpacked.size() > 1) {
                    unpackedBytes -= unpacked.back().second.size();
                    unpacked.pop_back();
                }
                ok = true;
            }
        }
        if (ok) {
            const auto& data = unpacked.front().second;
            output.assign(data.begin() + object.offset, data.begin() + object.offset + object.size);
        }
    }
    ReleaseSRWLockExclusive(&packLock);
    Key measured;
    return ok && KmrpPack::Unfilter(object.filter, output.data(), output.size()) &&
           KmrpSha256(output.data(), static_cast<unsigned>(output.size()), measured) && measured == key;
}

void ForgetUnpacked()
{
    AcquireSRWLockExclusive(&packLock);
    unpacked.clear();
    unpackedBytes = 0;
    ReleaseSRWLockExclusive(&packLock);
}

// The pack and the run's lock let go, when the installer has finished preparing: it may
// write the pack again in the same session (a reinstall), and the lock would otherwise
// mark the cache in use until the installer closes. The next Initialize starts afresh.
void ClosePack()
{
    ForgetUnpacked();
    if (packFile != INVALID_HANDLE_VALUE) CloseHandle(packFile);
    if (runLock != INVALID_HANDLE_VALUE) CloseHandle(runLock);
    packFile = runLock = INVALID_HANDLE_VALUE;
    objects.clear();
    groups.clear();
    blocks.clear();
    packTried = false;
}

bool Read(const std::wstring& path, std::vector<unsigned char>& output)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    bool ok = GetFileSizeEx(file, &size) && size.QuadPart >= 0 && size.QuadPart < (256u << 20);
    if (ok) {
        output.resize(static_cast<std::size_t>(size.QuadPart)); DWORD got;
        ok = ReadFile(file, output.data(), static_cast<DWORD>(output.size()), &got, nullptr) && got == output.size();
    }
    CloseHandle(file); return ok;
}

// A new file, never written through an existing one: a folder of links shares its
// files with the cache, so writing into one would change the cache's. `known`: the
// bytes' SHA-256, held against what is read back.
bool WriteNew(const std::wstring& path, const std::vector<unsigned char>& bytes, const Key* known = nullptr)
{
    SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL);
    DeleteFileW(path.c_str());
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD size = 0;
    const bool ok = WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &size, nullptr) && size == bytes.size();
    CloseHandle(file);
    if (!ok || !known) return ok;
    std::vector<unsigned char> actual; Key measured;
    return Read(path, actual) && KmrpSha256(actual.data(), static_cast<unsigned>(actual.size()), measured) && measured == *known;
}

// A cached file shown in one of this run's folders: a hard link, which costs no copy
// (NTFS, and Wine on Linux file systems), or a copy where the file system has none.
bool Link(const std::wstring& from, const std::wstring& to)
{
    SetFileAttributesW(to.c_str(), FILE_ATTRIBUTE_NORMAL);
    DeleteFileW(to.c_str());
    return CreateHardLinkW(to.c_str(), from.c_str(), nullptr) || CopyFileW(from.c_str(), to.c_str(), TRUE);
}

// What a folder holds, its files and their bytes, which the marker records.
std::string Contents(const std::wstring& directory)
{
    unsigned long long files = 0, bytes = 0;
    WIN32_FIND_DATAW found;
    HANDLE search = FindFirstFileW((directory + L"\\*").c_str(), &found);
    if (search == INVALID_HANDLE_VALUE) return {};
    do {
        if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        ++files;
        bytes += (static_cast<unsigned long long>(found.nFileSizeHigh) << 32) | found.nFileSizeLow;
    } while (FindNextFileW(search, &found));
    FindClose(search);
    return std::to_string(files) + " " + std::to_string(bytes) + "\n";
}

// A folder is complete when the marker beside it (never inside: the game lists the
// folder as resources) holds the text it was finished with and what it held then. Built
// under another name and renamed, so a run cut short leaves nothing that looks finished.
// The text alone until 2026-11-01: a file taken out afterwards, by a virus scanner say,
// was never made again (Test-AssetPrepare case 8).
bool Complete(const std::wstring& directory, const std::string& stamp)
{
    std::vector<unsigned char> text;
    return IsDirectory(directory) && Read(directory + L".complete", text) &&
           std::string(text.begin(), text.end()) == stamp + Contents(directory);
}

// `seal` false after the fill: the folder is used, but not marked finished.
template<class Fill>
bool Build(const std::wstring& directory, const std::string& stamp, Fill fill, const bool* seal = nullptr)
{
    if (Complete(directory, stamp)) return true;
    const std::wstring work = directory + L".tmp" + Pid();
    DeleteFileW((directory + L".complete").c_str());
    RemoveFlat(directory);
    RemoveFlat(work);
    if (IsDirectory(directory) || !CreateDirectoryW(work.c_str(), nullptr)) return false;
    if (!fill(work) || !MoveFileExW(work.c_str(), directory.c_str(), 0)) {
        RemoveFlat(work);
        return false;
    }
    if (seal && !*seal) return true;
    const std::string marker = stamp + Contents(directory);
    return WriteNew(directory + L".complete", std::vector<unsigned char>(marker.begin(), marker.end()));
}

// A folder's path for the game's resource manager; the helpers take UTF-8 (Utf8Path) and need
// none of this. KMRP's cache is under %LOCALAPPDATA%, so its path holds the Windows user name
// (KmrpNarrowPathK1, K1ResourceFolder.h, says what is done with one the code page lacks).
std::string Narrow(const std::wstring& path)
{
    const std::string text = KmrpNarrowPathK1(path);
    static bool told = false;
    if (text.empty() && !path.empty() && !told) {
        told = true;
        KmrpRuntimeLog("[KMRP] a folder's name has a character this system's code page lacks and its drive keeps no "
                       "short names: KMRP cannot give it to the game");
    }
    return text;
}

// A path as UTF-8, for the helpers that take it so (kmrp-guiadapt.c, whose kmrp_fopen opens it
// as UTF-16): any character, any length. Since 2026-10-30; the code-page path above made
// live layout skip every screen where a user name or the game folder had a character the
// system's code page lacks.
// gui-blend.bin, beside the cache's folders: the blend helper reads it from a file.
bool TablePath(std::string& path)
{
    const std::wstring wide = root + L"\\gui-blend.bin";
    path = KmrpUtf8PathK1(wide);
    if (path.empty()) return false;
    if (GetFileAttributesW(wide.c_str()) != INVALID_FILE_ATTRIBUTES) return true;
    std::vector<unsigned char> table;
    const std::wstring work = wide + L".tmp" + Pid();
    if (Decode(tableKey, table) && WriteNew(work, table, &tableKey) && MoveFileExW(work.c_str(), wide.c_str(), 0)) return true;
    // Another of the installer's workers (KmrpRuntimeAssetsPrepare) wrote it first.
    DeleteFileW(work.c_str());
    return GetFileAttributesW(wide.c_str()) != INVALID_FILE_ATTRIBUTES;
}

// A folder given to the game under an alias of its own (K1ResourceFolder.h).
bool RegisterFolder(const std::wstring& folder, const std::string& alias)
{
    return KmrpGiveFolderK1(Narrow(folder), alias);
}

std::wstring Lower(std::wstring text)
{
    if (!text.empty()) CharLowerBuffW(&text[0], static_cast<DWORD>(text.size()));
    return text;
}

// The player's Override comes before KMRP's files (the maintainer's decision,
// 2026-10-11, after a player's own Override files had no effect). The game searches
// the directory registered last first (CExoResMan::AddKeyTable, 0x00406E20, links a
// new table at the head of its list with 0x005E9D70), and this module's is
// registered after Override, so until then KMRP's file won whenever both had one.
//
// The order of the directories is left as it is, and a file the player has in
// Override is left out of the folders the game is shown (OverrideHas, since
// 2026-10-19 when this run's folders are made; until then it was deleted from the one
// folder after it was written): that also covers a texture in the other format, which
// the order alone would not (the game prefers a .tpc to a .tga wherever each is). A
// texture is one thing with its .txi: a .tga or .tpc in Override leaves out KMRP's
// .tga, .tpc and .txi of that name. The cache itself keeps every file. The fonts are the
// exception since 2026-11-08: their folder holds what the style chosen shows, Override's
// fonts under Modded Font and KMRP's own under the others (ApplyTextPreferences).
//
// Override is listed once, as the game lists it once: a file put there while the
// game runs is not seen by either.
// The glyph height KMRP's own font of each name has at the size in use, for the
// fonts Override supplies in its place (lower-case names, without extension).
std::map<std::string, float> overrideFontHeights;
const char* const fontNames[] = {
    "dialogfont10x10", "dialogfont10x10a", "dialogfont10x10b", "dialogfont12x16",
    "dialogfont16x16", "dialogfont16x16a", "dialogfont16x16b", "dialogfont32x32",
    "fnt_console", "fnt_credits", "fnt_creditsa", "fnt_creditsb", "fnt_d10x10b",
    "fnt_d16x16", "fnt_d16x16a", "fnt_d16x16b", "fnt_dialog16x16", "fnt_galahad14"
};
int fontHeight = 720;

const Entry* FindEntry(const Group& group, const std::string& name)
{
    for (const auto& e : group.entries) if (e.name == name) return &e;
    return nullptr;
}

// The path a font name has in the game's Override, without extension, or empty. The game's
// folder as KMRP names it (KmrpGameFolder), so the installer, which makes the fonts ahead
// from its own program, looks in the game's Override too.
std::wstring OverrideFontBase(const char* name)
{
    wchar_t folder[MAX_PATH];
    if (!KmrpGamePath(folder, L"override")) return {};
    const std::string stem(name);
    return std::wstring(folder) + L"\\" + std::wstring(stem.begin(), stem.end());
}

bool Exists(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }

bool OverrideFont(const char* name)
{
    const std::wstring base = OverrideFontBase(name);
    if (base.empty()) return false;
    for (const auto* extension : {L".tga", L".tpc", L".txi"})
        if (Exists(base + extension)) return true;
    return false;
}

// Override's font of a name as a .tga with its .txi and no .tpc: one KMRP can show itself, as
// it is or fitted (the game would prefer a .tpc wherever it is, so one with a .tpc is left to
// Override).
bool OverridePair(unsigned i)
{
    const std::wstring base = OverrideFontBase(fontNames[i]);
    return !base.empty() && Exists(base + L".tga") && Exists(base + L".txi") && !Exists(base + L".tpc");
}

// Override as the game lists it, once, at the start: the font names it has (2026-11-08).
bool overrideAtStart[18] = {};
bool overrideFontsListed = false;
void ListOverrideFonts()
{
    if (overrideFontsListed) return;
    overrideFontsListed = true;
    for (unsigned i = 0; i < 18; ++i) overrideAtStart[i] = OverrideFont(fontNames[i]);
}

// `fontheight` out of a .txi's text, or 0.
float FontHeightOf(const std::vector<unsigned char>& txi)
{
    static const char key[] = "fontheight";
    const std::string text(txi.begin(), txi.end());
    for (std::size_t at = text.find(key); at != std::string::npos; at = text.find(key, at + 1)) {
        if (at != 0 && text[at - 1] != '\n' && text[at - 1] != '\r') continue;
        const double value = std::atof(text.c_str() + at + sizeof(key) - 1);
        if (value > 0.0 && value < 100.0) return static_cast<float>(value);
    }
    return 0.0f;
}

float FontTargetHeight(float sharedHeight, int screenHeight)
{
    // The shared HD sources were baked at 3x. Match the old per-size baker's
    // half-even rounding using integers, independent of the engine's FPU mode.
    const std::uint64_t pixels = static_cast<unsigned>(std::lround(sharedHeight * 100.0f));
    // The old builder rounded its scale to six decimals before baking. Keep
    // that detail too (12-point text at 1050p otherwise changes by one pixel).
    const std::uint64_t scaledHeight = screenHeight > 720 ? screenHeight : 720;
    const std::uint64_t scaleMicros = (scaledHeight * 1000000 + 360) / 720;
    const std::uint64_t numerator = pixels * scaleMicros;
    const std::uint64_t denominator = 3000000;
    std::uint64_t rounded = numerator / denominator;
    const auto remainder = numerator % denominator;
    if (remainder * 2 > denominator || (remainder * 2 == denominator && (rounded & 1))) ++rounded;
    return static_cast<float>(rounded) / 100.0f;
}

bool FontTxiAtHeight(std::vector<unsigned char>& data, float height)
{
    const float own = FontHeightOf(data);
    if (!(own > 0.001f) || !(height > 0.001f)) return false;
    const double factor = static_cast<double>(height) / own;
    std::istringstream input(std::string(data.begin(), data.end()));
    std::ostringstream output;
    std::string line;
    while (std::getline(input, line)) {
        std::istringstream field(line);
        std::string key; double value;
        field >> key;
        const bool dimension = key == "fontheight" || key == "baselineheight" || key == "texturewidth" ||
            key == "spacingR" || key == "spacingB";
        if (dimension && field >> value) {
            output << key << ' ' << std::fixed << std::setprecision(6)
                   << (key == "fontheight" ? height : value * factor) << '\n';
        } else output << line << '\n';
    }
    const std::string text = output.str();
    data.assign(text.begin(), text.end()); return true;
}

// A TXI field set to a value, every other line as it was.
bool SetTxiField(std::vector<unsigned char>& data, const char* key, double value)
{
    std::istringstream input(std::string(data.begin(), data.end()));
    std::ostringstream output;
    std::string line;
    bool found = false;
    while (std::getline(input, line)) {
        std::istringstream field(line);
        std::string name;
        field >> name;
        if (name == key) {
            output << key << ' ' << std::fixed << std::setprecision(6) << value << '\n';
            found = true;
        } else output << line << '\n';
    }
    const std::string text = output.str();
    data.assign(text.begin(), text.end());
    return found;
}

// One axis of an image resampled: each new texel the average of the old ones it
// covers, weighted by how much of each it covers (shrinking), or the two nearest
// blended by distance (growing). `stride` is how far apart one line's texels are.
void ResampleAxis(const std::vector<float>& in, int inLength, int lines, int stride, int lineStride,
                  std::vector<float>& out, int outLength, int outStride, int outLineStride)
{
    const double scale = static_cast<double>(inLength) / outLength;
    for (int o = 0; o < outLength; ++o) {
        // The weights for this texel, the same for every line.
        double start = o * scale, end = (o + 1) * scale;
        int first, last;
        double weights[64];
        if (scale >= 1.0) {
            first = static_cast<int>(start);
            last = (std::min)(inLength - 1, static_cast<int>(std::ceil(end)) - 1);
            if (last - first >= 64) last = first + 63;
            for (int i = first; i <= last; ++i)
                weights[i - first] = ((std::min)(end, i + 1.0) - (std::max)(start, static_cast<double>(i))) / scale;
        } else {
            const double centre = (o + 0.5) * scale - 0.5;
            first = (std::max)(0, static_cast<int>(std::floor(centre)));
            last = (std::min)(inLength - 1, first + 1);
            const double t = (std::min)(1.0, (std::max)(0.0, centre - first));
            weights[0] = last == first ? 1.0 : 1.0 - t;
            if (last != first) weights[1] = t;
        }
        for (int line = 0; line < lines; ++line) {
            double sum = 0.0;
            for (int i = first; i <= last; ++i) sum += weights[i - first] * in[static_cast<size_t>(line) * lineStride + static_cast<size_t>(i) * stride];
            out[static_cast<size_t>(line) * outLineStride + static_cast<size_t>(o) * outStride] = static_cast<float>(sum);
        }
    }
}

// An HD style's atlas (an uncompressed 32-bit TGA, white letters in alpha, as
// tools/build_scaled_fonts.write_tga writes them) made `factor` times its size, so it
// is drawn one texel to one pixel. Its UVs are fractions of the atlas, so they stay
// right; the TXI is given the new width. False if the file is not such a TGA.
bool FitAtlas(std::vector<unsigned char>& tga, float factor, int& newWidth)
{
    if (tga.size() < 18 || tga[1] != 0 || tga[2] != 2 || tga[16] != 32) return false;
    const size_t offset = 18 + tga[0];
    const int width = tga[12] | (tga[13] << 8), height = tga[14] | (tga[15] << 8);
    // In 64 bits: the atlas can be a player's file in Override, and 65,535 x 65,535 x 4 wraps
    // this module's 32-bit size_t to a small number that would pass.
    if (width <= 0 || height <= 0 ||
        tga.size() < offset + static_cast<unsigned long long>(width) * height * 4) return false;
    newWidth = (std::max)(1, static_cast<int>(std::lround(width * factor)));
    const int newHeight = (std::max)(1, static_cast<int>(std::lround(height * static_cast<double>(newWidth) / width)));
    if (newWidth == width && newHeight == height) return true;
    // The header holds 16 bits a side, and the work planes must fit the address space.
    if (newWidth > 0xFFFF || newHeight > 0xFFFF ||
        static_cast<unsigned long long>(newWidth) * newHeight * 4 > (64ull << 20)) return false;
    const size_t pixels = static_cast<size_t>(width) * height;
    // White letters (the baked atlases) need only their alpha resampled; an atlas with
    // colour in it (fnt_galahad14, the original's own letters with their dark edge) has
    // every channel resampled.
    bool white = true;
    for (size_t i = 0; i < pixels && white; ++i)
        white = tga[offset + i * 4] == 255 && tga[offset + i * 4 + 1] == 255 && tga[offset + i * 4 + 2] == 255;
    std::vector<unsigned char> out(tga.begin(), tga.begin() + offset);
    out[12] = static_cast<unsigned char>(newWidth & 0xFF); out[13] = static_cast<unsigned char>(newWidth >> 8);
    out[14] = static_cast<unsigned char>(newHeight & 0xFF); out[15] = static_cast<unsigned char>(newHeight >> 8);
    const size_t newPixels = static_cast<size_t>(newWidth) * newHeight;
    out.resize(offset + newPixels * 4, 255);
    std::vector<float> plane(pixels), across(static_cast<size_t>(newWidth) * height), down(newPixels);
    for (int channel = white ? 3 : 0; channel < 4; ++channel) {
        for (size_t i = 0; i < pixels; ++i) plane[i] = tga[offset + i * 4 + channel];
        // Across, then down: each pass reads one plane and writes the next.
        ResampleAxis(plane, width, height, 1, width, across, newWidth, 1, newWidth);
        ResampleAxis(across, height, newWidth, newWidth, 1, down, newHeight, newWidth, 1);
        for (size_t i = 0; i < newPixels; ++i) {
            const long v = std::lround(down[i]);
            out[offset + i * 4 + channel] = static_cast<unsigned char>(v < 0 ? 0 : v > 255 ? 255 : v);
        }
    }
    tga.swap(out);
    return true;
}

// HD Font is baked at six times the original fonts' size (tools/build_hd_original_atlases.py),
// the size 100% text is drawn at on a 2160-line screen; each atlas is fitted to its drawn
// size here, so it is drawn one texel to one pixel and is as sharp at the largest text
// size as at the smallest (2026-10-18, the maintainer's direction). The sizes text is
// drawn at are those of the 3x bake they replace.
constexpr float kHdBakeScale = 6.0f;
constexpr float kSizeReferenceScale = 3.0f;

// Each font's reference height, in fontNames order: the `fontheight` of the old HD font's
// TXI at the 6x bake, the number every style's size is reckoned from. Until 2026-12-06
// the art pack carried those TXI files (kmrfhdNN.txi) and FontSizes read them; the old
// font is gone, so they are a table, the same numbers (tools/hd_font_sizes.py,
// FONT_SIZE_REFERENCE, which testing/regression/Test-NativeAssetsBank.py holds this to).
constexpr double kFontSizeReference[18] = {
    0.6, 0.6, 0.96, 0.72, 0.96, 0.6, 0.96, 1.92, 0.96,
    1.14, 0.84, 1.14, 0.96, 0.96, 0.84, 0.96, 0.84, 1.02,
};
static_assert(sizeof(kFontSizeReference) / sizeof(kFontSizeReference[0]) ==
              sizeof(fontNames) / sizeof(fontNames[0]), "one size reference per font");

const Group* CommonGroup()
{
    for (const auto& g : groups) if (!g.width) return &g;
    return nullptr;
}

std::wstring Wide(const std::string& name) { return std::wstring(name.begin(), name.end()); }

// The credits' three fonts (fnt_credits, fnt_creditsa, fnt_creditsb), whose size the game
// already scales with the screen: CSWGuiInGameCredits' constructor gives its text the scale
// screen height / 480 (0x0068FA70). So their TXI is the game's own at every resolution:
// KMRP's measure at 720 lines, the least FontTargetHeight scales from, where it equals the
// game's (fnt_credits 0.19, fnt_creditsa 0.14, fnt_creditsb 0.19), and the game's scale
// does the rest. Measured 2026-12-06: the unmodded game draws the credits' lines 38 px
// apart at 1280x960, 0.0396 of the screen's height; KMRP drew them 114 px apart at
// 3440x1440 (TXI 0.38 times 100 times 1440 / 480), 0.0792, twice as large. Until that day
// they were sized for the screen like every other font, so scaled twice (issue 103).
constexpr int kCreditsFontHeight = 720;
constexpr float kCreditsScaleBase = 480.0f;
bool CreditsFont(unsigned i) { return i >= 9 && i <= 11; }

// The size a font is drawn at on a screen `height` lines high: `target` at the default
// text size (also what an Override font of that name is drawn at,
// KmrpFontMetricsLoadedK1), `sized` at the text size in use. `drawn` is the size its
// atlas is fitted to, so one texel is one pixel on screen: `sized`, except for the
// credits' fonts, which the game draws at their TXI's size times height / 480.
bool FontSizes(unsigned i, int height, float& target, float& sized, float& drawn)
{
    if (i >= 18) return false;
    const float reference = static_cast<float>(kFontSizeReference[i]) * kSizeReferenceScale / kHdBakeScale;
    const float scale = static_cast<float>(KmrpTextSizeForFontK1(fontNames[i])) / KmrpTextOptions::Default;
    target = CreditsFont(i) ? FontTargetHeight(reference, kCreditsFontHeight) : FontTargetHeight(reference, height);
    sized = target * scale;
    drawn = CreditsFont(i) && height > 0 ? sized * static_cast<float>(height) / kCreditsScaleBase : sized;
    return target > 0.0f;
}

bool FontSizes(unsigned i, int height, float& target, float& sized)
{
    float drawn;
    return FontSizes(i, height, target, sized, drawn);
}

std::wstring GameFolder();

// The code page the game's text is in, read from its dialog.tlk once a run (K1CodePage.h;
// issue 122, 2026-12-06): 1250, 1251, 1252, 1253, 1254 or 1257, or 0 for a two-byte one or
// for text no code page reads surely (K1CodePage.h, kSureTenths; 2026-12-08).
// No dialog.tlk, or one that cannot be read, is Windows-1252, as before that day.
int GameCodePage()
{
    static const int page = [] {
        int found = 1252;
        const std::wstring game = GameFolder();
        const HANDLE file = game.empty() ? INVALID_HANDLE_VALUE
                                         : CreateFileW((game + L"\\dialog.tlk").c_str(), GENERIC_READ,
                                                       FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                                                       FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
        if (file != INVALID_HANDLE_VALUE) {
            std::vector<unsigned char> chunk(1u << 20);
            DWORD got = 0;
            unsigned textAt = 0;
            if (ReadFile(file, chunk.data(), 20, &got, nullptr)) {
                const int settled = KmrpCodePage::FromHeader(chunk.data(), got, textAt);
                if (settled >= 0) {
                    found = settled;
                } else {
                    KmrpCodePage::Reader reader;
                    LARGE_INTEGER at;
                    at.QuadPart = textAt;
                    if (SetFilePointerEx(file, at, nullptr, FILE_BEGIN))
                        while (ReadFile(file, chunk.data(), static_cast<DWORD>(chunk.size()), &got, nullptr) && got)
                            reader.Feed(chunk.data(), got);
                    found = reader.Result();
                }
            }
            CloseHandle(file);
        }
        char line[200];
        if (found)
            sprintf_s(line, "[KMRP] the game's text is in Windows-%d", found);
        else
            sprintf_s(line, "[KMRP] the game's text is in a code page KMRP has no fonts for (a two-byte one, "
                            "or none it reads surely): the game shows its own");
        KmrpRuntimeLog(line);
        return found;
    }();
    return page;
}

// HD Original's TXI for each code page but Windows-1252: the same atlas, kmrfhoNN.tga, its
// 256 places pointed at that code page's letters (tools/hd_font_sizes.py, CODE_PAGE_PREFIX,
// which testing/regression/Test-NativeAssetsBank.py holds this to).
constexpr struct CodePageFont {
    int page;
    const char* prefix;
} kCodePageFonts[] = {
    {1250, "kmrf50"}, {1251, "kmrf51"}, {1253, "kmrf53"}, {1254, "kmrf54"}, {1257, "kmrf57"},
};

// HD Original's TXI prefix for the game's code page, nullptr for one it has no letters for.
const char* HdTxiPrefix()
{
    const int page = GameCodePage();
    if (page == 1252) return "kmrfho";
    for (const auto& font : kCodePageFonts)
        if (font.page == page) return font.prefix;
    return nullptr;
}

// The TXI a style's fonts are read with in this game, nullptr when KMRP has none of that
// style for its code page: the game then shows its own fonts, the translation's. Original
// Font is the English game's fonts redrawn (tools/build_original_fonts.py), which hold
// Windows-1252 alone, so in any other code page the game's own fonts are the original ones.
const char* StyleTxiPrefix(int style)
{
    if (style != KmrpTextOptions::Original) return HdTxiPrefix();
    return GameCodePage() == 1252 ? "kmrfog" : nullptr;
}

// One font of a style at one size, in the cache's fonts\ (2026-10-19), made the first
// time: the style's TXI set to the size and, for an HD style, its atlas fitted to it
// (FitAtlas). Until then every start and every change of size made all eighteen again,
// 1.0 to 1.3 s on the maintainer's PC. The atlas is `atlasPrefix`'s and the TXI
// `txiPrefix`'s, which names the cached pair: HD Original's atlas is one for every code
// page, its TXI one each (issue 122). Called under the build lock.
// `drawn`: the size the atlas is fitted to, where it differs from `sized` (FontSizes).
bool CachedFont(const char* atlasPrefix, const char* txiPrefix, unsigned i, float sized, float drawn,
                bool fitted, std::wstring& txiPath, std::wstring& tgaPath)
{
    unsigned bits, drawnBits;
    std::memcpy(&bits, &sized, sizeof bits);
    std::memcpy(&drawnBits, &drawn, sizeof drawnBits);
    wchar_t number[40];
    if (drawnBits == bits) swprintf_s(number, L"%02u-%08X", i, bits);
    else swprintf_s(number, L"%02u-%08X-%08X", i, bits, drawnBits);
    const std::wstring base = root + L"\\fonts\\" + std::wstring(txiPrefix, txiPrefix + std::strlen(txiPrefix)) + number;
    txiPath = base + L".txi";
    tgaPath = base + L".tga";
    if (GetFileAttributesW(txiPath.c_str()) != INVALID_FILE_ATTRIBUTES &&
        GetFileAttributesW(tgaPath.c_str()) != INVALID_FILE_ATTRIBUTES) return true;
    const Group* common = CommonGroup();
    if (!common) return false;
    char source[32];
    std::vector<unsigned char> txi, tga;
    sprintf_s(source, "%s%02u.txi", txiPrefix, i);
    const Entry* metrics = FindEntry(*common, source);
    sprintf_s(source, "%s%02u.tga", atlasPrefix, i);
    const Entry* atlas = FindEntry(*common, source);
    if (!metrics || !atlas || !Decode(metrics->key, txi) || !Decode(atlas->key, tga)) return false;
    const float own = FontHeightOf(txi);
    if (!(own > 0.001f) || !FontTxiAtHeight(txi, sized)) return false;
    if (fitted) {
        // Only the cells this code page uses, in a smaller square atlas where they fit one
        // (K1AtlasCompact.h, 2026-12-06): `packed` pixels a side, and texturewidth the whole
        // atlas's fitted width times packed / side, so every glyph is as wide and every line
        // as far below the last as they were (to float rounding: K1AtlasCompact.h). Rounded
        // up to the TXI's six decimals, as the spans are, so a whole-pixel width stays one;
        // unpacked (packed == side) it is the width over 100 exactly, as before.
        const float factor = sized / own;
        const int side = tga.size() >= 18 ? (tga[12] | (tga[13] << 8)) : 0;
        const long width = (std::max)(1L, std::lround(side * factor));   // FitAtlas's own sum
        int packed = side, newWidth = 0;
        if (!KmrpAtlasCompact::Compact(txi, tga, packed) || packed <= 0) packed = side;
        if (side <= 0) return false;
        const long long millionths = (static_cast<long long>(width) * packed * 10000 + side - 1) / side;
        // The texture's pixels for the size it is drawn at; its TXI (texturewidth above)
        // for `sized`. The two differ only for the credits' fonts.
        if (!FitAtlas(tga, drawn / own, newWidth) ||
            !SetTxiField(txi, "texturewidth", millionths / 1000000.0)) return false;
    }
    // Each under a working name, the atlas first: a TXI is never there without it.
    const std::wstring work = L".tmp" + Pid();
    if (!WriteNew(tgaPath + work, tga) || !MoveFileExW((tgaPath + work).c_str(), tgaPath.c_str(), MOVEFILE_REPLACE_EXISTING) ||
        !WriteNew(txiPath + work, txi) || !MoveFileExW((txiPath + work).c_str(), txiPath.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW((tgaPath + work).c_str());
        DeleteFileW((txiPath + work).c_str());
        return false;
    }
    return true;
}

// The metrics the blend helper measures captions with: dialogfont16x16 in HD Original at
// the default text size for a screen `height` lines high, the TXI the build gives the
// helper (build_native_assets.shared_font_txi), made as CachedFont makes that font, in
// the same single precision, without fitting the atlas. So a set is the same at every
// text size and font style, and the helper writes the build's files exactly (since
// 2026-10-19; until then it was given the fonts at the text size in use).
bool ReferenceTxi(int height, std::vector<unsigned char>& txi)
{
    const unsigned i = 4;   // dialogfont16x16
    const Group* common = CommonGroup();
    if (!common) return false;
    float target, sized;
    if (!FontSizes(i, height, target, sized)) return false;
    sized = target;         // the default text size
    // The atlas's width, which FitAtlas scales: read once.
    static int width = 0;
    char source[32];
    std::vector<unsigned char> data;
    if (!width) {
        sprintf_s(source, "kmrfho%02u.tga", i);
        const Entry* atlas = FindEntry(*common, source);
        if (!atlas || !Decode(atlas->key, data) || data.size() < 18) return false;
        width = data[12] | (data[13] << 8);
    }
    sprintf_s(source, "kmrfho%02u.txi", i);
    const Entry* metrics = FindEntry(*common, source);
    if (!metrics || !Decode(metrics->key, txi)) return false;
    const float own = FontHeightOf(txi);
    if (!(own > 0.001f) || !FontTxiAtHeight(txi, sized)) return false;
    const float factor = sized / own;
    const int newWidth = (std::max)(1, static_cast<int>(std::lround(width * factor)));
    return SetTxiField(txi, "texturewidth", newWidth / 100.0);
}

// A font the player's Override has as a .tga with its .txi, fitted to the size it is drawn
// at as KMRP's own HD fonts are (FitAtlas), in the cache's fonts\ (2026-11-08). Until then
// such a font only had its metrics scaled (KmrpFontMetricsLoadedK1), and the game shrank its
// whole atlas each time it drew: the KMRP Font Converter writes six times the original
// size, 2 to 3 times larger than drawn at 1080 and 1440 lines, with no mipmaps, and 273 MB
// of atlases for all seventeen in a 32-bit game. The mod's files are read, never changed:
// the copy is made from them, under a name of their sizes and times, and shown in this
// run's fonts folder, which the game searches before Override. False, and the font left
// to Override as before, when there is a .tpc (which the game prefers and is not fitted
// here), no .txi, an atlas that is not uncompressed 32-bit, or one at or below the size.
bool OverrideFontFitted(unsigned i, float sized, std::wstring& txiPath, std::wstring& tgaPath)
{
    const std::wstring base = OverrideFontBase(fontNames[i]);
    if (base.empty() || GetFileAttributesW((base + L".tpc").c_str()) != INVALID_FILE_ATTRIBUTES) return false;
    WIN32_FILE_ATTRIBUTE_DATA tgaInfo, txiInfo;
    if (!GetFileAttributesExW((base + L".tga").c_str(), GetFileExInfoStandard, &tgaInfo) ||
        !GetFileAttributesExW((base + L".txi").c_str(), GetFileExInfoStandard, &txiInfo)) return false;
    // FNV-1a over both files' sizes and last-write times: a changed file is a new name.
    std::uint64_t id = 1469598103934665603ull;
    for (const auto* info : {&tgaInfo, &txiInfo}) {
        const DWORD parts[] = {info->nFileSizeHigh, info->nFileSizeLow,
                               info->ftLastWriteTime.dwHighDateTime, info->ftLastWriteTime.dwLowDateTime};
        for (const DWORD part : parts)
            for (int shift = 0; shift < 32; shift += 8) { id ^= (part >> shift) & 0xFF; id *= 1099511628211ull; }
    }
    unsigned bits;
    std::memcpy(&bits, &sized, sizeof bits);
    wchar_t number[64];
    swprintf_s(number, L"-%016llX-%08X", static_cast<unsigned long long>(id), bits);
    const std::string stem(fontNames[i]);
    const std::wstring cached = root + L"\\fonts\\ovr-" + std::wstring(stem.begin(), stem.end()) + number;
    txiPath = cached + L".txi";
    tgaPath = cached + L".tga";
    if (GetFileAttributesW(txiPath.c_str()) != INVALID_FILE_ATTRIBUTES &&
        GetFileAttributesW(tgaPath.c_str()) != INVALID_FILE_ATTRIBUTES) return true;
    std::vector<unsigned char> txi, tga;
    if (!Read(base + L".txi", txi)) return false;
    const float own = FontHeightOf(txi);
    if (!(own > 0.001f) || !(sized < own)) return false;   // only ever made smaller
    if (!Read(base + L".tga", tga) || tga.size() < 18 || tga[1] != 0 || tga[2] != 2 || tga[16] != 32) return false;
    const int width = tga[12] | (tga[13] << 8), height = tga[14] | (tga[15] << 8);
    int newWidth = 0;
    if (!FontTxiAtHeight(txi, sized) || !FitAtlas(tga, sized / own, newWidth) ||
        !SetTxiField(txi, "texturewidth", newWidth / 100.0)) return false;
    const std::wstring work = L".tmp" + Pid();
    if (!WriteNew(tgaPath + work, tga) || !MoveFileExW((tgaPath + work).c_str(), tgaPath.c_str(), MOVEFILE_REPLACE_EXISTING) ||
        !WriteNew(txiPath + work, txi) || !MoveFileExW((txiPath + work).c_str(), txiPath.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW((tgaPath + work).c_str());
        DeleteFileW((txiPath + work).c_str());
        return false;
    }
    char line[200];
    sprintf_s(line, "[KMRP] Override's font %s fitted from %dx%d to %dx%d (%.3f) for the size in use",
              fontNames[i], width, height, tga[12] | (tga[13] << 8), tga[14] | (tga[15] << 8), sized / own);
    KmrpRuntimeLog(line);
    return true;
}

// The names this run's fonts folder holds. The game lists a folder once, when it is given
// one (RegisterFolder; a set returned to is given again under a new name for that reason), so
// once the folder is given (`registered`) its names stay: a name taken out would be a file the
// game still lists and cannot open, and one put in would not be seen.
bool fontListed[18] = {};

// The style's eighteen fonts at the sizes in use, in this run's fonts folder: links to the
// cache's (CachedFont), which the game searches before Override, so the style chosen shows
// whatever Override holds (2026-11-08, the maintainer: Override's fonts a third choice,
// Modded Font, chosen by itself when they appear). Modded Font shows a font Override has as a
// .tga and .txi from there, fitted to its size when it is larger (OverrideFontFitted) and
// else as it is; any other font of Override's (one with a .tpc, which the game prefers
// wherever it is, or a part of a pair) is left out of the folder, as all of Override's were
// until that day, so the game reads it from Override; KMRP's HD Font stands in for the names
// Override lacks. Original Font and HD Font show KMRP's own for every name, Override's or
// not (a .tpc in Override still wins by its format). Until 2026-11-08 every font Override had
// was left out, whatever the choice.
//
// The fonts are read with the TXI for the game's code page (StyleTxiPrefix; issue 122,
// 2026-12-06). Where KMRP has no font of the style for it (Original Font in any code page
// but Windows-1252, any style in a two-byte one) the style's names are left out as
// Override's are, and the game shows its own fonts, the translation's. A style chosen
// after the folder is given cannot take names out: HD Original stands in for Original Font
// until the next start, and one that cannot is left as it was.
bool ApplyTextPreferences()
{
    ListOverrideFonts();
    const int style = KmrpTextFontStyleK1();
    const bool modded = style == KmrpTextOptions::Modded;
    bool original = style == KmrpTextOptions::Original;
    const char* txiPrefix = StyleTxiPrefix(style);
    if (!txiPrefix && registered && (txiPrefix = HdTxiPrefix()) != nullptr) original = false;
    const bool fitted = !original;
    const char* atlasPrefix = original ? "kmrfog" : "kmrfho";
    const Group* common = CommonGroup();
    if (!common || fontsView.empty()) return false;
    // Every source there before anything changes.
    for (unsigned i = 0; txiPrefix && i < 18; ++i) {
        char tgaSource[32], txiSource[32];
        sprintf_s(tgaSource, "%s%02u.tga", atlasPrefix, i);
        sprintf_s(txiSource, "%s%02u.txi", txiPrefix, i);
        for (const char* source : {tgaSource, txiSource}) {
            const Entry* entry = FindEntry(*common, source);
            if (!entry || !objects.count(entry->key)) return false;
        }
    }
    if (!IsDirectory(fontsView) && !CreateDirectoryW(fontsView.c_str(), nullptr)) return false;
    if (!registered)
        for (unsigned i = 0; i < 18; ++i)
            fontListed[i] = modded && overrideAtStart[i] ? OverridePair(i) : txiPrefix != nullptr;
    for (unsigned i = 0; i < 18; ++i) {
        float target, sized, drawn;
        if (!FontSizes(i, fontHeight, target, sized, drawn)) return false;
        overrideFontHeights[fontNames[i]] = target;
        const std::wstring name = fontsView + L"\\" + Wide(fontNames[i]);
        if (!fontListed[i]) {
            if (!registered) {
                DeleteFileW((name + L".tga").c_str());
                DeleteFileW((name + L".txi").c_str());
            }
            continue;
        }
        std::wstring txi, tga;
        if (modded && overrideAtStart[i] && OverridePair(i)) {
            bool made;
            {
                Locked lock;
                made = OverrideFontFitted(i, sized, txi, tga);
            }
            if (made) {
                if (!Link(tga, name + L".tga") || !Link(txi, name + L".txi")) return false;
                continue;
            }
            // As it is: copied, never linked, as setting a link's attributes would set the
            // mod's file's. One this small (at or below its drawn size) costs little.
            const std::wstring base = OverrideFontBase(fontNames[i]);
            for (const auto* extension : {L".tga", L".txi"}) {
                const std::wstring to = name + extension;
                SetFileAttributesW(to.c_str(), FILE_ATTRIBUTE_NORMAL);
                DeleteFileW(to.c_str());
                if (!CopyFileW((base + extension).c_str(), to.c_str(), TRUE)) return false;
            }
            continue;
        }
        if (!txiPrefix) continue;   // listed for Override's font, no longer chosen: as it was
        {
            Locked lock;
            if (!CachedFont(atlasPrefix, txiPrefix, i, sized, drawn, fitted, txi, tga)) return false;
        }
        if (!Link(tga, name + L".tga") || !Link(txi, name + L".txi")) return false;
    }
    return true;
}

// The fonts Override has, as the game listed it at the start: 0 when none, else a number of
// their names, sizes and times, so the page can tell a new set from one already seen
// (K1TextOptions.cpp, Initialize: Modded Font is chosen by itself only for a new set).
std::uint64_t OverrideFontSet()
{
    ListOverrideFonts();
    std::uint64_t id = 1469598103934665603ull;
    bool any = false;
    const auto mix = [&id](DWORD part) {
        for (int shift = 0; shift < 32; shift += 8) { id ^= (part >> shift) & 0xFF; id *= 1099511628211ull; }
    };
    for (unsigned i = 0; i < 18; ++i) {
        if (!overrideAtStart[i]) continue;
        any = true;
        mix(i);
        const std::wstring base = OverrideFontBase(fontNames[i]);
        for (const auto* extension : {L".tga", L".tpc", L".txi"}) {
            WIN32_FILE_ATTRIBUTE_DATA info;
            if (!GetFileAttributesExW((base + extension).c_str(), GetFileExInfoStandard, &info)) { mix(0xFFFFFFFFu); continue; }
            for (const DWORD part : {info.nFileSizeHigh, info.nFileSizeLow,
                                     info.ftLastWriteTime.dwHighDateTime, info.ftLastWriteTime.dwLowDateTime}) mix(part);
        }
    }
    return any ? (id ? id : 1) : 0;
}

// The fonts of the style in use at a screen height, made ahead (Prebuild).
void PrefitFonts(int height)
{
    const int style = KmrpTextFontStyleK1();
    const bool original = style == KmrpTextOptions::Original;
    const char* txiPrefix = StyleTxiPrefix(style);
    if (!txiPrefix) return;     // the game's own fonts (ApplyTextPreferences)
    for (unsigned i = 0; i < 18; ++i) {
        float target, sized, drawn;
        if (!FontSizes(i, height, target, sized, drawn)) return;
        std::wstring txi, tga;
        Locked lock;
        if (!CachedFont(original ? "kmrfog" : "kmrfho", txiPrefix, i, sized, drawn, !original, txi, tga)) return;
    }
}

// Whether the player's Override has a file of this name, or for a texture a .tga or .tpc
// of its name: the game prefers a .tpc to a .tga wherever each is, and a texture is one
// thing with its .txi. Override is listed once a run, as the game lists it once. Not
// resources of the game, so never Override's: the controller library, loaded from the
// common files' folder.
bool overrideListed = false;
std::map<std::wstring, bool> overrideNames, overrideTextures;
bool OverrideHas(const std::wstring& file)
{
    auto& names = overrideNames;
    auto& textures = overrideTextures;
    if (!overrideListed) {
        overrideListed = true;
        wchar_t folder[MAX_PATH];
        const DWORD size = GetModuleFileNameW(nullptr, folder, MAX_PATH);
        wchar_t* slash = size && size < MAX_PATH ? wcsrchr(folder, L'\\') : nullptr;
        if (!slash) return false;
        *slash = 0;
        for (const auto& found : Names(std::wstring(folder) + L"\\override")) {
            const std::wstring name = Lower(found);
            names[name] = true;
            const std::size_t dot = name.find_last_of(L'.');
            if (dot != std::wstring::npos && (!name.compare(dot, std::wstring::npos, L".tga") ||
                                              !name.compare(dot, std::wstring::npos, L".tpc")))
                textures[name.substr(0, dot)] = true;
        }
    }
    const std::wstring name = Lower(file);
    const std::size_t dot = name.find_last_of(L'.');
    const std::wstring extension = dot == std::wstring::npos ? std::wstring() : name.substr(dot);
    if (extension == L".dll" || extension == L".bin") return false;
    if (names.count(name)) return true;
    return (extension == L".tga" || extension == L".tpc" || extension == L".txi") && textures.count(name.substr(0, dot));
}

std::wstring GameFolder();

// The party roster for the size: KMRP's layout adapted to the 32-slot roster, written
// into this run's folder for the size, never into the set. KMRP's layout is the game's
// own partyselection.gui laid out for the size by Live Adaptive Layout; until 2026-10-30
// it was the set's copy, which the sets no longer carry.
bool AdaptPartyRosterK1(const std::wstring& set, const std::wstring& view, int width, int height)
{
    managedPartyRoster = false;
    if (!KmrpPartyRoster32ActiveK1()) return false;
    const std::wstring game = GameFolder();
    if (game.empty()) return false;
    const std::wstring source=game+L"\\override\\partyselection.gui", base=view+L"\\partyselection.gui.base"+Pid();
    const std::string key=KmrpUtf8PathK1(game+L"\\chitin.key"), base8=KmrpUtf8PathK1(base), set8=KmrpUtf8PathK1(set);
    std::vector<unsigned char> roster,layout,adapted;
    const int laid=key.empty()||base8.empty()?1:
        KmrpLiveLayoutSet(key.c_str(),"partyselection.gui",nullptr,width,height,base8.c_str(),set8.c_str());
    const bool read=laid==0&&Read(base,layout);
    DeleteFileW(base.c_str());
    if (!read) {
        KmrpRuntimeLog("[KMRP] party roster: the game's party selection could not be laid out; the game's own is used");
        return false;
    }
    WIN32_FILE_ATTRIBUTE_DATA info{};
    const bool supplied=GetFileAttributesExW(source.c_str(),GetFileExInfoStandard,&info)!=0;
    std::string reason;
    bool built=false;
    if(supplied) {
        // Preserve mod-specific captions/IDs/navigation and refuse malformed
        // input rather than masking it with the generated fallback.
        if(info.nFileSizeHigh || info.nFileSizeLow>(2u<<20) || !Read(source,roster))return false;
        built=KmrpBuildPartyRosterGui(roster,layout,adapted,reason);
    } else built=KmrpGeneratePartyRosterGui(layout,adapted,reason);
    if(!built) {
        KmrpRuntimeLog(("[KMRP] party roster: original layout retained; "+reason).c_str());
        return false;
    }
    if (!WriteNew(view+L"\\partyselection.gui",adapted)) return false;
    managedPartyRoster = true;
    KmrpRuntimeLog("[KMRP] party roster: runtime layout ready for this resolution; source files unchanged");
    return true;
}

// Notes a merge or layout wrote, one a line, into the log as compatibility lines: PREFIX
// names where the file came from ("Override's ").
void LogCompatibilityNotes(const char* prefix, const char* notes)
{
    if (!notes) return;
    for (const char* line = notes; *line;) {
        const char* end = std::strchr(line, '\n');
        const std::size_t length = end ? static_cast<std::size_t>(end - line) : std::strlen(line);
        if (length) KmrpRuntimeLog(("[KMRP] compatibility: " + std::string(prefix) + std::string(line, length)).c_str());
        line += length + (end ? 1 : 0);
    }
}

// A file KMRP made in `folder`, put in place under its name: written beside it and moved
// over it, never written through it, as `folder` may hold a link to the cache's file of
// that name (Link).
bool MoveIntoPlace(const std::wstring& work, const std::wstring& target)
{
    SetFileAttributesW(target.c_str(), FILE_ATTRIBUTE_NORMAL);
    if (MoveFileExW(work.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
    DeleteFileW(work.c_str());
    return false;
}

// Generated files made again from the player's own copy of what they are made from, by the
// format of the file (docs/mod-file-inventory.md; 2026-10-31). The set's kmrp_derive.txt
// (written by kmrp-gameart.c, kmrp-abilityicons.c and kmrp-swoophud.c as they make the set)
// says, for each file KMRP generates from a game resource, which resource and how. Where the
// player's Override has that resource, the file is made again from the mod's copy into
// `folder`, which the game searches before Override and the set:
//
//   .2da        merged three ways with the mod's table, vanilla's (chitin.key) the base
//               (KmrpMerge2da, kmrp-2da.h): KMRP's cells only where the mod left vanilla's
//   .tga .tpc   the mod's picture drawn the way the game's was (KmrpDeriveImage); a .tpc
//               where Override has a .tpc of the output's name, which the game prefers
//   .mdl        KMRP's change made on the mod's model, only where the part it changes is
//               still the game's (KmrpSwoopHudModel)
//
// No file name decides anything here: the record names the files, the format the strategy.
// The sources are read from Override and chitin.key only, never from KMRP's own output, and
// everything is made again each time a size's folders are, from the files as they are then
// (Override is listed once a run, as the game lists it): nothing kept can go stale. What
// cannot be made is logged with the feature it switches off, and the mod's file is used.
bool DeriveFromOverrideK1(const std::wstring& set, const std::wstring& folder, int width, int height)
{
    std::vector<unsigned char> record;
    if (!Read(set + L"\\kmrp_derive.txt", record)) return false;
    const std::wstring game = GameFolder();
    if (game.empty()) return false;
    const std::wstring override = game + L"\\override\\";
    const std::string key = KmrpUtf8PathK1(game + L"\\chitin.key");
    auto exists = [](const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; };
    int made = 0;
    std::istringstream lines(std::string(record.begin(), record.end()));
    std::string line;
    while (std::getline(lines, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::vector<std::string> field;
        for (std::size_t at = 0;;) {
            const std::size_t tab = line.find('\t', at);
            field.push_back(line.substr(at, tab == std::string::npos ? std::string::npos : tab - at));
            if (tab == std::string::npos) break;
            at = tab + 1;
        }
        if (field.size() < 2 || field[0].size() < 5 || field[1].empty() || field[1].size() > 16) continue;
        const std::string& output = field[0];
        const std::string& source = field[1];
        const std::string stem = output.substr(0, output.size() - 4);
        std::string format = output.substr(output.size() - 4);
        for (char& c : format) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        const std::wstring target = folder + L"\\" + Wide(output), work = target + L".tmp" + Pid();
        char logLine[400];
        if (format == ".2da") {
            const std::wstring theirsPath = override + Wide(source) + L".2da";
            if (!OverrideHas(Wide(source + ".2da"))) continue;
            std::vector<unsigned char> theirs, ours;
            unsigned char* base = nullptr;
            std::size_t baseSize = 0;
            if (!Read(theirsPath, theirs) || !Read(set + L"\\" + Wide(output), ours) || key.empty() ||
                KmrpReadKeyedResource(key.c_str(), source.c_str(), 2017, &base, &baseSize) != 0) {
                free(base);
                sprintf_s(logLine, "[KMRP] compatibility: Override's %s.2da: KMRP's changes to it are off (a copy could "
                          "not be read); the mod's table is used as it is", source.c_str());
                KmrpRuntimeLog(logLine);
                continue;
            }
            unsigned char* merged = nullptr;
            std::size_t mergedSize = 0;
            char* notes = nullptr;
            int counts[4]{};
            const std::string name = source + ".2da";
            const int result = KmrpMerge2da(name.c_str(), base, baseSize, ours.data(), ours.size(), theirs.data(),
                                            theirs.size(), &merged, &mergedSize, &notes, counts);
            free(base);
            LogCompatibilityNotes("Override's ", notes);
            KmrpMergeFree(notes);
            if (result == 0 && WriteNew(work, std::vector<unsigned char>(merged, merged + mergedSize)) &&
                MoveIntoPlace(work, target)) {
                ++made;
                sprintf_s(logLine, "[KMRP] compatibility: Override's %s merged with KMRP's: %d changes of KMRP's made, "
                          "%d kept the mod's, %d lost", name.c_str(), counts[3], counts[0], counts[1]);
            } else {
                sprintf_s(logLine, "[KMRP] compatibility: Override's %s: KMRP's changes to it are off; the mod's table "
                          "is used as it is", name.c_str());
            }
            KmrpMergeFree(merged);
            KmrpRuntimeLog(logLine);
        } else if (format == ".tga" || format == ".tpc") {
            if (field.size() < 7 || !OverrideHas(Wide(source + ".tga"))) continue;   // a .tga or a .tpc
            const std::wstring tpc = override + Wide(source) + L".tpc", tga = override + Wide(source) + L".tga";
            const std::wstring from = exists(tpc) ? tpc : tga;
            const bool asTpc = exists(override + Wide(stem) + L".tpc");
            const std::wstring outName = folder + L"\\" + Wide(stem) + (asTpc ? L".tpc" : L".tga");
            const std::wstring outWork = outName + L".tmp" + Pid();
            const int result = KmrpDeriveImage(KmrpUtf8PathK1(from).c_str(), std::atoi(field[2].c_str()), std::atoi(field[3].c_str()),
                                               std::atoi(field[4].c_str()), std::atoi(field[5].c_str()), field[6].c_str(),
                                               KmrpUtf8PathK1(outWork).c_str());
            if (result == 0 && MoveIntoPlace(outWork, outName)) {
                ++made;
                if (KmrpDebugLogs()) {
                    sprintf_s(logLine, "[KMRP] compatibility: %s made from Override's %s", output.c_str(), source.c_str());
                    KmrpRuntimeLog(logLine);
                }
            } else {
                DeleteFileW(outWork.c_str());
                sprintf_s(logLine, "[KMRP] compatibility: Override's %s: KMRP's %d px copy of it (%s) is off, as the "
                          "picture could not be read; the mod's picture is used as it is", source.c_str(),
                          std::atoi(field[2].c_str()), output.c_str());
                KmrpRuntimeLog(logLine);
            }
        } else if (format == ".mdl") {
            const std::wstring mdl = override + Wide(source) + L".mdl", mdx = override + Wide(source) + L".mdx";
            if (!OverrideHas(Wide(source + ".mdl"))) continue;
            // Made in a folder of its own and moved, as the model comes with its .mdx.
            const std::wstring workFolder = folder + L"\\model.tmp" + Pid();
            CreateDirectoryW(workFolder.c_str(), nullptr);
            const int result = exists(mdx) ? KmrpSwoopHudModel(KmrpUtf8PathK1(mdl).c_str(), KmrpUtf8PathK1(mdx).c_str(),
                                                               KmrpUtf8PathK1(workFolder).c_str(), static_cast<unsigned>(width),
                                                               static_cast<unsigned>(height))
                                           : 1;
            const std::wstring builtMdl = workFolder + L"\\" + Wide(stem) + L".mdl", builtMdx = workFolder + L"\\" + Wide(stem) + L".mdx";
            if (result == 0 && MoveIntoPlace(builtMdl, folder + L"\\" + Wide(stem) + L".mdl") &&
                MoveIntoPlace(builtMdx, folder + L"\\" + Wide(stem) + L".mdx")) {
                ++made;
                sprintf_s(logLine, "[KMRP] compatibility: Override's %s.mdl given KMRP's change", source.c_str());
                KmrpRuntimeLog(logLine);
            } else if (result != 3) {
                sprintf_s(logLine, "[KMRP] compatibility: Override's %s.mdl: KMRP's change of it (%s) is off, as the "
                          "part it changes is not the game's there; the mod's model is used as it is", source.c_str(), output.c_str());
                KmrpRuntimeLog(logLine);
            }
            DeleteFileW(builtMdl.c_str());
            DeleteFileW(builtMdx.c_str());
            RemoveDirectoryW(workFolder.c_str());
        } else {
            sprintf_s(logLine, "[KMRP] compatibility: %s: no way to make a %s file again from a mod's copy; the mod's "
                      "is used as it is", output.c_str(), format.c_str());
            if (OverrideHas(Wide(output))) KmrpRuntimeLog(logLine);
        }
    }
    if (made && KmrpDebugLogs()) {
        char logLine[160];
        sprintf_s(logLine, "[KMRP] compatibility: %d of KMRP's files made from the Override folder's copies", made);
        KmrpRuntimeLog(logLine);
    }
    return made > 0;
}

// The galaxy map for the size: KMRP's map with every planet and Live slot where the game's
// own 640x480 layout puts it on the galaxy, or where a mod's 640x480 galaxymap.gui in
// Override puts it (issue 67), written into `folder`, which the game searches before the
// set and Override. Every size's set came with High Resolution Menus' hand-placed planets,
// another arrangement than the game's; and a mod's file at the game's size, left to the
// game, drew the map 640x480 in the middle of the screen. A mod's file of any other size is
// left to the game, as before. The folder may hold a link into the set under this name
// (LinkSet), so the file is written beside it and moved over it, never written through it.

// The layout an adapter starts from: what live layout wrote into `folder` for the size, or
// "" when it wrote none (it has logged why). Until 2026-10-30 the set's copy was the
// fallback; the sets carry none since.
std::wstring LayoutBase(const std::wstring& folder, const wchar_t* name)
{
    const std::wstring written = folder + L"\\" + name;
    return GetFileAttributesW(written.c_str()) != INVALID_FILE_ATTRIBUTES ? written : std::wstring();
}

bool AdaptGalaxyMapK1(const std::wstring& set, const std::wstring& folder)
{
    const std::wstring game = GameFolder();
    if (game.empty()) return false;
    const bool theirs = OverrideHas(L"galaxymap.gui");
    const std::wstring target = folder + L"\\galaxymap.gui", work = target + L".tmp" + Pid();
    const std::string key = KmrpUtf8PathK1(game + L"\\chitin.key"), layout = KmrpUtf8PathK1(LayoutBase(folder, L"galaxymap.gui"));
    const std::string out = KmrpUtf8PathK1(work), source = theirs ? KmrpUtf8PathK1(game + L"\\override\\galaxymap.gui") : std::string();
    if (key.empty() || layout.empty() || out.empty() || (theirs && source.empty())) return false;
    const int result = KmrpGalaxyMap(key.c_str(), layout.c_str(), out.c_str(), theirs ? source.c_str() : nullptr);
    if (result != 0) {
        DeleteFileW(work.c_str());
        if (result == 3) KmrpRuntimeLog("[KMRP] galaxy map: the Override folder's galaxymap.gui is not the game's "
                                        "640x480 layout; it is left to the game");
        else KmrpRuntimeLog("[KMRP] galaxy map: could not be placed; the map is left as live layout made it");
        return false;
    }
    SetFileAttributesW(target.c_str(), FILE_ATTRIBUTE_NORMAL);
    if (!MoveFileExW(work.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(work.c_str());
        return false;
    }
    if (KmrpDebugLogs() || theirs)
        KmrpRuntimeLog(theirs ? "[KMRP] galaxy map: the destinations of the Override folder's galaxymap.gui placed on KMRP's map"
                              : "[KMRP] galaxy map: the planets placed where the game's own layout has them");
    return true;
}

// The main menu's buttons on the bars of their art, in each of the size's main-menu
// layouts (the game picks one by the screen), written into `folder` as the galaxy map is.
// The game's layout spaces the buttons 24 apart and the art's bars 25, which a caption
// drifting six pixels off its bar shows at three times (macos/tools/kmrp-guiadapt.c,
// KmrpMainMenuBars; the maintainer, 2026-10-22). A layout the player's Override has is left
// to the game.
bool AdaptMainMenuK1(const std::wstring& set, const std::wstring& folder)
{
    bool any = false;
    for (const wchar_t* name : {L"mainmenu.gui", L"mainmenu8x6.gui", L"mainmenu10x7.gui", L"mainmenu12x9.gui",
                                L"mainmenu16x12.gui"}) {
        if (OverrideHas(name)) {
            // The bars are KMRP's art's; a mod's menu keeps its own button places.
            char line[200];
            sprintf_s(line, "[KMRP] compatibility: Override's %ls: the buttons are not put on the bars of KMRP's "
                      "menu art; the mod's places are kept", name);
            KmrpRuntimeLog(line);
            continue;
        }
        const std::wstring target = folder + L"\\" + name, work = target + L".tmp" + Pid();
        const std::string layout = KmrpUtf8PathK1(LayoutBase(folder, name)), out = KmrpUtf8PathK1(work);
        if (layout.empty() || out.empty() || KmrpMainMenuBars(layout.c_str(), out.c_str()) != 0) {
            DeleteFileW(work.c_str());
            continue;
        }
        SetFileAttributesW(target.c_str(), FILE_ATTRIBUTE_NORMAL);
        if (!MoveFileExW(work.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            DeleteFileW(work.c_str());
            continue;
        }
        any = true;
    }
    return any;
}

// Live Adaptive Layout: the screens its table lists, laid out for the size from the file the
// game would load, a mod's 640x480 file in Override or else the game's own (through
// chitin.key), written into `folder` as the galaxy map is. A mod's file laid out for another
// size is left to the game, as before. Until 2026-10-28 these screens came only from the set,
// and a mod's file took the place of the whole screen at 640x480; until 2026-10-30 the set
// still carried a copy of each, which this covered and which the sets no longer hold.
bool AdaptLiveLayoutK1(const std::wstring& set, const std::wstring& folder, int width, int height)
{
    const std::wstring game = GameFolder();
    if (game.empty()) return false;
    const std::string key = KmrpUtf8PathK1(game + L"\\chitin.key");
    if (key.empty()) return false;
    // The set's folder: its prompt manifest (the Container is widened for the caption it
    // measured) and its kmrplayout.gui (the donor of confirm.gui's badge label).
    const std::string setFolder = KmrpUtf8PathK1(set);
    int written = 0, theirs = 0;
    for (int i = 0; i < KmrpLiveLayoutCount(); ++i) {
        const std::wstring name = Wide(KmrpLiveLayoutName(i));
        // The 32-slot roster's file is AdaptPartyRosterK1's, written just before this: it
        // builds its pages from this screen laid out for the size and a mod's, and keeps them.
        if (managedPartyRoster && Lower(name) == L"partyselection.gui") continue;
        const bool mod = OverrideHas(name);
        const std::wstring target = folder + L"\\" + name, work = target + L".tmp" + Pid();
        const std::string out = KmrpUtf8PathK1(work), source = mod ? KmrpUtf8PathK1(game + L"\\override\\" + name) : std::string();
        if (out.empty() || (mod && source.empty())) continue;
        const int result = KmrpLiveLayoutSet(key.c_str(), KmrpLiveLayoutName(i), mod ? source.c_str() : nullptr,
                                             width, height, out.c_str(), setFolder.c_str());
        // What it noted about a mod's file: an already-scaled canvas, moves carried, a
        // line-up kept, or the feature that is off (KmrpLiveLayoutNotes).
        if (mod) LogCompatibilityNotes("Override's ", KmrpLiveLayoutNotes());
        if (result != 0) {
            DeleteFileW(work.c_str());
            char line[200];
            if (result == 3) sprintf_s(line, "[KMRP] compatibility: Override's %s: Live Adaptive Layout is off for "
                                             "this screen; the mod's file is used as it is", KmrpLiveLayoutName(i));
            else sprintf_s(line, "[KMRP] live layout: %s could not be laid out (%d); the game's own is used",
                           KmrpLiveLayoutName(i), result);
            KmrpRuntimeLog(line);
            continue;
        }
        SetFileAttributesW(target.c_str(), FILE_ATTRIBUTE_NORMAL);
        if (!MoveFileExW(work.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            DeleteFileW(work.c_str());
            continue;
        }
        ++written;
        if (mod) ++theirs;
    }
    if (theirs || KmrpDebugLogs()) {
        char line[200];
        sprintf_s(line, "[KMRP] live layout: %d screens laid out for %dx%d, %d of them from the Override folder's files",
                  written, width, height, theirs);
        KmrpRuntimeLog(line);
    }
    // A mod's mouse and keyboard HUD file, given the combat cues KMRP's own carry (2026-10-30).
    // Its places are the module's table's (K1PcHud.cpp), the cues' too; the file is copied
    // as it is with the two labels added, into the folder the game searches before Override.
    for (int i = 0; const char* hudName = KmrpHudFileName(i); ++i) {
        const std::wstring name = Wide(hudName);
        if (!OverrideHas(name)) continue;
        const std::wstring target = folder + L"\\" + name, work = target + L".tmp" + Pid();
        const std::string out = KmrpUtf8PathK1(work), source = KmrpUtf8PathK1(game + L"\\override\\" + name);
        if (out.empty() || source.empty()) continue;
        const int result = KmrpHudCues(source.c_str(), out.c_str());
        char line[200];
        if (result != 0) {
            DeleteFileW(work.c_str());
            if (result != 3) {
                sprintf_s(line, "[KMRP] HUD cues: the Override folder's %s could not be given them (%d)", hudName, result);
                KmrpRuntimeLog(line);
            }
            continue;
        }
        SetFileAttributesW(target.c_str(), FILE_ATTRIBUTE_NORMAL);
        if (!MoveFileExW(work.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING)) { DeleteFileW(work.c_str()); continue; }
        ++written;
        sprintf_s(line, "[KMRP] HUD cues: the Override folder's %s given the combat cues", hudName);
        KmrpRuntimeLog(line);
    }
    return written > 0;
}

// A file of the bundled HD item icons (JackInTheBox's KOTOR 1 HD Icon Pack): among
// the common files those are the .tpc files named ia_*, ii_* and iw_*, the game's
// own names for armour, item and weapon icons, 351 of them and nothing else
// (testing/regression/Test-NativeAssetsBank.py holds the bank to that).
bool HdIcon(const std::string& name)
{
    if (name.size() < 8 || _stricmp(name.c_str() + name.size() - 4, ".tpc") != 0) return false;
    const char kind = static_cast<char>(name[1] | 0x20);
    return (name[0] | 0x20) == 'i' && (kind == 'a' || kind == 'i' || kind == 'w') && name[2] == '_';
}

// The common files, unpacked once a build: all but the three font styles' sources,
// which only CachedFont reads, from the pack. Called under the build lock.
bool BuildStore()
{
    return Build(store, "store\n", [](const std::wstring& work) {
        std::vector<unsigned char> data;
        const Group* common = CommonGroup();
        if (!common) return false;
        for (const auto& entry : common->entries) {
            if (!entry.name.compare(0, 4, "kmrf")) continue;
            if (!Decode(entry.key, data) || !WriteNew(work + L"\\" + Wide(entry.name), data)) return false;
        }
        return true;
    });
}

// This run's common files: links to the store but for what the player's Override has,
// and the bundled HD item icons only while their option (hd-icons, on by default) is
// on: left out, the game draws its own icons of the same names. Once a run.
bool LinkArtwork()
{
    RemoveFlat(cache);
    if (!CreateDirectoryW(cache.c_str(), nullptr)) return false;
    const bool hdIcons = KmrpPatchOption(L"hd-icons", 1) != 0;
    const Group* common = CommonGroup();
    if (!common) return false;
    unsigned yielded = 0;
    for (const auto& entry : common->entries) {
        if (!entry.name.compare(0, 4, "kmrf") || (!hdIcons && HdIcon(entry.name))) continue;
        const std::wstring name = Wide(entry.name);
        if (OverrideHas(name)) { ++yielded; continue; }
        if (!Link(store + L"\\" + name, cache + L"\\" + name)) return false;
    }
    if (yielded) {
        char line[160];
        sprintf_s(line, "[KMRP] %u of KMRP's common files left out: the Override folder has its own", yielded);
        KmrpRuntimeLog(line);
    }
    return true;
}

// The HUD files the game never loads: tools/build_native_assets.py UNLOADED_HUD, the
// same seven; Test-NativeAssetsBank.py stops if the two lists differ.
const wchar_t* const kUnloadedHud[] = {L"mi8x6.gui", L"mipc8x6.gui", L"mipc10x7.gui", L"mipc12x9.gui",
                                       L"mipc16x12.gui", L"mipc212x9.gui", L"mipc216x12.gui"};

// The set for a size: the listed size's own, or the nearest by height, then by shape
// (the installer's rule).
const Group* SetFor(int width, int height, bool& exact)
{
    const Group* selected = nullptr;
    for (const auto& group : groups) {
        if (!group.width) continue;
        if (!selected || std::abs(static_cast<int>(group.height) - height) < std::abs(static_cast<int>(selected->height) - height) ||
            (std::abs(static_cast<int>(group.height) - height) == std::abs(static_cast<int>(selected->height) - height) &&
             std::abs(double(group.width) / group.height - double(width) / height) <
             std::abs(double(selected->width) / selected->height - double(width) / height))) selected = &group;
    }
    exact = selected && static_cast<int>(selected->width) == width && static_cast<int>(selected->height) == height;
    return selected;
}

std::wstring GameFolder()
{
    wchar_t game[MAX_PATH];
    return KmrpGameFolder(game) ? std::wstring(game) : std::wstring();
}

// A file's size and time, for a stamp: what is made from the player's game belongs to
// the files it was made from.
std::string FileStamp(const std::wstring& path)
{
    WIN32_FILE_ATTRIBUTE_DATA info{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &info)) return "none";
    char text[64];
    sprintf_s(text, "%lu.%lu.%lu.%lu", info.nFileSizeHigh, info.nFileSizeLow,
              info.ftLastWriteTime.dwHighDateTime, info.ftLastWriteTime.dwLowDateTime);
    return text;
}

// A size's set in the cache, made the first time the size is used (or ahead, Prebuild):
// the files the bank holds; for a size the bank has no set for, or whose set it leaves
// files of to the helper, the blend helper's, given the reference metrics
// (ReferenceTxi); for a listed size the bank's files again where the helper's differ,
// every file held against the index; and what KMRP makes from the player's own game for
// the height (the tutorial popup's icons and tutorial.2da, the hex row frames, the feat,
// power and skill icons at this height's row size, the swoop race's HUD model), which
// no release may carry. Not fatal: a game without its texture pack keeps the game's own
// icons. Called under the build lock.
bool BuildSet(int width, int height, std::wstring& directory)
{
    bool exact = false;
    const Group* selected = SetFor(width, height, exact);
    if (!selected) return false;
    const std::wstring game = GameFolder();
    if (game.empty()) return false;
    const std::wstring packPath = game + L"\\TexturePacks\\swpc_tex_gui.erf", keyPath = game + L"\\chitin.key";
    // "art 2": sets made before 2026-10-23 by the installer's prebuild have no tutorial
    // icons, tutorial.2da or row frames (kmrp-gameart read the key's BIF from the current
    // folder), so they are made again. "art 3" (2026-10-31): sets before it have no
    // kmrp_derive.txt, the record of what each generated file is made from that
    // DeriveFromOverrideK1 makes it again from, so they are made again too.
    const std::string stamp = std::to_string(width) + "x" + std::to_string(height) + " pack " + FileStamp(packPath) +
                              " key " + FileStamp(keyPath) + " art 3\n";
    directory = root + L"\\sets\\" + std::to_wstring(width) + L"x" + std::to_wstring(height);
    // An art helper that failed with the game's files there, which a game short of memory can
    // do (each reads the 106 MB texture pack whole): the set is used, but it is not sealed, so
    // the next two starts try again. It was sealed for good until 2026-11-01 (audit GUI-5). A
    // third failure is the files themselves, a replaced pack say, and is sealed, or every
    // start would rebuild the set. The game's files absent is no failure.
    const std::wstring triesPath = directory + L".tries";
    bool seal = true;
    const bool built = Build(directory, stamp, [&](const std::wstring& work) {
        // Where the time goes, for the debug log: the pack's files, the blend helper, the
        // check against the index, the icons, the game's art, the swoop HUD.
        ULONGLONG mark = GetTickCount64(), part[6]{};
        auto lap = [&](int which) { const ULONGLONG now = GetTickCount64(); part[which] += now - mark; mark = now; };
        std::vector<unsigned char> output;
        const std::string directory8 = KmrpUtf8PathK1(work);
        if (directory8.empty()) return false;
        unsigned left = 0;
        for (const auto& entry : selected->entries) if (!objects.count(entry.key)) ++left;
        // The pack's files, written as Decode checked them. For a listed size they go in
        // after the blend helper has run, over what it wrote, but for the one it reads
        // (kmrp_prompts.txt; the build's HELPER_INPUTS, with the font metrics below): they
        // are the files it makes differently from the build or does not make, so only the
        // files left to it need holding against the index. For any other size the nearest
        // set's files go in first and the helper writes the size's own over them. Until
        // 2026-10-19 every file was written first, read back, and read again after the
        // helper, which cost 3 to 10 s a size once the installer made every size.
        auto stored = [&](bool helperInputs) {
            for (const auto& entry : selected->entries) {
                if (!objects.count(entry.key) || (helperInputs && entry.name != "kmrp_prompts.txt")) continue;
                if (!Decode(entry.key, output) || !WriteNew(work + L"\\" + Wide(entry.name), output)) return false;
            }
            return true;
        };
        const bool helper = !exact || left;
        if (!stored(exact && helper)) return false;
        lap(0);
        if (helper) {
            std::string table;
            if (!TablePath(table) || !ReferenceTxi(height, output) ||
                !WriteNew(work + L"\\dialogfont16x16.txi", output)) return false;
            if (KmrpGuiBlend(table.c_str(), width, height, directory8.c_str(), directory8.c_str())) return false;
            // The fonts are the fonts folder's.
            DeleteFileW((work + L"\\dialogfont16x16.txi").c_str());
            lap(1);
            if (exact) {
                if (!stored(false)) return false;
                lap(0);
                unsigned differing = 0;
                for (const auto& entry : selected->entries) {
                    if (objects.count(entry.key)) continue;
                    Key measured;
                    if (!Read(work + L"\\" + Wide(entry.name), output) ||
                        !KmrpSha256(output.data(), static_cast<unsigned>(output.size()), measured) || measured != entry.key)
                        ++differing;
                }
                if (differing) {
                    char line[200];
                    sprintf_s(line, "[KMRP] warning: %u of the %u interface files the helper makes for %dx%d were made "
                              "differently than the build made them", differing, left, width, height);
                    KmrpRuntimeLog(line);
                }
            }
        }
        // Live Adaptive Layout's screens are laid out for the size each time from the file the
        // game would load (AdaptLiveLayoutK1, the party roster's base too), so the set holds
        // none: the pack's index names none since 2026-10-30, and the blend helper's are taken
        // out. Before, each size's set carried its own copy, which the run-time file covered.
        for (int i = 0; i < KmrpLiveLayoutCount(); ++i)
            DeleteFileW((work + L"\\" + Wide(KmrpLiveLayoutName(i))).c_str());
        // The HUD files the game never loads with KMRP installed: its selector reaches only
        // mipc210x7 and mipc28x6 (tools/build_native_assets.py, UNLOADED_HUD, says why). The
        // pack's index names none since 2026-12-05; the helper's are taken out here.
        for (const wchar_t* name : kUnloadedHud) DeleteFileW((work + L"\\" + name).c_str());
        lap(2);
        // The icons the bank already supplies are not the helpers' to make. Beside the
        // folder, not in it: the game must not see it as a resource.
        const std::string game8 = KmrpUtf8PathK1(game);
        if (game8.empty()) return true;
        const std::string pack = game8 + "\\TexturePacks\\swpc_tex_gui.erf", key = game8 + "\\chitin.key";
        const std::string reserved = directory8 + ".reserved.txt";
        const std::wstring reservedW = work + L".reserved.txt";
        FILE* list = nullptr;
        if (!_wfopen_s(&list, reservedW.c_str(), L"w") && list) {
            for (const auto& group : groups) {
                if (&group != selected && group.width != 0) continue;
                for (const auto& entry : group.entries) fprintf(list, "%s\n", entry.name.c_str());
            }
            fclose(list);
        }
        const bool gameFiles = GetFileAttributesW(packPath.c_str()) != INVALID_FILE_ATTRIBUTES &&
                               GetFileAttributesW(keyPath.c_str()) != INVALID_FILE_ATTRIBUTES;
        const int icons = KmrpAbilityIcons(pack.c_str(), static_cast<unsigned>(height), directory8.c_str(), reserved.c_str());
        DeleteFileW(reservedW.c_str());
        if (icons != 0 && gameFiles) {
            seal = false;
            char line[160];
            sprintf_s(line, "[KMRP] warning: the skill and feat icons for %dx%d could not be made from the game's files",
                      width, height);
            KmrpRuntimeLog(line);
        }
        lap(3);
        // All or nothing: without its files the tutorial popup tiles the game's small icon,
        // so a failure is always written (it was silent until 2026-10-23).
        if (KmrpGameArt(pack.c_str(), key.c_str(), static_cast<unsigned>(height), directory8.c_str()) != 0) {
            if (gameFiles) seal = false;
            char line[200];
            sprintf_s(line, "[KMRP] warning: the tutorial popup's icons, tutorial.2da and the row frames for %dx%d "
                      "could not be made from the game's files", width, height);
            KmrpRuntimeLog(line);
        }
        lap(4);
        const int swoop = KmrpSwoopHud(key.c_str(), directory8.c_str(), static_cast<unsigned>(width), static_cast<unsigned>(height));
        lap(5);
        // What was made is a progress note, for the debug log only (KmrpOptions.h): since
        // the installer makes every size (2026-10-19) these lines would otherwise leave a
        // kmrp-kpm.log in every game folder it installs to. A failure is always written.
        if (swoop != 0 && swoop != 1 && swoop != 3) KmrpRuntimeLog("[KMRP] swoop HUD model: could not be written");
        else if (KmrpDebugLogs())
            KmrpRuntimeLog(swoop == 0 ? "[KMRP] swoop HUD model: the parked speed segment moved out of this screen's view"
                         : swoop == 1 ? "[KMRP] swoop HUD model: not the game's own, left as it is"
                                      : "[KMRP] swoop HUD model: the game's own is right for this screen");
        char line[300];
        const int length = sprintf_s(line, "[KMRP] set %dx%d made: %s", width, height,
                  exact ? (left ? "the pack's, with the helper's" : "the pack's") : "blended from the nearest set");
        if (KmrpDebugLogs() && length > 0) {
            sprintf_s(line + length, sizeof line - length, " (ms: pack %llu, helper %llu, check %llu, icons %llu, "
                      "game art %llu, swoop %llu)", part[0], part[1], part[2], part[3], part[4], part[5]);
            KmrpRuntimeLog(line);
        }
        if (seal) return true;
        std::vector<unsigned char> tries;
        const std::size_t count = Read(triesPath, tries) ? tries.size() : 0;
        if (count >= 2) { seal = true; DeleteFileW(triesPath.c_str()); return true; }
        WriteNew(triesPath, std::vector<unsigned char>(count + 1, '.'));
        return true;
    }, &seal);
    if (built && seal) DeleteFileW(triesPath.c_str());
    return built;
}

// This run's folder for a set: links to its files but for what the player's Override
// has. One folder a registration: a folder already given to the game keeps its place in
// the game's search, so a size returned to is given again under a new name.
bool LinkSet(const std::wstring& set, std::wstring& view)
{
    view = root + L"\\set-" + Pid() + L"-" + std::to_wstring(++generation);
    RemoveFlat(view);
    if (!CreateDirectoryW(view.c_str(), nullptr)) return false;
    unsigned yielded = 0;
    for (const auto& name : Names(set)) {
        if (OverrideHas(name)) { ++yielded; continue; }
        if (!Link(set + L"\\" + name, view + L"\\" + name)) return false;
    }
    if (yielded) {
        char line[160];
        sprintf_s(line, "[KMRP] %u of KMRP's interface files left out: the Override folder has its own", yielded);
        KmrpRuntimeLog(line);
    }
    return true;
}
}

const std::wstring& KmrpRuntimeAssetDirectory() { return cache; }

// A size or a font that cannot be allocated, in a 32-bit game short of address space,
// throws std::bad_alloc (the module is built with /EHsc). Out of a hook it would pass
// through the engine's frames and end the game, so each entry the game's thread calls
// that reads the pack or fits a font answers "not done" instead, as the installer's
// KmrpRuntimeAssetsPrepare does (audit THR-3; docs/crash-audit-2026-12.md, C-05).
template<class Work>
bool Unthrown(const char* what, Work work)
{
    try {
        return work();
    } catch (const std::exception& e) {
        char line[240];
        sprintf_s(line, "[KMRP] %s failed: %.180s", what, e.what());
        KmrpRuntimeLog(line);
        return false;
    }
}

bool KmrpRuntimeApplyTextPreferencesK1()
{
    return Unthrown("applying the text options", [] { return ApplyTextPreferences(); });
}

std::uint64_t KmrpRuntimeOverrideFontSetK1()
{
    return OverrideFontSet();
}

bool KmrpRuntimeIsFontK1(const char* name)
{
    if (!name) return false;
    for (const char* font : fontNames) if (!_stricmp(name, font)) return true;
    return false;
}

// CAurTextureBasic::Init's common return ("LoadTXI" here), before the texture reaches
// any font layout consumer. EDI is still the texture here (0x00422CC1). Whichever of
// Init's two paths ran (a loose .txi read, or the stored text parsed again, as on a
// resolution reload) has finished.
//
// Scaling in a later GUI frame left the first line measured at the original
// size and drawn at the new size. Apply the same five dimensional fields here,
// before any caller can measure; glyph coordinates and the source files stay.
extern "C" void __cdecl KmrpFontMetricsLoadedK1(void* object)
{
    if (!object || overrideFontHeights.empty()) return;
    char* const texture = static_cast<char*>(object);
    float* const info = *reinterpret_cast<float**>(texture + 0x38);
    if (!info) return; // missing TXI and non-font textures have no font info
    char name[17] = {};
    std::memcpy(name, texture + 0x98, 16);
    CharLowerBuffA(name, static_cast<DWORD>(std::strlen(name)));
    const auto found = overrideFontHeights.find(name);
    if (found == overrideFontHeights.end()) return;
    const float own = info[1];
    if (!(own > 0.001f) || !(own < 100.0f)) return;
    const float target = found->second * (static_cast<float>(KmrpTextSizeForFontK1(name)) / KmrpTextOptions::Default);
    const float factor = target / own;
    if (!(factor > 0.01f) || !(factor < 128.0f) || own == target) return;
    for (int field = 1; field <= 5; ++field) info[field] *= factor;
    info[1] = target; // exact target makes repeat notifications idempotent
    char line[160];
    sprintf_s(line, "[KMRP] %s font %s metrics scaled %.2f times before layout",
              KmrpTextFontStyleK1() == KmrpTextOptions::Modded && OverrideFont(name) ? "Override's" : "KMRP's", name, factor);
    KmrpRuntimeLog(line);
}

extern "C" void __cdecl KmrpPrepareResourcesK1(void* manager)
{
    // Once: this runs on every resource lookup, and a failure (a full disk, a folder that
    // cannot be named to the game, no pack) repeated all the work each time (audit THR-2).
    // A change of size tries again, from KmrpResolutionRequestedK1 and KmrpModeSwitchK1.
    static bool busy = false, tried = false;
    if (busy || tried || registered || !manager || manager != *reinterpret_cast<void**>(0x7A39E8)) return;
    busy = true;
    wchar_t ini[MAX_PATH];
    DWORD size = GetModuleFileNameW(nullptr, ini, MAX_PATH);
    wchar_t* slash = size && size < MAX_PATH ? wcsrchr(ini, L'\\') : nullptr;
    if (slash && KmrpSetFileName(ini, slash, L"swkotor.ini")) {
        int width = GetPrivateProfileIntW(L"Graphics Options", L"Width", 800, ini);
        int height = GetPrivateProfileIntW(L"Graphics Options", L"Height", 600, ini);
        KmrpRuntimeAssetsDimensions(width, height);
    }
    tried = true;
    if (!registered) KmrpRuntimeLog("[KMRP] the interface files could not be prepared; the game runs without them");
    busy = false;
}

// The installer's rule (GuiBlend.Covers), asked of the same table by the same
// helper. Asked once per size: the game's resolution list asks for every mode the
// driver offers.
bool KmrpRuntimeAssetsCovers(int width, int height)
{
    static std::map<std::pair<int, int>, bool> known;
    if (width < 640 || height < 480 || width > 32767 || height > 32767) return false;
    if (!Initialize()) return false;
    Locked lock;
    const auto size = std::make_pair(width, height);
    const auto found = known.find(size);
    if (found != known.end()) return found->second;
    bool covered = false;
    for (const auto& group : groups)
        if (static_cast<int>(group.width) == width && static_cast<int>(group.height) == height) covered = true;
    std::string table;
    if (!covered && TablePath(table))
        covered = KmrpGuiBlendCovers(table.c_str(), static_cast<unsigned>(width), static_cast<unsigned>(height)) != 0;
    known[size] = covered;
    return covered;
}

namespace {
// Every size the display offers (the game's display, the main one) that KMRP covers,
// largest first: the sizes the game's resolution list offers.
std::vector<std::pair<int, int>> DisplaySizes()
{
    std::set<std::pair<DWORD, DWORD>> modes;
    DEVMODEA mode{};
    mode.dmSize = sizeof mode;
    for (DWORD index = 0; EnumDisplaySettingsA(nullptr, index, &mode); ++index)
        if (mode.dmBitsPerPel == 32) modes.insert({mode.dmPelsWidth, mode.dmPelsHeight});
    std::vector<std::pair<int, int>> sizes;
    for (const auto& size : modes) {
        const int width = static_cast<int>(size.first), height = static_cast<int>(size.second);
        if (KmrpRuntimeAssetsCovers(width, height)) sizes.push_back({width, height});
    }
    std::sort(sizes.begin(), sizes.end(), [](const std::pair<int, int>& a, const std::pair<int, int>& b) {
        return static_cast<long long>(a.first) * a.second > static_cast<long long>(b.first) * b.second;
    });
    return sizes;
}

// Every size the display offers that KMRP covers, made ahead in the background, sets
// and fonts, after the first size is in place: the installer has made them already
// (KmrpRuntimeAssetsPrepare), so this finds them made, unless the display or the cache
// has changed since (the maintainer, 2026-10-19: "let's actually create all the
// supported resolutions"; until then the five largest). A size made already costs a look
// at its marker. One size at a time under the build lock, so a change of size in the
// game waits for one at most.
DWORD WINAPI Prebuild(void*)
{
    SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);
    const ULONGLONG started = GetTickCount64();
    std::string sizes;
    // An exception out of this thread ends the game, so a size that cannot be allocated
    // is skipped (C-05).
    try {
        for (const auto& size : DisplaySizes()) {
            try {
                std::wstring set;
                {
                    Locked lock;
                    if (std::find(givenSizes.begin(), givenSizes.end(), size) != givenSizes.end()) continue;
                    if (!BuildSet(size.first, size.second, set)) continue;
                }
                PrefitFonts(size.second);
                sizes += (sizes.empty() ? "" : ", ") + std::to_string(size.first) + "x" + std::to_string(size.second);
            } catch (const std::exception&) {
                ForgetUnpacked();
            }
        }
    } catch (const std::exception&) {
    }
    ForgetUnpacked();
    if (KmrpDebugLogs()) {
        char line[1200];
        sprintf_s(line, "[KMRP] sizes ready ahead: %.1000s (%llu ms)", sizes.empty() ? "none" : sizes.c_str(),
                  GetTickCount64() - started);
        KmrpRuntimeLog(line);
    }
    return 0;
}
}

int KmrpRuntimeAssetsPrepare(int share, int shares, KmrpPrepareStep step, void* context)
{
    if (shares < 1 || share < 0 || share >= shares || !Initialize()) return -1;
    // This worker's share: the common files for the first, and every shares-th size from
    // its own. The helpers keep their state in globals, so the installer runs a worker a
    // process (ArtPreparation, KpmEdition.cs).
    std::vector<std::pair<int, int>> sizes;
    const std::vector<std::pair<int, int>> all = DisplaySizes();
    for (std::size_t i = share; i < all.size(); i += shares) sizes.push_back(all[i]);
    const int total = (share == 0 ? 1 : 0) + static_cast<int>(sizes.size());
    int done = 0;
    if (share == 0) {
        if (step && step(0, total, 0, 0, context)) { ClosePack(); return -1; }
        Locked lock;
        if (!BuildStore()) { ClosePack(); return -1; }
        done = 1;
    }
    int made = 0;
    for (const auto& size : sizes) {
        if (step && step(done, total, size.first, size.second, context)) break;
        std::wstring set;
        bool built = false;
        // An exception leaving this thread would end the game, and a size can fail to
        // allocate in a 32-bit process; the size is then made when first needed (audit THR-3).
        try {
            {
                Locked lock;
                built = BuildSet(size.first, size.second, set);
            }
            if (built) {
                const ULONGLONG fonts = GetTickCount64();
                PrefitFonts(size.second);
                if (KmrpDebugLogs()) {
                    char line[120];
                    sprintf_s(line, "[KMRP] fonts for %d lines ready in %llu ms", size.second, GetTickCount64() - fonts);
                    KmrpRuntimeLog(line);
                }
                ++made;
            }
        }
        catch (const std::exception&) {
            KmrpRuntimeLog("[KMRP] preparing a size failed; it is made when first needed");
        }
        ++done;
    }
    ClosePack();
    if (step) step(total, total, 0, 0, context);
    return made;
}

namespace {
bool Dimensions(int width, int height);
}

bool KmrpRuntimeAssetsDimensions(int width, int height)
{
    return Unthrown("preparing a size's interface files", [=] { return Dimensions(width, height); });
}

namespace {
bool Dimensions(int width, int height)
{
    if (width == currentWidth && height == currentHeight) return true;
    if (!Initialize() || !KmrpRuntimeAssetsCovers(width, height)) return false;
    // Where a size's time goes, for the debug log: milliseconds per part, in the order
    // they run.
    LARGE_INTEGER frequency{}, mark{};
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&mark);
    double part[6]{};
    auto lap = [&](int which) {
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        part[which] += 1000.0 * static_cast<double>(now.QuadPart - mark.QuadPart) / static_cast<double>(frequency.QuadPart);
        mark = now;
    };
    // 1. The common files and the size's set in the cache, each made once.
    std::wstring set;
    {
        Locked lock;
        if (!BuildStore()) { KmrpRuntimeLog("[KMRP] the common files could not be written to the cache"); return false; }
        lap(0);
        if (!BuildSet(width, height, set)) {
            char line[160];
            sprintf_s(line, "[KMRP] the interface files for %dx%d could not be made", width, height);
            KmrpRuntimeLog(line);
            return false;
        }
        // In use from here, before the lock is let go: Prebuild must not empty it
        // between now and the game being given it.
        if (std::find(givenSizes.begin(), givenSizes.end(), std::make_pair(width, height)) == givenSizes.end())
            givenSizes.emplace_back(width, height);
        lap(1);
    }
    // 2. The fonts at the sizes in use for this height.
    fontHeight = height;
    overrideFontHeights.clear();
    if (!ApplyTextPreferences()) return false;
    lap(2);
    // 3. What the game is shown: the cache's own folders when the player's Override has
    // none of their files, the usual case; else this run's folders of links, without
    // Override's files (LinkArtwork, LinkSet), which cost about a second for the common
    // files and half a second for a set on the maintainer's PC (2026-10-19). The common
    // files once a run (the store itself only with the HD icons, which it holds, wanted);
    // the set each time, with the party roster adapted in a folder of its own, searched
    // before the set, when the set is shown as it is.
    if (!registered) {
        bool own = KmrpPatchOption(L"hd-icons", 1) != 0;
        if (const Group* common = CommonGroup())
            for (const auto& entry : common->entries)
                if (own && entry.name.compare(0, 4, "kmrf") && OverrideHas(Wide(entry.name))) own = false;
        if (own) cache = store;
        else if (!LinkArtwork()) return false;
    }
    bool theirs = false;
    for (const auto& name : Names(set)) if (OverrideHas(name)) { theirs = true; break; }
    std::wstring view = set, roster;
    // The galaxy map (AdaptGalaxyMapK1), the main menu (AdaptMainMenuK1) and the screens Live
    // Adaptive Layout lays out (AdaptLiveLayoutK1) are adapted the same way, beside the roster.
    // In this order: the roster first (live layout leaves its file alone), then live layout,
    // then the galaxy map and the main menu on what live layout wrote (LayoutBase). Until
    // 2026-10-30 live layout came last and wrote the galaxy map over AdaptGalaxyMapK1's
    // (since 32b426e, 2026-10-28): the planets stood where High Resolution Menus put them,
    // not where the game's own layout does (issue 67), measured at 3440x1440 that day.
    if (theirs) {
        if (!LinkSet(set, view)) return false;
        AdaptPartyRosterK1(set, view, width, height);
        AdaptLiveLayoutK1(set, view, width, height);
        AdaptGalaxyMapK1(set, view);
        AdaptMainMenuK1(set, view);
        DeriveFromOverrideK1(set, view, width, height);
    } else {
        ++generation;
        roster = root + L"\\roster-" + Pid() + L"-" + std::to_wstring(generation);
        RemoveFlat(roster);
        bool adapted = CreateDirectoryW(roster.c_str(), nullptr) != 0;
        if (adapted) {
            const bool party = AdaptPartyRosterK1(set, roster, width, height);
            const bool live = AdaptLiveLayoutK1(set, roster, width, height);
            const bool galaxy = AdaptGalaxyMapK1(set, roster);
            const bool menu = AdaptMainMenuK1(set, roster);
            // Files made from a source Override has under another name (the tutorial
            // popup's copies of a mod's icons), when none of the set's own names is there.
            const bool derived = DeriveFromOverrideK1(set, roster, width, height);
            adapted = party || galaxy || menu || live || derived;
        }
        if (!adapted) {
            RemoveFlat(roster);
            roster.clear();
        }
    }
    lap(3);
    // 4. Given to the game: the common files and the fonts once, the set each time, so
    // the newest set is searched first (and its roster before it), then the fonts, then
    // the common files. A set returned to is given again under a new name: a folder
    // already given keeps its place in the game's search.
    //
    // The older sets' tables stay given. CExoResMan::AddKeyTable (0x00406E20) gives a new
    // table the lowest ID free from 1 to 63, and a resource carries its table's ID in six
    // bits; with all 63 taken, new tables share ID 0 and a lookup can reach the wrong
    // table's files. So a few dozen display-size changes in one run, fewer with many other
    // tables open, would exhaust the IDs (none measured; the installer makes every size,
    // so a change costs no time, only an ID). CExoResMan::RemoveResourceDirectory
    // (0x004088D0) would give an old set's ID back, but it destroys the table under every
    // resource still demanded from it, the textures on screen while the size changes,
    // so it is not called before that is checked in the game.
    if (!registered) {
        if (!RegisterFolder(cache, "kmrpart") || !RegisterFolder(fontsView, "kmrpfont")) return false;
        registered = true;
    }
    if (!RegisterFolder(view, "kmrpset" + std::to_string(generation))) return false;
    if (!roster.empty() && !RegisterFolder(roster, "kmrproster" + std::to_string(generation))) return false;
    lap(4);
    ForgetUnpacked();
    setView = view;
    rosterView = roster;
    currentWidth = width; currentHeight = height;
    if (KmrpDebugLogs()) {
        char line[300];
        sprintf_s(line, "[KMRP] timing %dx%d in ms: common files %.0f, the size's set %.0f, fonts %.0f, "
                  "this run's folders %.0f, registering %.0f",
                  width, height, part[0], part[1], part[2], part[3], part[4]);
        KmrpRuntimeLog(line);
    }
    static bool ahead = false;
    if (!ahead) {
        ahead = true;
        if (HANDLE thread = CreateThread(nullptr, 0, Prebuild, nullptr, 0, nullptr)) CloseHandle(thread);
    }
    return true;
}
}

const std::wstring& KmrpRuntimeLayoutDirectory() { return setView; }

// The Icon Size slider moved (K1TextOptions.cpp): the rows sized for the icons
// (KmrpRuntimeEngineRefreshK1). The engine draws the icons at the size itself
// (K1RuntimeLayout.cpp, SkillRowExtent and ChainRowExtent); nothing is made.
bool KmrpRuntimeApplyIconSizeK1()
{
    return KmrpRuntimeEngineRefreshK1();
}

// A layout as the game reads it at the size in use: the adapted party roster from its
// own folder when there is one, else the set's.
std::wstring KmrpRuntimeLayoutFile(const std::wstring& name)
{
    if (!rosterView.empty()) {
        const std::wstring adapted = rosterView + L"\\" + name;
        if (GetFileAttributesW(adapted.c_str()) != INVALID_FILE_ATTRIBUTES) return adapted;
    }
    return setView + L"\\" + name;
}

// Optional copied path for the independent controller preload worker. No GUI or
// resource object crosses the module boundary and the worker never calls this.
extern "C" int __cdecl KmrpPreloadGuiPathK1(const char* name, wchar_t* out, unsigned capacity)
{
    if (!name || !out || !capacity || std::strlen(name) > 16 || std::strpbrk(name, "/\\:")) return 0;
    const std::wstring resource(name, name + std::strlen(name));
    const std::wstring path = *name ? KmrpRuntimeLayoutFile(resource + L".gui") : cache;
    if (path.size() >= capacity || GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return 0;
    std::memcpy(out, path.c_str(), (path.size() + 1) * sizeof(wchar_t));
    return 1;
}
