/*
  KMRP for macOS, the controller patch: every picture it shows drawn at the size it is shown
  (handoff item 191 C, "Controller Live Adaptive Layout"; docs/controller-live-adaptive-layout.md,
  sections 3 and 4). The Mac port of the drawing half of src/controller-native/K1XboxControls.cpp
  (FindK1Glyph to K1SweepRuntimePictures, KmrpGlyphFitShareK1), which says why each step is taken.

  Until 1.6.1 the Mac carried about a thousand textures made at build time for the game's own
  640x480 buttons (make_controller_assets.py, CARRY_DRAWN), which the engine stretched and shrank
  over whatever it was shown on. Now each picture is kept as outlines in kmrp-glyphs.bin, which
  the patch's bank carries (tools/build_controller_assets.py, pack_glyphs: 136 glyphs, and 172
  scenes, each a texture's name, its size and the glyphs in it with their boxes), and drawn by
  macos/tools/kmrp-glyphs.c, which make_kmrp_patch.py links into this module, at exactly the
  pixel size of the area that shows it. A drawing is written into this run's folder of links as
  <name>.tga with a TXI that turns mipmaps and repeat off ("mipmap 0", "clamp 3"), and the folder
  is listed anew in place (standalone::ListAgain) so the engine finds it, as pazaak.cpp's own
  pictures have been since 2026-11-03. Its name is "kmz", a kind letter ('s' a picture, 'g' a
  glyph), the FNV-1a hash of what it shows (6 hex digits) and its width and height (3 each).

  The five ways a picture is asked for, as on Windows:
    - the sweep, every frame (prompts.cpp's Frame): every panel's own border and every control
      in a panel's list whose fill names a picture. The in-game interface's own controls are in
      no list, and Windows reads 12,737 words of it each frame for their vtables (handoff item
      200): here xbox_hud.cpp hands its known controls to Control at its draw hook instead;
    - a picture set by name (Set, SetDrawn): the HUD's dressing, the Controller Layout and
      remapping screens, the confirmation, conversation and Journal A, the badges, the cues;
    - a stamp (Stamp): the Xbox-style HUD's spare label drawn several times a frame;
    - the swoop race's prompt (Swoop), on a 3D model, sized from the screen's height;
    - the background thread (QueuePanel, QueueControl, Collect): the Controller Layout's large
      pictures drawn before the screen is opened, from a copy of it (layout.cpp, Probe).

  What is the Mac's (KOTOR_Exe 1.4.0), read on 2026-12-08:
    - a control's extent at +0x08 (+0x04), a panel's too (StartLoadFromLayout, 0x10049DFE4,
      CSWGuiExtent::Load on +8); the panel's own border the pointer at +0x70 (+0x5C), its
      parameters 0x18 in; a panel's controls at +0x30, count +0x38; the manager's panels at
      +0xD8, count +0xE0 (prompts.cpp);
    - the fill's name at +0x3D of a border's parameters (+0x40; SetFillImage 0x1004A17C2 compares
      and copies it there and loads the image at once, which is why a drawing is listed before
      its name is set);
    - the parameters: a label's at +0xA0 (+0x70), a button's, toggle's and activated button's at
      +0xC0 and +0x148 (+0x80, +0xF4), a progress bar's at +0xB0 and +0x138 (+0x7C, +0xF0);
    - the vtables: label 0x1005B3C50, button 0x1005B47B8, toggle 0x1005B3DA8 (all in the
      handoff's table), CSWGuiActivatedButton 0x1005A54F0 (its constructor 0x10021CE50 stores it
      over the button's) and CSWGuiProgressBar 0x1005B4068 (Windows 0x0073E7A0; handoff item 191
      had it "not yet found"): the one data word holding its Draw, 0x1004A6F2C, is 0x1005B40E0,
      0x78 past it, as the label's Draw 0x1004A5604 is at 0x1005B3CC8 = 0x1005B3C50 + 0x78, and
      the target menu's constructor stores 0x1005B4068 at +0x2080, PB_HEALTH (xbox_hud.cpp's
      kMenuHealthBar), and the party members' at their two bars, 0x1A8 apart (0x1A8 bytes, the
      bar's size in xbox_hud.cpp).
*/
#include "pictures.h"

#include "../kmrp-layout/text.h"
#include "engine.h"
#include "pad.h"
#include "prompts.h"
#include "standalone.h"

// The one rule for a glyph's size (handoff item 186) and the key a picture's name is found by:
// Windows' headers, included as they are. K1Rect.h names Windows' calling convention.
#define __thiscall
#include "../../../src/controller-native/K1GlyphSize.h"
#undef __thiscall
#include "../../../src/controller-native/K1PictureKey.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <strings.h>
#include <thread>
#include <unordered_map>
#include <unordered_set>

