// Controller-owned preload requests. The movie callback only submits copied paths;
// file I/O, decoding and drawing run on the existing picture worker. GPU upload and
// directory registration are collected only with a context on the GUI thread.
#include "K1EngineAddresses.h"
#include "K1ControllerPreload.h"
#include "K1GuiPreloadData.h"
#include "K1ResourceFolder.h"
#include <windows.h>
#include <mutex>
#include <set>
#include <string>
#include <memory>
#include <atomic>
#include <cstdlib>
#include "K1ControllerBackend.h"
#include "K1NativeJoystick.h"
#include "K1RuntimeAssets.h"


namespace {
std::mutex stateLock;
std::set<std::string> textures;
std::vector<std::string> readyTextures;
std::vector<void*> keptTextures;
struct ClassCache { std::string fill; ClassBoxK1 panel{}, cancel{}; ClassArtResultK1 art; bool ready = false; };
ClassCache classCache;
int queuedWidth = 0, queuedHeight = 0;
unsigned framesSinceLook = 0;
std::wstring queuedClassPath;
std::atomic<unsigned> generation{0};

// Long paths are held on the heap: 32,768 characters are 64 KB, and the callers run from the
// per-frame preload and from every queued texture (audit F-12, 2026-12-05).
constexpr unsigned kLongPath = 32768;
// A path from KMRP's module (KmrpPreloadGuiPathK1, K1RuntimeAssets.cpp): a layout `name`.gui,
// or with "" its asset folder. Empty when KMRP's module or the file is not there.
std::wstring CorePath(const char* name) {
    using PathFn = int(__cdecl*)(const char*, wchar_t*, unsigned);
    HMODULE core = GetModuleHandleW(L"kmrp.dll");
    auto path = core ? reinterpret_cast<PathFn>(GetProcAddress(core, "KmrpPreloadGuiPathK1")) : nullptr;
    std::wstring out;
    if (!path) return out;
    out.assign(kLongPath, L'\0');
    out.resize(path(name, &out[0], kLongPath) ? wcsnlen(out.c_str(), kLongPath) : 0);
    return out;
}
std::wstring GameDirectory() {
    std::wstring out(kLongPath, L'\0');
    out.resize(GetModuleFileNameW(nullptr, &out[0], kLongPath));
    const auto slash = out.find_last_of(L"\\/");
    return slash == std::wstring::npos ? L"." : out.substr(0, slash);
}
bool Same(const ClassBoxK1& a, const ClassBoxK1& b) { return !std::memcmp(&a, &b, sizeof a); }
bool File(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }
std::string CoreAssets() {
    const std::wstring assets = CorePath("");
    return assets.empty() ? std::string() : KmrpUtf8PathK1(assets);
}

void DecodeTexture(const std::string& game, const std::string& assets, const std::string& name) {
    int w = 0, h = 0;
    std::unique_ptr<unsigned char, decltype(&std::free)> pixels(
        KmrpReadPreloadTexture(game.c_str(), assets.c_str(), name.c_str(), &w, &h), &std::free);
    // Reading and decoding warms the file cache; the engine retains the texture
    // on collection. Resources outside the GUI pack (including engine fills)
    // still get their normal engine preload when this reader cannot decode them.
    // Never call AurTextureGetReference or OpenGL on this worker.
    std::lock_guard<std::mutex> lock(stateLock);
    readyTextures.push_back(name);
}
}

extern "C" void __cdecl KmrpQueueTexturePreloadK1(const char* name) {
    if (!name || !*name || std::strlen(name) > 16) return;
    const std::string texture(name), game = KmrpUtf8PathK1(GameDirectory()), assets = CoreAssets();
    {
        std::lock_guard<std::mutex> lock(stateLock);
        if (!textures.insert(texture).second) return;
    }
    KmrpQueueControllerGuiWorkK1([game, assets, texture] { DecodeTexture(game, assets, texture); });
}