namespace kmrp {
namespace pictures {
namespace {

using engine::At;
using text::LooksLikePointer;
using text::Readable;

struct Rect { int left, top, width, height; };

const std::size_t kExtent = 0x08, kParamsFill = 0x3d, kParamsCorner = 0x58;
const std::size_t kPanelControls = 0x30, kPanelControlCount = 0x38, kPanelBorder = 0x70, kBorderParams = 0x18;
const std::size_t kManagerPanels = 0xd8, kManagerPanelCount = 0xe0;
const std::uintptr_t kLabelVtable = 0x1005b3c50UL, kButtonVtable = 0x1005b47b8UL, kToggleVtable = 0x1005b3da8UL;
const std::uintptr_t kActivatedVtable = 0x1005a54f0UL, kBarVtable = 0x1005b4068UL;
const std::size_t kLabelParams = 0xa0, kButtonParams = 0xc0, kButtonHilightParams = 0x148;
const std::size_t kBarParams = 0xb0, kBarFillParams = 0x138;
const int kLargest = 4095;
const auto SetFillImage = reinterpret_cast<void (*)(void* params, const void* resref, int force)>(0x1004a17c2UL);
// 0x1004A1518: what CSWGuiBorder::Draw (0x1004A1E40) insets a fill by (prompts.cpp, FillInset).
const auto BorderInset = reinterpret_cast<int (*)(void* params)>(0x1004a1518UL);

std::uint64_t NowMs() {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}

std::uintptr_t VtableOf(const void* object) {
    return Readable(object, sizeof(void*)) ? *static_cast<const std::uintptr_t*>(object) : 0;
}

// ------------------------------------------------------------------------ the outlines

struct GlyphEntry { std::string name; KmrpGlyph glyph; };
struct ScenePart { std::string glyph; int left, top, width, height; };
struct Scene { std::string name; int width, height; bool stretch; int cap; std::vector<ScenePart> parts; };

std::vector<GlyphEntry>* g_glyphs = nullptr;
std::vector<Scene>* g_scenes = nullptr;
std::unordered_map<std::string, const KmrpGlyph*>* g_glyphIndex = nullptr;
std::unordered_map<std::string, const Scene*>* g_sceneIndex = nullptr;   // by K1PictureKey
std::vector<unsigned char>* g_bank = nullptr;
std::once_flag g_bankOnce;

// kmrp-glyphs.bin, read once (FindK1Glyph): the module stops at the first glyph it cannot read,
// and every glyph after it and every scene is lost, as on Windows.
void ReadBank() {
    std::call_once(g_bankOnce, [] {
        g_glyphs = new std::vector<GlyphEntry>;
        g_scenes = new std::vector<Scene>;
        g_glyphIndex = new std::unordered_map<std::string, const KmrpGlyph*>;
        g_sceneIndex = new std::unordered_map<std::string, const Scene*>;
        g_bank = new std::vector<unsigned char>;
        const char* const files = standalone::FilesDirectory();
        if (files) {
            if (FILE* f = std::fopen((std::string(files) + "/kmrp-glyphs.bin").c_str(), "rb")) {
                unsigned char chunk[65536];
                std::size_t got;
                while ((got = std::fread(chunk, 1, sizeof chunk, f)) > 0) g_bank->insert(g_bank->end(), chunk, chunk + got);
                std::fclose(f);
            }
        }
        const std::vector<unsigned char>& d = *g_bank;
        std::size_t pos = 8;
        std::uint32_t count = 0;
        if (d.size() >= 8 && std::memcmp(d.data(), "KGLY", 4) == 0) std::memcpy(&count, d.data() + 4, 4);
        g_glyphs->reserve(count);
        for (std::uint32_t i = 0; i < count && pos + 2 <= d.size(); ++i) {
            std::uint16_t length = 0;
            std::memcpy(&length, d.data() + pos, 2);
            pos += 2;
            if (pos + length > d.size()) break;
            GlyphEntry entry;
            entry.name.assign(reinterpret_cast<const char*>(d.data()) + pos, length);
            pos += length;
            if (!kmrp_glyph_read(d.data(), d.size(), &pos, &entry.glyph)) break;
            g_glyphs->push_back(entry);
        }
        std::uint32_t scenes = 0;
        if (pos + 8 <= d.size() && std::memcmp(d.data() + pos, "SCEN", 4) == 0) {
            std::memcpy(&scenes, d.data() + pos + 4, 4);
            pos += 8;
        }
        const auto text = [&](std::string& out) {
            std::uint16_t length = 0;
            if (pos + 2 > d.size()) return false;
            std::memcpy(&length, d.data() + pos, 2);
            if (pos + 2 + length > d.size()) return false;
            out.assign(reinterpret_cast<const char*>(d.data()) + pos + 2, length);
            pos += 2 + length;
            return true;
        };
        g_scenes->reserve(scenes);
        for (std::uint32_t i = 0; i < scenes; ++i) {
            Scene scene;
            std::uint32_t head[5];
            if (!text(scene.name) || pos + 20 > d.size()) break;
            std::memcpy(head, d.data() + pos, 20);
            pos += 20;
            scene.width = static_cast<int>(head[0]);
            scene.height = static_cast<int>(head[1]);
            scene.stretch = (head[3] & 1) != 0;
            scene.cap = static_cast<int>(head[4] > 4096 ? 4096 : head[4]);
            bool ok = scene.width > 0 && scene.height > 0 && head[2] <= 64;
            for (std::uint32_t k = 0; ok && k < head[2]; ++k) {
                ScenePart part;
                std::int32_t box[4];
                ok = text(part.glyph) && pos + 16 <= d.size();
                if (!ok) break;
                std::memcpy(box, d.data() + pos, 16);
                pos += 16;
                part.left = box[0];
                part.top = box[1];
                part.width = box[2];
                part.height = box[3];
                scene.parts.push_back(part);
            }
            if (!ok) break;
            g_scenes->push_back(scene);
        }
        // The vectors are not grown again, so the pointers stay good.
        for (const GlyphEntry& entry : *g_glyphs) g_glyphIndex->emplace(entry.name, &entry.glyph);
        for (const Scene& scene : *g_scenes)
            if (scene.name.size() <= 16) g_sceneIndex->emplace(K1PictureKey(scene.name.c_str()), &scene);
        Log("pictures: %zu glyph outlines and %zu pictures read for drawing at the shown size (%zu bytes)",
            g_glyphs->size(), g_scenes->size(), d.size());
    });
}

const KmrpGlyph* FindGlyph(const std::string& name) {
    ReadBank();
    const auto found = g_glyphIndex->find(name);
    return found == g_glyphIndex->end() ? nullptr : found->second;
}

const Scene* FindScene(const char* fill) {
    ReadBank();
    const auto found = g_sceneIndex->find(K1PictureKey(fill));
    return found == g_sceneIndex->end() ? nullptr : found->second;
}

// ------------------------------------------------------------------------ drawing and writing

// K1DrawnName: "kmz", not "kmr", for this module gives a "kmr" name the pad's family by its
// fourth letter (cues.cpp, MatchFamily), which would turn a drawing into nothing.
void DrawnName(char kind, const std::string& what, int width, int height, char out[17]) {
    std::uint32_t hash = 2166136261u;
    for (char c : what) hash = (hash ^ static_cast<unsigned char>(c)) * 16777619u;
    std::snprintf(out, 17, "kmz%c%06x%03x%03x", kind, hash & 0xFFFFFFu, static_cast<unsigned>(width) & 0xFFFu,
                  static_cast<unsigned>(height) & 0xFFFu);
    out[16] = '\0';
}

// The game thread's alone: what was written and listed this session, and what could not be (each
// drawn again at full cost every frame it was wanted, on a full disk; audit THR-2).
std::unordered_set<std::string>* g_drawn = nullptr;
std::unordered_set<std::string>* g_failed = nullptr;
std::unordered_set<std::string>& DrawnSet() { if (!g_drawn) g_drawn = new std::unordered_set<std::string>; return *g_drawn; }
std::unordered_set<std::string>& FailedSet() { if (!g_failed) g_failed = new std::unordered_set<std::string>; return *g_failed; }
bool AlreadyDrawn(const char* name) { return DrawnSet().count(name) != 0; }
bool Failed(const char* name) { return FailedSet().count(name) != 0; }

// What each drawing stands for (KmrpLogicalFillK1), by K1PictureKey. Nodes stay put.
std::unordered_map<std::string, std::string>* g_logical = nullptr;
std::unordered_map<std::string, std::string>& LogicalMap() {
    if (!g_logical) g_logical = new std::unordered_map<std::string, std::string>;
    return *g_logical;
}

// A batch (Begin, End): the listing it owes, and the fills that wait on it.
int g_batch = 0;
bool g_listingDue = false;
struct Waiting { char* params; char drawn[17]; };
std::vector<Waiting>* g_waiting = nullptr;
std::vector<Waiting>& WaitingFills() { if (!g_waiting) g_waiting = new std::vector<Waiting>; return *g_waiting; }

unsigned g_drawsThisFrame = 0, g_quietFrames = 0;
unsigned long g_pictures = 0, g_glyphsDrawn = 0, g_listings = 0, g_background = 0, g_setByName = 0, g_swept = 0;

// `sheet` (width x height, RGBA, top row first) as <name>.tga and its TXI in this run's folder
// (K1WriteTextureFiles). Files only: the background thread's too, under the lock.
std::mutex g_filesLock;
bool WriteFiles(const char* name, const std::vector<std::uint8_t>& sheet, int width, int height) {
    const char* const folder = standalone::RunDirectory();
    if (!folder || width <= 0 || height <= 0 || sheet.size() != static_cast<std::size_t>(width) * height * 4) return false;
    std::lock_guard<std::mutex> lock(g_filesLock);
    std::vector<std::uint8_t> tga(18 + sheet.size() + 26, 0);
    tga[2] = 2;
    tga[12] = static_cast<std::uint8_t>(width);
    tga[13] = static_cast<std::uint8_t>(width >> 8);
    tga[14] = static_cast<std::uint8_t>(height);
    tga[15] = static_cast<std::uint8_t>(height >> 8);
    tga[16] = 32;
    tga[17] = 0x08;                        // bottom row first, as the game's own
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const std::uint8_t* s = &sheet[(static_cast<std::size_t>(height - 1 - y) * width + x) * 4];
            std::uint8_t* d = &tga[18 + (static_cast<std::size_t>(y) * width + x) * 4];
            d[0] = s[2];
            d[1] = s[1];
            d[2] = s[0];
            d[3] = s[3];
        }
    }
    std::memcpy(&tga[18 + sheet.size() + 8], "TRUEVISION-XFILE.", 17);
    const std::string base = std::string(folder) + "/" + name;
    // Written beside and renamed, so the engine never lists half a file.
    const auto put = [](const std::string& path, const void* bytes, std::size_t size) {
        const std::string work = path + ".part";
        FILE* f = std::fopen(work.c_str(), "wb");
        if (!f) return false;
        bool ok = std::fwrite(bytes, 1, size, f) == size;
        ok = std::fclose(f) == 0 && ok;
        if (ok && std::rename(work.c_str(), path.c_str()) == 0) return true;
        std::remove(work.c_str());
        return false;
    };
    // No mipmaps (shown at its own size, the smaller levels are never right) and no repeat past
    // the edges (the HUD's frames meet without a seam).
    static const char kTxi[] = "mipmap 0\r\nclamp 3\r\n";
    return put(base + ".txi", kTxi, sizeof kTxi - 1) && put(base + ".tga", tga.data(), tga.size());
}

bool ListNow() {
    ++g_listings;
    return standalone::ListAgain();
}

// Written and known to the engine: at once, or at the batch's end.
bool WriteDrawn(const char* name, const std::vector<std::uint8_t>& sheet, int width, int height) {
    if (!WriteFiles(name, sheet, width, height) || (!g_batch && !ListNow())) {
        FailedSet().insert(name);
        return false;
    }
    if (g_batch) g_listingDue = true;
    DrawnSet().insert(name);
    return true;
}

// K1ComposeScene: each glyph in its box scaled to dw x dh, keeping its own proportions unless the
// scene fills, laid over what is drawn already. `alone` for the background thread.
bool Compose(const Scene& scene, int dw, int dh, std::vector<std::uint8_t>& sheet, bool alone) {
    sheet.assign(static_cast<std::size_t>(dw) * dh * 4, 0);
    for (const ScenePart& part : scene.parts) {
        const auto found = g_glyphIndex->find(part.glyph);
        if (found == g_glyphIndex->end()) return false;
        const KmrpGlyph* const glyph = found->second;
        if (!glyph->width || !glyph->height) return false;
        const double boxLeft = static_cast<double>(part.left) * dw / scene.width;
        const double boxTop = static_cast<double>(part.top) * dh / scene.height;
        const double boxWidth = static_cast<double>(part.width) * dw / scene.width;
        const double boxHeight = static_cast<double>(part.height) * dh / scene.height;
        double gw = boxWidth, gh = scene.stretch ? boxHeight : gw * glyph->height / glyph->width;
        if (gh > boxHeight) {
            gh = boxHeight;
            gw = gh * glyph->width / glyph->height;
        }
        const int pw = std::max(1, static_cast<int>(std::lround(gw)));
        const int ph = std::max(1, static_cast<int>(std::lround(gh)));
        const int px = static_cast<int>(std::lround(boxLeft + (boxWidth - pw) / 2.0));
        const int py = static_cast<int>(std::lround(boxTop + (boxHeight - ph) / 2.0));
        std::vector<std::uint8_t> piece(static_cast<std::size_t>(pw) * ph * 4, 0);
        (alone ? kmrp_glyph_draw_alone : kmrp_glyph_draw)(glyph, piece.data(), pw, ph, 0, 0, pw, ph, nullptr);
        for (int y = 0; y < ph; ++y) {
            if (py + y < 0 || py + y >= dh) continue;
            for (int x = 0; x < pw; ++x) {
                if (px + x < 0 || px + x >= dw) continue;
                const std::uint8_t* s = &piece[(static_cast<std::size_t>(y) * pw + x) * 4];
                std::uint8_t* d = &sheet[(static_cast<std::size_t>(py + y) * dw + px + x) * 4];
                const unsigned sa = s[3], da = d[3];
                const unsigned out255 = sa * 255 + da * (255 - sa);      // alpha x 255
                if (out255 == 0) continue;
                for (int c = 0; c < 3; ++c)
                    d[c] = static_cast<std::uint8_t>((s[c] * sa * 255 + d[c] * da * (255 - sa) + out255 / 2) / out255);
                d[3] = static_cast<std::uint8_t>((out255 + 127) / 255);
            }
        }
    }
    return true;
}

// ------------------------------------------------------------------------ the background thread

// The Controller Layout's pictures (K1BackgroundWorker): one thread draws each queued picture
// and writes its files; it calls nothing of the engine's and shares no drawing state with the
// game thread (kmrp_glyph_draw_alone). The game thread lists what is finished (Collect).
struct Job { const Scene* scene; int width, height; char name[17]; };
struct Done { std::string name, scene; int width, height; unsigned long ms; bool ok; };
std::mutex g_jobsLock;
std::condition_variable g_wake;
std::vector<Job>* g_jobs = nullptr;      // the family in use
std::vector<Job>* g_later = nullptr;     // the other families, after
std::vector<std::string>* g_claimed = nullptr;
std::string* g_drawing = nullptr;
std::vector<Done>* g_done = nullptr;
bool g_running = false;

void MakeQueues() {
    if (g_jobs) return;
    g_jobs = new std::vector<Job>;
    g_later = new std::vector<Job>;
    g_claimed = new std::vector<std::string>;
    g_drawing = new std::string;
    g_done = new std::vector<Done>;
}

bool Claimed(const char* name) {
    for (const std::string& c : *g_claimed)
        if (c == name) return true;
    return false;
}

void Worker() {
    for (;;) {
        Job job;
        {
            std::unique_lock<std::mutex> lock(g_jobsLock);
            g_wake.wait(lock, [] { return !g_jobs->empty() || !g_later->empty(); });
            std::vector<Job>& from = g_jobs->empty() ? *g_later : *g_jobs;
            job = from.front();
            from.erase(from.begin());
            *g_drawing = job.name;
        }
        const std::uint64_t started = NowMs();
        bool ok = false;
        try {
            std::vector<std::uint8_t> sheet;
            ok = Compose(*job.scene, job.width, job.height, sheet, true) && WriteFiles(job.name, sheet, job.width, job.height);
        } catch (...) {
            ok = false;   // an exception leaving this thread would end the game (audit THR-3)
        }
        {
            std::lock_guard<std::mutex> lock(g_jobsLock);
            g_claimed->erase(std::remove(g_claimed->begin(), g_claimed->end(), std::string(job.name)), g_claimed->end());
            g_drawing->clear();
            g_done->push_back({job.name, job.scene->name, job.width, job.height,
                               static_cast<unsigned long>(NowMs() - started), ok});
        }
        g_wake.notify_all();
    }
}

// K1CollectBackgroundPictures: what is finished, listed at once. With `waitFor`, a picture
// wanted now: still queued, it is taken out and the caller draws it; being drawn, waited for.
void CollectFor(const char* waitFor) {
    if (!g_jobs) return;
    std::vector<Done> done;
    {
        std::unique_lock<std::mutex> lock(g_jobsLock);
        if (waitFor && Claimed(waitFor)) {
            if (*g_drawing == waitFor) {
                g_wake.wait_for(lock, std::chrono::seconds(10), [&] { return !Claimed(waitFor); });
            } else {
                for (std::vector<Job>* queue : {g_jobs, g_later})
                    queue->erase(std::remove_if(queue->begin(), queue->end(),
                                                [&](const Job& j) { return std::strcmp(j.name, waitFor) == 0; }),
                                 queue->end());
                g_claimed->erase(std::remove(g_claimed->begin(), g_claimed->end(), std::string(waitFor)), g_claimed->end());
            }
        }
        done.swap(*g_done);
    }
    if (done.empty()) return;
    const bool listed = ListNow();
    for (const Done& d : done) {
        if (d.ok && listed) {
            DrawnSet().insert(d.name);
            ++g_background;
        }
        Log("pictures: %s drawn at %dx%d as %s in %lu ms in the background%s", d.scene.c_str(), d.width, d.height,
            d.name.c_str(), d.ms, d.ok && listed ? "" : " (FAILED: drawn again when shown)");
    }
}

void QueueScene(const Scene& scene, int width, int height, bool later) {
    Job job{&scene, width, height, {}};
    DrawnName('s', scene.name, width, height, job.name);
    if (AlreadyDrawn(job.name) || Failed(job.name)) return;
    MakeQueues();
    {
        std::lock_guard<std::mutex> lock(g_jobsLock);
        if (Claimed(job.name)) return;
        for (const Done& d : *g_done)
            if (d.ok && d.name == job.name) return;
        g_claimed->push_back(job.name);
        (later ? g_later : g_jobs)->push_back(job);
        if (!g_running) {
            g_running = true;
            std::thread(Worker).detach();
        }
    }
    g_wake.notify_all();
}

// K1SceneTexture: `scene` at width x height, drawn here unless it is drawn (or the thread has it).
bool SceneTexture(const Scene& scene, int width, int height, char out[17]) {
    DrawnName('s', scene.name, width, height, out);
    if (!AlreadyDrawn(out)) CollectFor(out);
    if (AlreadyDrawn(out)) return true;
    if (Failed(out)) return false;
    const std::uint64_t started = NowMs();
    ++g_drawsThisFrame;
    std::vector<std::uint8_t> sheet;
    if (!Compose(scene, width, height, sheet, false) || !WriteDrawn(out, sheet, width, height)) return false;
    ++g_pictures;
    Log("pictures: %s drawn at %dx%d as %s in %llu ms%s", scene.name.c_str(), width, height, out,
        static_cast<unsigned long long>(NowMs() - started), g_batch ? "" : " (with the folder listed anew)");
    return true;
}

// The size a picture is drawn at for an area: the area, or the scene's cap on its longer side.
bool SizeFor(const Scene& scene, int& width, int& height) {
    if (width <= 0 || height <= 0) return false;
    if (scene.cap > 0 && std::max(width, height) > scene.cap) {
        const double k = static_cast<double>(scene.cap) / std::max(width, height);
        width = std::max(1, static_cast<int>(std::lround(width * k)));
        height = std::max(1, static_cast<int>(std::lround(height * k)));
    }
    return width <= kLargest && height <= kLargest;
}

// The control a border's parameters belong to and where in it they are, told by the vtable at
// the start (K1ControlOfParams); null for parameters that are none of these.
void* ControlOfParams(const void* params, std::size_t* offset) {
    struct Kind { std::uintptr_t vtable; std::size_t at; };
    static const Kind kKinds[] = {
        {kLabelVtable, kLabelParams},
        {kButtonVtable, kButtonParams}, {kButtonVtable, kButtonHilightParams},
        {kToggleVtable, kButtonParams}, {kToggleVtable, kButtonHilightParams},
        {kActivatedVtable, kButtonParams}, {kActivatedVtable, kButtonHilightParams},
        {kBarVtable, kBarParams}, {kBarVtable, kBarFillParams},
    };
    const std::uintptr_t at = reinterpret_cast<std::uintptr_t>(params);
    for (const Kind& kind : kKinds) {
        if (at < kind.at) continue;
        const void* const control = reinterpret_cast<const void*>(at - kind.at);
        if (VtableOf(control) == kind.vtable) {
            *offset = kind.at;
            return const_cast<void*>(control);
        }
    }
    return nullptr;
}

// A border's fill, its 16 characters, ended.
void FillOf(const void* params, char fill[17]) {
    std::memcpy(fill, static_cast<const char*>(params) + kParamsFill, 16);
    fill[16] = '\0';
}

void SetNowOrLater(char* params, const char* drawn) {
    if (g_batch && g_listingDue) {
        Waiting w{params, {}};
        std::memcpy(w.drawn, drawn, 17);
        WaitingFills().push_back(w);
        return;
    }
    char resref[32] = {};
    std::memcpy(resref, drawn, 16);
    SetFillImage(params, resref, 1);
}

// K1BorderPicture: parameters that show one of the pictures, the picture drawn for the area they
// fill and set; with `queue`, only queued for the thread, in every family, the one in use first.
void BorderPicture(char* params, int width, int height, bool queue) {
    char fill[17];
    FillOf(params, fill);
    if (fill[0] != 'k' || fill[1] != 'm' || (fill[2] != 'r' && fill[2] != 'z')) return;
    const Scene* const scene = FindScene(Logical(fill));
    if (!scene || !SizeFor(*scene, width, height)) return;
    if (queue) {
        const std::string& name = scene->name;
        static const char kLetters[] = "psnd";
        if (name.size() > 3 && name.compare(0, 3, "kmr") == 0 && std::strchr(kLetters, name[3])) {
            std::string variant = name;
            variant[3] = prompts::FamilyLetter();
            if (const Scene* own = FindScene(variant.c_str())) QueueScene(*own, width, height, false);
            for (const char* letter = kLetters; *letter; ++letter) {
                variant[3] = *letter;
                if (const Scene* other = FindScene(variant.c_str())) QueueScene(*other, width, height, true);
            }
        } else {
            QueueScene(*scene, width, height, false);
        }
        return;
    }
    char drawn[17];
    if (!SceneTexture(*scene, width, height, drawn) || strncasecmp(fill, drawn, 16) == 0) return;
    LogicalMap().insert_or_assign(K1PictureKey(drawn), scene->name);
    ++g_swept;
    SetNowOrLater(params, drawn);
}

// A panel's own border, the root BORDER of its layout file (K1PanelPicture), over its extent.
// The panels and controls come from the engine's own lists (or xbox_hud.cpp's known offsets),
// so they are read as they are, with no probe: a probe is a trap, and this runs for every control
// up, every frame (handoff item 192).
bool PanelPicture(void* panel, bool queue) {
    char* const border = At<char*>(panel, kPanelBorder);
    if (!LooksLikePointer(border)) return false;
    const Rect extent = At<Rect>(panel, kExtent);
    char fill[17];
    FillOf(border + kBorderParams, fill);
    const bool shows = (fill[2] == 'r' || fill[2] == 'z') && FindScene(Logical(fill)) != nullptr;
    BorderPicture(border + kBorderParams, extent.width, extent.height, queue);
    return shows;
}

// A label's border, a button's two, a bar's two (K1ControlPictures).
void ControlPictures(void* control, bool queue) {
    const std::uintptr_t vtable = At<std::uintptr_t>(control, 0);
    std::size_t offsets[2] = {0, 0};
    if (vtable == kLabelVtable) {
        offsets[0] = kLabelParams;
    } else if (vtable == kButtonVtable || vtable == kToggleVtable || vtable == kActivatedVtable) {
        offsets[0] = kButtonParams;
        offsets[1] = kButtonHilightParams;
    } else if (vtable == kBarVtable) {
        offsets[0] = kBarParams;
        offsets[1] = kBarFillParams;
    } else {
        return;
    }
    const Rect at = At<Rect>(control, kExtent);
    for (const std::size_t offset : offsets) {
        if (!offset) continue;
        // Only a border that shows one of the pictures costs more than this look at its name:
        // FillInset probes the memory it reads.
        char fill[17];
        FillOf(static_cast<char*>(control) + offset, fill);
        if (fill[0] != 'k' || fill[1] != 'm' || (fill[2] != 'r' && fill[2] != 'z') || !FindScene(Logical(fill))) continue;
        const int inset = FillInset(control, offset);
        BorderPicture(static_cast<char*>(control) + offset, at.width - 2 * inset, at.height - 2 * inset, queue);
    }
}

// The glyph a picture shows and its full name: a glyph's own name in the family in use, or a
// picture of one glyph (a scene of one part), whose glyph it is (K1GlyphOfPicture).
const KmrpGlyph* GlyphOfPicture(const char* picture, std::string& name) {
    if (!picture || !picture[0]) return nullptr;
    char want[17] = {};
    std::strncpy(want, picture, 16);
    if (const Scene* const scene = FindScene(want)) {
        if (scene->parts.size() != 1) return nullptr;
        name = scene->parts[0].glyph;
        return FindGlyph(name);
    }
    name = std::string(1, prompts::FamilyLetter()) + "/" + picture;
    return FindGlyph(name);
}

}  // namespace

// ------------------------------------------------------------------------ interface

void Begin() { ++g_batch; }

void End() {
    if (g_batch <= 0 || --g_batch > 0) return;
    std::vector<Waiting>& waiting = WaitingFills();
    if (g_listingDue) {
        g_listingDue = false;
        if (!ListNow()) {
            // The engine would find none of them: not set, and not drawn again this session.
            for (const Waiting& w : waiting) {
                DrawnSet().erase(w.drawn);
                FailedSet().insert(w.drawn);
            }
            waiting.clear();
            return;
        }
    }
    for (const Waiting& w : waiting) {
        char resref[32] = {};
        std::memcpy(resref, w.drawn, 16);
        SetFillImage(w.params, resref, 1);
    }
    waiting.clear();
}

const char* Logical(const char* fill) {
    if (!fill || fill[0] != 'k' || fill[1] != 'm' || fill[2] != 'z' || !g_logical) return fill;
    const auto found = g_logical->find(K1PictureKey(fill));
    return found == g_logical->end() ? fill : found->second.c_str();
}

const char* Drawn(const void* params, const char* name, char out[17]) {
    char want[17] = {};
    std::strncpy(want, name, 16);
    const Scene* const scene = FindScene(want);
    std::size_t offset = 0;
    void* const control = scene ? ControlOfParams(params, &offset) : nullptr;
    if (!control) return name;
    const Rect at = At<Rect>(control, kExtent);
    const int inset = FillInset(control, offset);
    int width = at.width - 2 * inset, height = at.height - 2 * inset;
    if (!SizeFor(*scene, width, height) || !SceneTexture(*scene, width, height, out)) return name;
    LogicalMap().insert_or_assign(K1PictureKey(out), scene->name);
    ++g_setByName;
    return out;
}