void KmrpControllerGuiMovieK1() {
    const int width = *reinterpret_cast<const int*>(K1_SCREEN_WIDTH), height = *reinterpret_cast<const int*>(K1_SCREEN_HEIGHT);
    if (width <= 0 || height <= 0 || KmrpRuntimeAssetDirectory().empty()) return;
    // At a size already seen, a look at KMRP's path each half second or so, not each frame: it
    // can still change at this size, but it is a file query, and this runs every frame (audit
    // THR-7).
    {
        std::lock_guard<std::mutex> lock(stateLock);
        if (width == queuedWidth && height == queuedHeight && ++framesSinceLook < 30) return;
        framesSinceLook = 0;
    }
    const std::wstring classPath = CorePath("classsel");
    unsigned requested;
    {
        std::lock_guard<std::mutex> lock(stateLock);
        if (width == queuedWidth && height == queuedHeight && queuedClassPath == classPath) return;
        queuedWidth = width; queuedHeight = height;
        queuedClassPath = classPath;
        requested = ++generation;
    }
    const std::wstring game = GameDirectory(), folder = KmrpRuntimeAssetDirectory();
    // The costly controller GUI sources, including their source textures. Other
    // screens can join this list without adding another thread or movie hook.
    const char* names[] = {"classsel", "kmrplayout", "pazaaksetup", "pazaakgame", "savename", "galaxymap"};
    struct Source { std::string name, path; };
    std::vector<Source> sources;
    for (const char* name : names) {
        const std::wstring live = CorePath(name);
        std::wstring file = folder + L"\\" + std::wstring(name, name + std::strlen(name)) + L".gui";
        if (!live.empty()) file = live;
        else {
            const std::wstring overrideFile = game + L"\\Override\\" + std::wstring(name, name + std::strlen(name)) + L".gui";
            if (File(overrideFile)) file = overrideFile;
        }
        sources.push_back({name, KmrpUtf8PathK1(file)});
    }
    const std::string root = KmrpUtf8PathK1(game), key = KmrpUtf8PathK1(game + L"\\chitin.key");
    const std::string assets = CoreAssets();
    const char family = KmrpGlyphLetterK1();
    KmrpQueueControllerGuiWorkK1([sources, root, key, assets, requested, family] {
        for (const auto& source : sources) {
            K1PreloadClassInfo info{};
            K1PreloadPicture pictures[512] = {};
            const int count = KmrpReadPreloadGui(key.c_str(), source.path.c_str(), source.name.c_str(), &info, pictures, 512);
            if (count < 0) continue;
            for (int i = 0; i < count; ++i) {
                const auto& p = pictures[i];
                if (!std::strncmp(p.fill, "kmrp", 4)) {
                    std::string name(p.fill); name[3] = family;
                    KmrpWarmControllerPictureK1(name.c_str(), p.width, p.height, false);
                    for (char other : {'p', 's', 'n', 'd'}) if (other != family) {
                        name[3] = other; KmrpWarmControllerPictureK1(name.c_str(), p.width, p.height, true);
                    }
                } else if (!std::strncmp(p.fill, "kmr", 3)) {
                    KmrpWarmControllerPictureK1(p.fill, p.width, p.height, false);
                }
            }
            if (source.name != "classsel" || !info.fill[0]) continue;
            int w = 0, h = 0;
            std::unique_ptr<unsigned char, decltype(&std::free)> pixels(
                KmrpReadPreloadTexture(root.c_str(), assets.c_str(), info.fill, &w, &h), &std::free);
            if (!pixels) continue;
            ClassCache result;
            result.fill = info.fill;
            std::memcpy(&result.panel, info.panel, sizeof result.panel);
            std::memcpy(&result.cancel, info.cancel, sizeof result.cancel);
            if (!BuildClassSelectArtK1(info.fill, result.panel, result.cancel, pixels.get(), w, h, result.art) ||
                !KmrpWritePreloadPictureK1(result.art.drawn, result.art.sheet, w, h)) continue;
            result.art.sheet.clear(); result.art.sheet.shrink_to_fit(); result.ready = true;
            {
                std::lock_guard<std::mutex> lock(stateLock);
                if (requested == generation) classCache = std::move(result);
            }
            DecodeTexture(root, assets, info.fill);
        }
        DecodeTexture(root, assets, "lbl_pazaak");
    });
    ControllerLogK1("preload: controller GUI work queued by movie/startup event");
}

void KmrpControllerGuiPreloadFrameK1() {
    KmrpControllerGuiMovieK1(); // also covers skipped/disabled startup movies
    if (KmrpGuiModelsPendingK1()) return; // preview rendering outranks optional GUI texture uploads
    // Nothing decoded and waiting: no need to ask for the GL context (handoff item 193).
    {
        std::lock_guard<std::mutex> lock(stateLock);
        if (readyTextures.empty()) return;
    }
    using CurrentContext = void* (WINAPI*)();
    // opengl32.dll is never unloaded once the game has it, so its address is looked up once;
    // until the game has loaded it, it is asked again.
    static CurrentContext context = nullptr;
    if (!context) {
        HMODULE gl = GetModuleHandleW(L"opengl32.dll");
        context = gl ? reinterpret_cast<CurrentContext>(GetProcAddress(gl, "wglGetCurrentContext")) : nullptr;
    }
    if (!context || !context()) return;
    for (int i = 0; i < 2; ++i) {
        std::string name;
        {
            std::lock_guard<std::mutex> lock(stateLock);
            if (readyTextures.empty()) break;
            name = std::move(readyTextures.front()); readyTextures.erase(readyTextures.begin());
        }
        void* texture = reinterpret_cast<void*(__cdecl*)(const char*, int)>(K1_LOAD_TEXTURE_REF)(name.c_str(), 0);
        if (texture) {
            reinterpret_cast<void(__thiscall*)(void*)>(0x004214B0)(texture);
            keptTextures.push_back(texture);
        }
    }
}

bool KmrpPreloadedClassArtK1(const char* fill, const ClassBoxK1& panel, const ClassBoxK1& cancel, ClassArtResultK1& out) {
    std::lock_guard<std::mutex> lock(stateLock);
    if (!classCache.ready || classCache.fill != fill || !Same(panel, classCache.panel) || !Same(cancel, classCache.cancel)) return false;
    if (!KmrpPreloadPictureReadyK1(classCache.art.drawn)) return false;
    std::memcpy(out.drawn, classCache.art.drawn, sizeof out.drawn);
    out.selectAt = classCache.art.selectAt; out.cancelAt = classCache.art.cancelAt;
    return true;
}