void Set(void* params, const char* name) {
    if (!params || !name) return;
    char want[17] = {};
    std::strncpy(want, name, 16);
    char fill[17];
    FillOf(params, fill);
    const char* const logical = Logical(fill);
    if (strncasecmp(logical, want, 16) == 0) {
        // Shows that picture already; the sweep draws it again where its border has changed size.
        return;
    }
    char drawn[17] = {};
    const char* const use = Drawn(params, want, drawn);
    SetNowOrLater(static_cast<char*>(params), use);
}

void SetDrawn(void* params, const char* drawn) {
    if (!params || !drawn) return;
    char fill[17];
    FillOf(params, fill);
    if (strncasecmp(fill, drawn, 16) == 0) return;
    SetNowOrLater(static_cast<char*>(params), drawn);
}

void Stamp(void* control, std::size_t paramsOffset, const char* name) {
    char* const params = static_cast<char*>(control) + paramsOffset;
    char want[17] = {};
    std::strncpy(want, name, 16);
    const char* use = want;
    char drawn[17];
    if (const Scene* const scene = FindScene(want)) {
        const Rect at = At<Rect>(control, kExtent);
        const int inset = FillInset(control, paramsOffset);
        int width = at.width - 2 * inset, height = at.height - 2 * inset;
        if (SizeFor(*scene, width, height) && SceneTexture(*scene, width, height, drawn)) {
            // Drawn now, between two draws: listed now, batch or not.
            if (g_listingDue) {
                g_listingDue = false;
                ListNow();
            }
            use = drawn;
        }
    }
    char fill[17];
    FillOf(params, fill);
    if (strncasecmp(fill, use, 16) == 0) return;
    char resref[32] = {};
    std::memcpy(resref, use, 16);
    SetFillImage(params, resref, 1);
}

void Sweep(void* manager) {
    // The frames in a row in which nothing was drawn here (KmrpPicturesSettledK1).
    g_quietFrames = g_drawsThisFrame ? 0 : g_quietFrames + 1;
    g_drawsThisFrame = 0;
    CollectFor(nullptr);
    if (!LooksLikePointer(manager)) return;
    void** const panels = At<void**>(manager, kManagerPanels);
    const int panelCount = At<int>(manager, kManagerPanelCount);
    if (!LooksLikePointer(panels) || panelCount <= 0 || panelCount > 64) return;
    Begin();
    for (int p = 0; p < panelCount; ++p) {
        void* const panel = panels[p];
        if (!LooksLikePointer(panel)) continue;
        PanelPicture(panel, false);
        void** const controls = At<void**>(panel, kPanelControls);
        const int count = At<int>(panel, kPanelControlCount);
        if (!LooksLikePointer(controls) || count <= 0 || count > 4096) continue;
        for (int i = 0; i < count; ++i)
            if (LooksLikePointer(controls[i])) ControlPictures(controls[i], false);
    }
    End();
}

void Control(void* control) {
    if (LooksLikePointer(control)) ControlPictures(control, false);
}

bool Swoop(const char* name, int screenHeight, char out[17]) {
    const Scene* const scene = FindScene(name);
    if (!scene || screenHeight <= 0) return false;
    const int side = std::min(1024, std::max(128, static_cast<int>(std::lround(128.0 * screenHeight / 480.0))));
    if (!SceneTexture(*scene, side, side, out)) return false;
    if (g_listingDue) {
        g_listingDue = false;
        ListNow();
    }
    return true;
}

const KmrpGlyph* Glyph(const char* name) { return name ? FindGlyph(name) : nullptr; }

bool GlyphTexture(const char* name, const KmrpGlyph& glyph, int width, int height, char out[17]) {
    DrawnName('g', name, width, height, out);
    if (AlreadyDrawn(out)) return true;
    if (Failed(out) || width <= 0 || height <= 0 || width > 2048 || height > 2048) return false;
    const std::uint64_t started = NowMs();
    ++g_drawsThisFrame;
    std::vector<std::uint8_t> sheet(static_cast<std::size_t>(width) * height * 4, 0);
    kmrp_glyph_draw(&glyph, sheet.data(), width, height, 0, 0, width, height, nullptr);
    if (!WriteDrawn(out, sheet, width, height)) return false;
    ++g_glyphsDrawn;
    Log("pictures: %s drawn at %dx%d as %s in %llu ms%s", name, width, height, out,
        static_cast<unsigned long long>(NowMs() - started), g_batch ? "" : " (with the folder listed anew)");
    return true;
}

int GlyphFit(const char* picture, const int* element, int maxWidth, int tenths, int* rect, char* out) {
    if (!element || !rect || !out || element[3] <= 0) return 0;
    std::string name;
    const KmrpGlyph* const glyph = GlyphOfPicture(picture, name);
    if (!glyph || glyph->width == 0 || glyph->height == 0) return 0;
    const KmrpRect box = KmrpGlyphSize::Fit(element[0], element[1], element[3], glyph->width, glyph->height, maxWidth, tenths);
    char drawn[17] = {};
    if (box.width <= 0 || box.height <= 0 || !GlyphTexture(name.c_str(), *glyph, box.width, box.height, drawn)) return 0;
    rect[0] = box.left;
    rect[1] = box.top;
    rect[2] = box.width;
    rect[3] = box.height;
    std::memcpy(out, drawn, 17);
    return 1;
}

int GlyphPicture(const char* glyphName, int* rect, char* out) {
    if (!glyphName || !rect || !out || rect[3] <= 0) return 0;
    const std::string name = std::string(1, prompts::FamilyLetter()) + "/" + glyphName;
    const KmrpGlyph* const glyph = FindGlyph(name);
    if (!glyph || glyph->width == 0 || glyph->height == 0) return 0;
    const int dh = rect[3];
    const int dw = static_cast<int>(std::lround(static_cast<double>(dh) * glyph->width / glyph->height));
    char drawn[17] = {};
    if (dw < 1 || !GlyphTexture(name.c_str(), *glyph, dw, dh, drawn)) return 0;
    rect[0] = rect[0] + rect[2] / 2 - dw / 2;
    rect[1] = rect[1] + rect[3] / 2 - dh / 2;
    rect[2] = dw;
    rect[3] = dh;
    std::memcpy(out, drawn, 17);
    return 1;
}

bool Write(const char* name, const std::vector<std::uint8_t>& sheet, int width, int height) {
    if (AlreadyDrawn(name)) return true;
    if (!WriteFiles(name, sheet, width, height) || !ListNow()) return false;
    DrawnSet().insert(name);
    return true;
}

// With DIMENSION 0 the border is inset by its corner image's own size (handoff item 174): the
// size is 0x1004A1518's answer, which for DIMENSION 0 is the corner image's height (its vtable
// +0x20) when the border also has an edge image, and 0 without one, when CSWGuiBorder::Draw
// (0x1004A1E40) takes the corner's width (+0x28) across and its height down; the callers inset
// all four sides by one number, so the width stands for both (Windows' K1ButtonFillInset). No
// corner image, no inset. prompts.cpp's FillInset, W1's reading of 2026-12-08.
int FillInset(void* control, std::size_t paramsOffset) {
    char* const params = static_cast<char*>(control) + paramsOffset;
    if (!Readable(params, kParamsCorner + sizeof(void*))) return 0;
    void* const corner = At<void*>(params, kParamsCorner);
    if (!LooksLikePointer(corner)) return 0;
    const int size = BorderInset(params);
    if (size != 0) return size > 0 && size < 4096 ? size : 0;
    const std::uintptr_t vtable = VtableOf(corner);
    if (!LooksLikePointer(reinterpret_cast<void*>(vtable))) return 0;
    const int width = reinterpret_cast<int (*)(void*)>(*reinterpret_cast<std::uintptr_t*>(vtable + 0x28))(corner);
    return width > 0 && width < 4096 ? width : 0;
}

bool QueuePanel(void* panel) { return PanelPicture(panel, true); }
void QueueControl(void* control) { if (LooksLikePointer(control)) ControlPictures(control, true); }
void Collect() { CollectFor(nullptr); }
bool Settled() { return g_quietFrames >= 1; }

void Status() {
    Log("pictures: %lu drawn here, %lu glyphs, %lu in the background, %lu set by name, %lu fills swept, %lu listings, "
        "%zu failed",
        g_pictures, g_glyphsDrawn, g_background, g_setByName, g_swept, g_listings, g_failed ? g_failed->size() : 0);
}

}  // namespace pictures
}  // namespace kmrp

// For KMRP's own option pages (kmrp-assets/options_pad.h), which find these by name through this
// module's handle, as Windows' K1OptionsPad.h finds them with GetProcAddress.

// A picture of this patch's on a border as its drawing for the border's size (KmrpSetPictureK1),
// and several between KmrpPictureBatchK1(1) and (0), listed once.
extern "C" __attribute__((visibility("default"))) void KmrpSetPictureK1(void* params, const char* name) {
    kmrp::pictures::Set(params, name);
}
extern "C" __attribute__((visibility("default"))) void KmrpPictureBatchK1(int begin) {
    if (begin) kmrp::pictures::Begin();
    else kmrp::pictures::End();
}

// A glyph sized by the one rule (80% of `element`'s height) and drawn at that size
// (KmrpGlyphFitK1; handoff item 186).
extern "C" __attribute__((visibility("default"))) int KmrpGlyphFitK1(const char* picture, const int* element, int maxWidth,
                                                                     int* rect, char* out) {
    return kmrp::pictures::GlyphFit(picture, element, maxWidth, KmrpGlyphSize::kTenths, rect, out);
}
