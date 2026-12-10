/*
  KMRP for macOS: the eighteen fonts at the text sizes in use, finished before anything measures
  them (handoff items 55, 56, 64 and 129). The port of the fonts in Windows'
  src/controller-native/K1RuntimeAssets.cpp, whose rules these are; docs/hd-original-font.md and
  docs/ingame-text-options.md describe them.

  Each style's atlases are one set of files in the bank, under private names, in the group
  make_kmrp_assets.py calls FONTS: kmrfogNN the game's own atlases (Original Font) and kmrfhoNN HD
  Font, baked at 6x, with HD Font's TXI for five more code pages, kmrf50NN to kmrf57NN (the same
  atlas; handoff item 155). Every style's size is reckoned from kFontSizeReference (item 150; until
  2026-12-08 from kmrfhdNN.txi in the same group, the retired font's metrics, item 129). A font
  is the style's TXI for the game's code page set to the size and its atlas made again at it,
  every cell by itself on whole pixels, each new texel the area average of the old ones it covers,
  so it is drawn one texel to one pixel (src/controller-native/K1AtlasAtSize.h, item 187; until
  2026-12-08 HD Font's whole atlas was scaled, FitAtlas, and Original Font's not at all). Made the
  first time a size is used, in the cache's fonts folder (CachedFont), and
  linked into the view of the set the game is shown, in place of the set's own files of those
  names. The view is searched before the override, so the style chosen shows whatever the override
  holds (handoff item 143, Windows 2026-11-08): Modded Font (FontStyle 3, offered only while the
  override has a font) shows the override's fonts, fitted to their size when larger
  (OverrideFontFitted), and Original Font and HD Font show KMRP's own for every name. Until then a
  font the override had was the game's to read from there whatever the choice, drawn at the size
  KMRP's own would have. Where the override has a name as a .tpc, which the game prefers to a .tga
  wherever each is, KMRP's font is linked as a .tpc too (src/controller-native/K1FontTpc.h, item
  189; until then the override's picture won and KMRP's .txi the letter places: garbage).

  The game's code page is read once from its dialog.tlk (src/controller-native/K1CodePage.h, item
  155). Where KMRP has no font of the style for it (Original Font outside Windows-1252, any style
  in a two-byte code page or one no code page reads surely) the style's names are left out of a
  fresh view, and the game shows its own fonts, the translation's.

  The sizes are finished at the texture loader's end, before any caller can measure (item 55). The
  TXI load (0x1001f866a, Windows 0x00422AF0) has one common return, and every load passes there:
  the font's creation, ReloadFontMetrics at a change of size and Reload here. The widescreen patch
  has the instruction after it (0x1001f8883, its own font scaling, off in the .gui mode); this hook
  is the two before, whose bytes have no relative operand. Until this hook, ScaleOverrideFonts
  walked the texture list at GUI frames and panel starts, so the first line laid out with a new
  font was measured small (issue 63).

  A text size is a change of metrics alone, at once and without making anything; the atlases are
  fitted to it by Apply at Save, and by a change of style. Without the bank's font group (a bank
  built without it) everything here that makes fonts does nothing, the set's fonts stay and the
  sizes still follow the sliders by their metrics.

  CAurFontInfo: fontheight +0x04, baselineheight +0x08, texturewidth +0x0C, spacingR +0x10,
  spacingB +0x14, the upper-left corners {data, count, capacity} +0x18 (count +0x20), the
  lower-right +0x28; 0x38 bytes, no vtable (Windows 0x30, count +0x1C). The texture: font
  information +0x48, name +0xBC, TXI-loaded flag +0x10A (Windows +0x38, +0x98, +0xE6).
*/
#include "fonts.h"

#include "assets.h"
#include "../kmrp-layout/text_fit.h"
#include "../kmrp-layout/text_settings.h"
#include "../../../src/controller-native/K1AtlasAtSize.h"
#include "../../../src/controller-native/K1CodePage.h"
#include "../../../src/controller-native/K1FontTpc.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <iomanip>
#include <map>
#include <new>
#include <sstream>
#include <string>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

// The TXI load's hook (below): ReloadInfo rescales a font through it.
extern "C" __attribute__((visibility("default"))) void KmrpFontMetricsLoaded(void* object);

namespace kmrp {

namespace assets {
// The bank's copy of a font source, by its private name (assets.cpp). Weak, so a build without it
// links, and a font style then cannot be made; assets.cpp's own takes its place.
__attribute__((weak)) bool FontSource(const std::string&, std::vector<unsigned char>&) { return false; }
__attribute__((weak)) bool HasFontSources() { return false; }
}

namespace fonts {
namespace {

using namespace KmrpTextOptions;

const char* const kNames[18] = {
    "dialogfont10x10", "dialogfont10x10a", "dialogfont10x10b", "dialogfont12x16", "dialogfont16x16", "dialogfont16x16a",
    "dialogfont16x16b", "dialogfont32x32", "fnt_console", "fnt_credits", "fnt_creditsa", "fnt_creditsb", "fnt_d10x10b",
    "fnt_d16x16", "fnt_d16x16a", "fnt_d16x16b", "fnt_dialog16x16", "fnt_galahad14"};

// The size the HD atlas is baked at, and the one the text sizes are reckoned from.
const float kHdBakeScale = 6.0f, kSizeReferenceScale = 3.0f;

// Each font's reference height, in kNames' order: the number every style's size is reckoned from.
// Windows' kFontSizeReference (K1RuntimeAssets.cpp) and tools/hd_font_sizes.py FONT_SIZE_REFERENCE,
// the same numbers. Until 2026-12-08 the bank carried them as kmrfhdNN.txi, the retired HD font's
// TXI files (assets/hd-fonts, deleted on Windows on 2026-12-06, handoff item 150), and FontHeightOf
// read their `fontheight` as a double cast to float, as static_cast<float> does here: no size moved.
constexpr double kFontSizeReference[18] = {
    0.6, 0.6, 0.96, 0.72, 0.96, 0.6, 0.96, 1.92, 0.96,
    1.14, 0.84, 1.14, 0.96, 0.96, 0.84, 0.96, 0.84, 1.02,
};
static_assert(sizeof(kFontSizeReference) / sizeof(kFontSizeReference[0]) == sizeof(kNames) / sizeof(kNames[0]),
              "one size reference per font");

struct State {
    std::map<std::string, float> heights;   // by lower-case name: its height at the default text size
    std::map<std::string, float> first;     // as first parsed, for a font with no noted height
    std::map<std::string, bool> theirs;     // the override's font names, lower case
    bool listed = false;
    // The names the newest view holds. The game lists a folder once, when it is given one, so a
    // view's names are fixed then: a name taken out would be a file the game still lists and
    // cannot open, one put in would not be seen. Set as a view is prepared, before that.
    bool inView[18] = {};
    // The names the override has as a .tpc, as listed at the start: KMRP's font of the name is
    // linked as a .tpc too (item 189; Windows' overrideTpcAtStart).
    bool tpcAtStart[18] = {};
    std::string root;   // the cache's folder for this build
    int height = 720;
};
State& TheState() {
    static State* state = new State;
    return *state;
}

std::string Lower(std::string text) {
    for (char& c : text) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    return text;
}
int IndexOf(const std::string& lower) {
    for (int i = 0; i < 18; ++i)
        if (lower == kNames[i]) return i;
    return -1;
}

void ListOverride() {
    State& state = TheState();
    if (state.listed) return;
    state.listed = true;
    const std::string folder = assets::OverrideDirectory();
    DIR* dir = folder.empty() ? nullptr : opendir(folder.c_str());
    if (!dir) return;
    while (dirent* entry = readdir(dir)) {
        const std::string name = Lower(entry->d_name);
        const std::size_t dot = name.rfind('.');
        if (dot == std::string::npos) continue;
        const std::string kind = name.substr(dot);
        if (kind == ".tga" || kind == ".tpc" || kind == ".txi") state.theirs[name.substr(0, dot)] = true;
        const int font = kind == ".tpc" ? IndexOf(name.substr(0, dot)) : -1;
        if (font >= 0) state.tpcAtStart[font] = true;
    }
    closedir(dir);
}
bool OverrideFont(const char* name) {
    ListOverride();
    return TheState().theirs.count(name) != 0;
}

bool Exists(const std::string& path) {
    struct stat info;
    return lstat(path.c_str(), &info) == 0;
}

// The path a font name has in the game's override, without extension, or empty.
std::string OverrideFontBase(const char* name) {
    const std::string folder = assets::OverrideDirectory();
    return folder.empty() ? folder : folder + "/" + name;
}
// The override's font of a name as a .tga with its .txi and no .tpc: one KMRP can show itself, as
// it is or fitted (the game prefers a .tpc wherever it is, so one with a .tpc is left to the
// override).
bool OverridePair(unsigned i) {
    const std::string base = OverrideFontBase(kNames[i]);
    return !base.empty() && Exists(base + ".tga") && Exists(base + ".txi") && !Exists(base + ".tpc");
}

// FNV-1a over 32-bit parts, a byte at a time, as Windows' over its DWORDs.
void Mix(std::uint64_t& id, std::uint32_t part) {
    for (int shift = 0; shift < 32; shift += 8) { id ^= (part >> shift) & 0xFF; id *= 1099511628211ull; }
}
void MixFile(std::uint64_t& id, const struct stat& info) {
    const auto size = static_cast<std::uint64_t>(info.st_size);
    const auto seconds = static_cast<std::uint64_t>(info.st_mtimespec.tv_sec);
    Mix(id, static_cast<std::uint32_t>(size >> 32));
    Mix(id, static_cast<std::uint32_t>(size));
    Mix(id, static_cast<std::uint32_t>(seconds >> 32));
    Mix(id, static_cast<std::uint32_t>(seconds));
    Mix(id, static_cast<std::uint32_t>(info.st_mtimespec.tv_nsec));
}
bool ReadFile(const std::string& path, std::vector<unsigned char>& data) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    data.clear();
    unsigned char buffer[65536];
    std::size_t n;
    while ((n = fread(buffer, 1, sizeof buffer, f)) > 0) data.insert(data.end(), buffer, buffer + n);
    const bool ok = !ferror(f);
    fclose(f);
    return ok;
}
bool WriteNew(const std::string& path, const std::vector<unsigned char>& data) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    const bool ok = fwrite(data.data(), 1, data.size(), f) == data.size();
    return fclose(f) == 0 && ok;
}
bool Link(const std::string& from, const std::string& to) {
    unlink(to.c_str());
    if (link(from.c_str(), to.c_str()) == 0) return true;
    return symlink(from.c_str(), to.c_str()) == 0;
}

// `fontheight` out of a .txi's text, or 0.
float FontHeightOf(const std::vector<unsigned char>& txi) {
    static const char key[] = "fontheight";
    const std::string text(txi.begin(), txi.end());
    for (std::size_t at = text.find(key); at != std::string::npos; at = text.find(key, at + 1)) {
        if (at != 0 && text[at - 1] != '\n' && text[at - 1] != '\r') continue;
        const double value = std::atof(text.c_str() + at + sizeof(key) - 1);
        if (value > 0.0 && value < 100.0) return static_cast<float>(value);
    }
    return 0.0f;
}

// The sources were baked at 3x, as the old per-size baker rounded them: half-even, in integers.
float FontTargetHeight(float sharedHeight, int screenHeight) {
    const std::uint64_t pixels = static_cast<unsigned>(std::lround(sharedHeight * 100.0f));
    // The old builder rounded its scale to six decimals before baking. Keep that detail too
    // (12-point text at 1050 lines otherwise changes by one pixel).
    const std::uint64_t scaledHeight = screenHeight > 720 ? screenHeight : 720;
    const std::uint64_t scaleMicros = (scaledHeight * 1000000 + 360) / 720;
    const std::uint64_t numerator = pixels * scaleMicros;
    const std::uint64_t denominator = 3000000;
    std::uint64_t rounded = numerator / denominator;
    const auto remainder = numerator % denominator;
    if (remainder * 2 > denominator || (remainder * 2 == denominator && (rounded & 1))) ++rounded;
    return static_cast<float>(rounded) / 100.0f;
}

bool FontTxiAtHeight(std::vector<unsigned char>& data, float height) {
    const float own = FontHeightOf(data);
    if (!(own > 0.001f) || !(height > 0.001f)) return false;
    const double factor = static_cast<double>(height) / own;
    std::istringstream input(std::string(data.begin(), data.end()));
    std::ostringstream output;
    std::string line;
    while (std::getline(input, line)) {
        std::istringstream field(line);
        std::string key;
        double value;
        field >> key;
        const bool dimension = key == "fontheight" || key == "baselineheight" || key == "texturewidth" || key == "spacingR" || key == "spacingB";
        if (dimension && field >> value)
            output << key << ' ' << std::fixed << std::setprecision(6) << (key == "fontheight" ? height : value * factor) << '\n';
        else
            output << line << '\n';
    }
    const std::string text = output.str();
    data.assign(text.begin(), text.end());
    return true;
}

bool Source(const char* prefix, unsigned i, const char* extension, std::vector<unsigned char>& data) {
    char name[32];
    std::snprintf(name, sizeof name, "%s%02u%s", prefix, i, extension);
    return assets::FontSource(name, data);
}

// The credits' three fonts (fnt_credits, fnt_creditsa, fnt_creditsb), whose size the game already
// scales with the screen: CSWGuiInGameCredits' constructor (0x1002aad20, Windows 0x0068FA70) gives
// its text the scale of the panel's height / 480 (0x1002aaec7). So their TXI is the game's own at
// every resolution: KMRP's measure at 720 lines, the least FontTargetHeight scales from, where it
// equals the game's (fnt_credits 0.19, fnt_creditsa 0.14, fnt_creditsb 0.19), and the game's scale
// does the rest. Until then they were sized for the screen like every other font, so scaled
// twice: Windows measured its credits' lines twice the unmodded game's share of the screen
// (handoff item 165, issue 103; Windows' CreditsFont, K1RuntimeAssets.cpp).
const int kCreditsFontHeight = 720;
const float kCreditsScaleBase = 480.0f;
bool CreditsFont(unsigned i) { return i >= 9 && i <= 11; }

// A font's height at the text size in use, `target` times `scale`, on a whole pixel as it is drawn
// (K1AtlasAtSize.h, SizedOnWholePixels; issue 141): FontSizes and the metrics hook
// (KmrpFontMetricsLoaded) both, so the hook finds the cached TXI already at it.
float SizedAt(unsigned i, int height, float target, float scale) {
    const float perSized = CreditsFont(i) && height > 0 ? static_cast<float>(height) / kCreditsScaleBase : 1.0f;
    return KmrpAtlasAtSize::SizedOnWholePixels(target, scale, perSized);
}

// The size a font is drawn at on a screen `height` lines high: `target` at the default text size
// (also what an override font of that name is drawn at), `sized` at the text size in use. `drawn`
// is the size its atlas is made at, so one texel is one pixel on screen: `sized`, but for the
// credits' fonts, which the game draws at their TXI's size times height / 480.
// False for a bank with no font group, whose sets keep their own fonts (Prepare).
bool FontSizes(unsigned i, int height, float& target, float& sized, float& drawn) {
    if (i >= 18 || !assets::HasFontSources()) return false;
    const float reference = static_cast<float>(kFontSizeReference[i]) * kSizeReferenceScale / kHdBakeScale;
    const float scale = static_cast<float>(textfit::TextSizeForFont(kNames[i])) / Default;
    target = CreditsFont(i) ? FontTargetHeight(reference, kCreditsFontHeight) : FontTargetHeight(reference, height);
    sized = SizedAt(i, height, target, scale);
    drawn = CreditsFont(i) && height > 0 ? sized * static_cast<float>(height) / kCreditsScaleBase : sized;
    return target > 0.0f;
}
bool FontSizes(unsigned i, int height, float& target, float& sized) {
    float drawn;
    return FontSizes(i, height, target, sized, drawn);
}

// The code page the game's text is in, read from its dialog.tlk once a run (K1CodePage.h; item
// 155, issue 122): 1250, 1251, 1252, 1253, 1254 or 1257, or 0 for a two-byte one or for text no
// code page reads surely (K1CodePage.h, kSureTenths; item 183). No dialog.tlk, or one that cannot
// be read, is Windows-1252, as before. The game's own is <app>/Contents/Assets/dialog.tlk, beside
// the override folder. Windows' GameCodePage (K1RuntimeAssets.cpp).
int GameCodePage() {
    static const int page = [] {
        int found = 1252;
        std::string game = assets::OverrideDirectory();
        const std::size_t slash = game.rfind('/');
        game = slash == std::string::npos ? std::string() : game.substr(0, slash);
        FILE* file = game.empty() ? nullptr : fopen((game + "/dialog.tlk").c_str(), "rb");
        if (file) {
            std::vector<unsigned char> chunk(1u << 20);
            const std::size_t got = fread(chunk.data(), 1, 20, file);
            unsigned textAt = 0;
            const int settled = KmrpCodePage::FromHeader(chunk.data(), got, textAt);
            if (settled >= 0) {
                found = settled;
            } else {
                KmrpCodePage::Reader reader;
                if (fseeko(file, static_cast<off_t>(textAt), SEEK_SET) == 0)
                    for (std::size_t n; (n = fread(chunk.data(), 1, chunk.size(), file)) > 0;) reader.Feed(chunk.data(), n);
                found = reader.Result();
            }
            fclose(file);
        }
        if (found)
            fprintf(stderr, "[KMRP] the game's text is in Windows-%d\n", found);
        else
            fprintf(stderr, "[KMRP] the game's text is in a code page KMRP has no fonts for (a two-byte one, or none it "
                            "reads surely): the game shows its own\n");
        return found;
    }();
    return page;
}

// HD Font's TXI for each code page but Windows-1252: the same atlas, kmrfhoNN.tga, its 256 places
// pointed at that code page's letters (tools/hd_font_sizes.py, CODE_PAGE_PREFIX, which
// testing/regression/Test-MacAssets.py holds this to; Windows' kCodePageFonts).
const struct CodePageFont {
    int page;
    const char* prefix;
} kCodePageFonts[] = {
    {1250, "kmrf50"}, {1251, "kmrf51"}, {1253, "kmrf53"}, {1254, "kmrf54"}, {1257, "kmrf57"},
};

// HD Font's TXI prefix for the game's code page, nullptr for one it has no letters for.
const char* HdTxiPrefix() {
    const int page = GameCodePage();
    if (page == 1252) return "kmrfho";
    for (const auto& font : kCodePageFonts)
        if (font.page == page) return font.prefix;
    return nullptr;
}

// The TXI a style's fonts are read with in this game, nullptr when KMRP has none of that style for
// its code page: the game then shows its own fonts, the translation's. Original Font is the
// English game's fonts redrawn, which hold Windows-1252 alone, so in any other code page the
// game's own fonts are the original ones. Windows' StyleTxiPrefix.
const char* StyleTxiPrefix(int style) {
    if (style != Original) return HdTxiPrefix();
    return GameCodePage() == 1252 ? "kmrfog" : nullptr;
}

// Each under a working name, the atlas first: a TXI is never there without it.
bool WritePair(const std::string& tgaPath, const std::vector<unsigned char>& tga, const std::string& txiPath,
               const std::vector<unsigned char>& txi) {
    const std::string work = ".tmp" + std::to_string(getpid());
    const bool ok = WriteNew(tgaPath + work, tga) && rename((tgaPath + work).c_str(), tgaPath.c_str()) == 0 &&
        WriteNew(txiPath + work, txi) && rename((txiPath + work).c_str(), txiPath.c_str()) == 0;
    unlink((tgaPath + work).c_str());
    unlink((txiPath + work).c_str());
    return ok;
}

// One font of a style at one size, in the cache's fonts folder, made the first time: the style's
// TXI set to the size and its atlas made again at it (K1AtlasAtSize.h). Windows measured 1.0 to
// 1.3 s for all eighteen, on every start and every change of size, before it kept them. The atlas
// is `atlasPrefix`'s and the TXI `txiPrefix`'s, which names the cached pair: HD Font's atlas is one
// for every code page, its TXI one each (item 155). `drawn`: the size the atlas is made at, where
// it differs from `sized` (FontSizes).
bool CachedFont(const char* atlasPrefix, const char* txiPrefix, unsigned i, float sized, float drawn,
                std::string& txiPath, std::string& tgaPath) {
    unsigned bits, drawnBits;
    std::memcpy(&bits, &sized, sizeof bits);
    std::memcpy(&drawnBits, &drawn, sizeof drawnBits);
    char number[40];
    // "w": made on whole pixels (item 187). The cache's folder is named after the asset pack, which
    // a build of the module alone keeps, so a name of the kind made before, fitted whole, would be
    // read back.
    if (drawnBits == bits) std::snprintf(number, sizeof number, "%02u-w%08X", i, bits);
    else std::snprintf(number, sizeof number, "%02u-w%08X-%08X", i, bits, drawnBits);
    const std::string folder = TheState().root + "/fonts";
    mkdir(folder.c_str(), 0755);
    const std::string base = folder + "/" + txiPrefix + number;
    txiPath = base + ".txi";
    tgaPath = base + ".tga";
    if (Exists(txiPath) && Exists(tgaPath)) return true;
    std::vector<unsigned char> txi, tga;
    if (!Source(txiPrefix, i, ".txi", txi) || !Source(atlasPrefix, i, ".tga", tga)) return false;
    const float own = FontHeightOf(txi);
    if (!(own > 0.001f) || !FontTxiAtHeight(txi, sized)) return false;
    // Every cell this code page's TXI uses, made again at the drawn size on whole pixels, in a
    // square a power of two a side: every glyph's width a whole number of pixels, as the engine's
    // line breaker counts it, and its corner a whole texel. `drawn` / `sized` is 1 but for the
    // credits' fonts, which the game scales again itself. Original Font too since item 187: until
    // then only its TXI was scaled, the game's atlas drawn larger or smaller by the card, and its
    // widths were fractions (lines past the reply row at 800x600 on Windows, as HD Font's were).
    int side = 0;
    if (!KmrpAtlasAtSize::Build(txi, tga, drawn / own, sized / drawn, side)) return false;
    return WritePair(tgaPath, tga, txiPath, txi);
}

// A cached font (CachedFont's pair) as a .tpc beside it, made the first time: for a name the
// override has as a .tpc, which would otherwise win the picture from the .tga while the .txi won
// the letter places (K1FontTpc.h, item 189; Windows' CachedFontTpc).
bool CachedFontTpc(const std::string& txiPath, const std::string& tgaPath, std::string& tpcPath) {
    if (tgaPath.size() < 4) return false;
    tpcPath = tgaPath.substr(0, tgaPath.size() - 4) + ".tpc";
    if (Exists(tpcPath)) return true;
    std::vector<unsigned char> tga, txi, tpc;
    if (!ReadFile(tgaPath, tga) || !ReadFile(txiPath, txi) || !KmrpFontTpc::FromTga(tga, txi, tpc)) return false;
    const std::string work = tpcPath + ".tmp" + std::to_string(getpid());
    const bool ok = WriteNew(work, tpc) && rename(work.c_str(), tpcPath.c_str()) == 0;
    unlink(work.c_str());
    return ok;
}

// A font the override has as a .tga with its .txi, made again at the size it is drawn at as KMRP's
// own fonts are (K1AtlasAtSize.h since item 187, the whole atlas scaled before), in the cache's
// fonts folder (handoff item 143). Until then such a font
// only had its metrics scaled, and the game shrank its whole atlas each time it drew: the KMRP
// Font Converter writes six times the original size, 2 to 3 times larger than drawn at 1080 and
// 1440 lines, with no mipmaps. The mod's files are read, never changed: the copy is made from
// them, under a name of their sizes and times. False, and the font shown as it is, for a .tpc,
// no .txi, an atlas that is not uncompressed 32-bit, or one at or below the size.
bool OverrideFontFitted(unsigned i, float sized, std::string& txiPath, std::string& tgaPath) {
    const std::string base = OverrideFontBase(kNames[i]);
    struct stat tgaInfo, txiInfo;
    if (base.empty() || Exists(base + ".tpc") || stat((base + ".tga").c_str(), &tgaInfo) != 0 ||
        stat((base + ".txi").c_str(), &txiInfo) != 0) return false;
    std::uint64_t id = 1469598103934665603ull;   // a changed file is a new name
    MixFile(id, tgaInfo);
    MixFile(id, txiInfo);
    unsigned bits;
    std::memcpy(&bits, &sized, sizeof bits);
    char number[64];
    std::snprintf(number, sizeof number, "-%016llX-%08X", static_cast<unsigned long long>(id), bits);
    const std::string folder = TheState().root + "/fonts";
    mkdir(folder.c_str(), 0755);
    // "ovrw-": made on whole pixels (item 187), as CachedFont's "w".
    const std::string cached = folder + "/ovrw-" + kNames[i] + number;
    txiPath = cached + ".txi";
    tgaPath = cached + ".tga";
    if (Exists(txiPath) && Exists(tgaPath)) return true;
    std::vector<unsigned char> txi, tga;
    if (!ReadFile(base + ".txi", txi)) return false;
    const float own = FontHeightOf(txi);
    if (!(own > 0.001f) || !(sized < own)) return false;   // only ever made smaller
    if (!ReadFile(base + ".tga", tga) || tga.size() < 18 || tga[1] != 0 || tga[2] != 2 || tga[16] != 32) return false;
    const int width = tga[12] | (tga[13] << 8), height = tga[14] | (tga[15] << 8);
    int side = 0;
    if (!FontTxiAtHeight(txi, sized) || !KmrpAtlasAtSize::Build(txi, tga, sized / own, 1.0, side)) return false;
    const bool ok = WritePair(tgaPath, tga, txiPath, txi);
    if (ok)
        std::fprintf(stderr, "[KMRP] the override's font %s made from %dx%d at %dx%d (%.3f) for the size in use\n",
                     kNames[i], width, height, tga[12] | (tga[13] << 8), tga[14] | (tga[15] << 8), sized / own);
    return ok;
}

// A file of the override copied into `to`, never linked: a hard link is the mod's own file.
bool CopyIn(const std::string& from, const std::string& to) {
    std::vector<unsigned char> data;
    unlink(to.c_str());
    return ReadFile(from, data) && WriteNew(to, data);
}

// The style's fonts at the sizes in use, as links in `view`. Every source of KMRP's is checked to
// be there before anything changes. `fresh`: a view the game has not listed yet, whose names are
// chosen here (State::inView); every other only has its names relinked. Modded Font shows a font
// the override has as a .tga and .txi from there, fitted when larger and else as it is; any other
// font of the override's (one with a .tpc, or part of a pair) is left out of the view so the game
// reads it from the override; KMRP's HD Font stands in for the names the override lacks. Original
// Font and HD Font show KMRP's own for every name: as a .tpc where the override has a .tpc of the
// name (item 189), else as a .tga.
//
// The fonts are read with the TXI for the game's code page (StyleTxiPrefix; item 155). Where KMRP
// has no font of the style for it, the style's names are left out of a fresh view as the
// override's are, and the game shows its own fonts, the translation's. A style chosen after the
// view is listed cannot take names out: HD Font stands in for Original Font until the view is
// made again, and one that cannot is left as it was. Windows' ApplyTextPreferences.
bool LinkFonts(const std::string& view, bool fresh) {
    if (view.empty()) return false;
    ListOverride();
    State& state = TheState();
    const int style = textfit::FontStyle();
    const bool modded = style == Modded;
    bool original = style == Original;
    const char* txiPrefix = StyleTxiPrefix(style);
    if (!txiPrefix && !fresh && (txiPrefix = HdTxiPrefix()) != nullptr) original = false;
    const char* const atlasPrefix = original ? "kmrfog" : "kmrfho";
    if (fresh)
        for (unsigned i = 0; i < 18; ++i)
            state.inView[i] = modded && OverrideFont(kNames[i]) ? OverridePair(i) : txiPrefix != nullptr;
    const auto theirs = [&](unsigned i) { return modded && OverrideFont(kNames[i]) && OverridePair(i); };
    for (unsigned i = 0; txiPrefix && i < 18; ++i) {
        if (!state.inView[i] || theirs(i)) continue;
        std::string txi, tga, tpc;
        float target, sized, drawn;
        if (!FontSizes(i, state.height, target, sized, drawn) || !CachedFont(atlasPrefix, txiPrefix, i, sized, drawn, txi, tga) ||
            (state.tpcAtStart[i] && !CachedFontTpc(txi, tga, tpc))) return false;
    }
    for (unsigned i = 0; i < 18; ++i) {
        const std::string name = view + "/" + kNames[i];
        if (!state.inView[i]) {
            if (fresh)
                for (const char* extension : {".tga", ".tpc", ".txi"}) unlink((name + extension).c_str());
            continue;
        }
        float target, sized, drawn;
        std::string txi, tga, tpc;
        if (!FontSizes(i, state.height, target, sized, drawn)) return false;
        if (theirs(i)) {
            if (OverrideFontFitted(i, sized, txi, tga)) {
                if (!Link(tga, name + ".tga") || !Link(txi, name + ".txi")) return false;
                continue;
            }
            const std::string base = OverrideFontBase(kNames[i]);
            if (!CopyIn(base + ".tga", name + ".tga") || !CopyIn(base + ".txi", name + ".txi")) return false;
            continue;
        }
        if (!txiPrefix) continue;   // in view for the override's font, no longer chosen: as it was
        // Where the override has the name as a .tpc, which the game prefers to a .tga wherever each
        // is, KMRP's font is shown as a .tpc too, or the override's atlas would be drawn with KMRP's
        // letter places (item 189).
        if (!CachedFont(atlasPrefix, txiPrefix, i, sized, drawn, txi, tga)) return false;
        if (state.tpcAtStart[i] && !CachedFontTpc(txi, tga, tpc)) return false;
        if (tpc.empty() ? !Link(tga, name + ".tga") : !Link(tpc, name + ".tpc")) return false;
        if (!Link(txi, name + ".txi")) return false;
    }
    return true;
}

}  // namespace

bool IsFont(const char* name) { return name && IndexOf(Lower(name)) >= 0; }

void Prepare(const std::string& whole, const std::string& view, int height) {
    State& state = TheState();
    state.height = height;
    const std::size_t slash = view.rfind('/');
    if (slash != std::string::npos) state.root = view.substr(0, slash);
    state.heights.clear();
    for (unsigned i = 0; i < 18; ++i) {
        float target, sized;
        if (FontSizes(i, height, target, sized)) {
            state.heights[kNames[i]] = target;
        } else {
            // A bank with no font group: the set's own font is the size at 50%.
            std::vector<unsigned char> txi;
            const float own = ReadFile(whole + "/" + kNames[i] + ".txi", txi) ? FontHeightOf(txi) : 0.0f;
            if (own > 0.0f) state.heights[kNames[i]] = own;
        }
    }
    if (!LinkFonts(view, true)) fprintf(stderr, "[KMRP] the fonts of the style in use could not be made: the set's stay\n");
}

bool Apply() {
    const bool linked = LinkFonts(assets::NewestSetDirectory(), false);
    assets::ReleaseUnpacked();   // the blocks read for the sources, up to 48 MB, not kept for the run
    return linked;
}

// The fonts the override has, as listed at the start: 0 when none, else a number of their names,
// sizes and times, so a new set can be told from one already seen (text_settings.cpp: Modded Font
// is chosen by itself only for a new set).
std::uint64_t OverrideFontSet() {
    std::uint64_t id = 1469598103934665603ull;
    bool any = false;
    for (unsigned i = 0; i < 18; ++i) {
        if (!OverrideFont(kNames[i])) continue;
        any = true;
        Mix(id, i);
        const std::string base = OverrideFontBase(kNames[i]);
        for (const char* extension : {".tga", ".tpc", ".txi"}) {
            struct stat info;
            if (base.empty() || stat((base + extension).c_str(), &info) != 0) { Mix(id, 0xFFFFFFFFu); continue; }
            MixFile(id, info);
        }
    }
    return any ? (id ? id : 1) : 0;
}

// A font texture's TXI read again without freeing the glyph data every font still reads (handoff
// item 159, crash audit C-07): Windows' KmrpFontInfo::Reload (src/controller-native/
// K1FontInfoReload.h, which says why at length), step for step, with the Mac's layout. The header
// itself cannot be included as it is: its offsets are constants of the 32-bit game (the object at
// texture+0x38, 0x30 bytes, its glyph count at +0x1C, the flag at +0xE6), and a template argument
// cannot change them; the Mac's, read in KOTOR_Exe:
//
//   texture+0x48  the CAurFontInfo every CAurFont of the name reads (CAurTexture::GetFontInfo,
//                 0x1001f6c7c)
//   0x38 bytes    its size: the load makes one with operator new(0x38) and zeroes seven words
//                 (0x1001f8740 to 0x1001f8767; Windows 0x30)
//   info+0x20     the upper-left corners' count: the load frees an object with none
//                 (0x1001f87ff; Windows +0x1C)
//   0x1001fb244   ~CAurFontInfo, which frees the two corner lists (+0x28, +0x18) with delete[]
//                 (Windows 0x00420610); the load calls it, then operator delete (0x1001f8808,
//                 0x1001f8810, the stub of libc++'s, which ::operator delete here is too)
//   vtable +0x70  IsTxiLoaded (0x1001f6928): the byte at +0x10A (Windows +0xE6), which decides
//                 the load's path (0x1001f869d); +0x150 SetTxiLoaded (0x1001f6950), which the load
//                 calls at its end, also when no .txi was found (0x1001f8828, 0x1001f886d); the
//                 reset (0x1001f7d58) and FreeImage, when it frees a picture (0x1001f8a04), clear it
//
// With the flag clear the load looks the .txi up and parses it into the object in place, frees the
// object with no .txi or no corners and sets +0x48 to 0; with it set it parses the TXI the texture
// kept, without its corner lists (0x1001f86a8 on; the list reader takes its lines from the resource
// stack, Global::Parse_Vector_, 0x1001f8898, as Windows' does). The same paths as Windows', so the
// same answer: a texture with the flag set is only rescaled (KmrpFontMetricsLoaded, the hook at the
// load's common return); one with it clear is given a fresh, zeroed object, whose contents are
// swapped into the fonts' object only when the load left it with corners, and which is then
// destroyed and freed as the load does it. The engine's own load already reallocates the corner
// lists in place, so nothing can hold them across a load; the object itself stays.
// True when the fonts' object now holds the new TXI or was rescaled, false when it was left.
bool ReloadInfo(void* texture) {
    const std::size_t kSlot = 0x48, kSize = 0x38, kGlyphs = 0x20;
    char* const bytes = static_cast<char*>(texture);
    void** const slot = reinterpret_cast<void**>(bytes + kSlot);
    void* const fonts = *slot;
    if (!fonts) return false;
    void** const vtable = *reinterpret_cast<void***>(texture);
    if (reinterpret_cast<bool (*)(void*)>(vtable[0x70 / 8])(texture)) {
        KmrpFontMetricsLoaded(texture);
        return true;
    }
    void* const given = ::operator new(kSize, std::nothrow);
    if (!given) return false;
    std::memset(given, 0, kSize);
    *slot = given;
    reinterpret_cast<void (*)(void*, const char*)>(0x1001f866a)(texture, bytes + 0xbc);
    void* const fresh = *slot;   // given, or null where the load freed it
    *slot = fonts;
    const auto destroy = [](void* info) {
        reinterpret_cast<void (*)(void*)>(0x1001fb244)(info);
        ::operator delete(info);
    };
    if (!fresh) return false;
    if (*reinterpret_cast<const int*>(static_cast<const char*>(fresh) + kGlyphs) <= 0) {
        destroy(fresh);
        return false;
    }
    unsigned char held[kSize];
    std::memcpy(held, fonts, kSize);
    std::memcpy(fonts, fresh, kSize);
    std::memcpy(fresh, held, kSize);
    destroy(fresh);
    return true;
}
// The TXI-loaded flag cleared through the texture's own SetTxiLoaded (vtable +0x150), so the next
// load looks the .txi up (ReloadFontMetrics, item 164).
void ForgetTxi(void* texture) {
    void** const vtable = *reinterpret_cast<void***>(texture);
    reinterpret_cast<void (*)(void*, bool)>(vtable[0x150 / 8])(texture, false);
}

// Reload as Windows' page does it: all styles keep the same native texture and font objects, the
// reset frees image and OpenGL state, not the font information strings hold. The queue is the
// engine's build queue, which also uploads and rebuilds its registry of texture names. The TXI is
// read through ReloadInfo (item 159, C-07; Windows' ReloadFonts, K1TextOptions.cpp, the same since
// 2026-12-06): a reset texture (a change of font) reads its .txi into a fresh object, swapped in
// only when it read glyphs; one not reset (a change of size alone) only has its measures scaled,
// all a load could change there. Until then the load ran in place, and a .txi with fewer corners
// than the last, or none, freed or overran the object every font of the name reads.
//   0x100635b58, 0x100635b60  the textures, how many (Windows 0x7A4798, 0x7A479C)
//   0x1001f7d58  CAurTextureBasic's reset (0x420670)
//   0x1001f866a  the TXI load (texture, name) (0x422AF0), in ReloadInfo
//   0x1001f7d16  append to the build queue at 0x100635b88 (0x46BD10, 0x7A4770)
//   0x1001fa0cc  the queue built (0x4217F0)
void Reload(bool images) {
    void** const textures = *reinterpret_cast<void***>(0x100635b58);
    const int count = *reinterpret_cast<const int*>(0x100635b60);
    if (!textures || count <= 0 || count > 0x100000) return;
    for (int i = 0; i < count; ++i) {
        char* const texture = static_cast<char*>(textures[i]);
        if (!texture || !*reinterpret_cast<void**>(texture + 0x48)) continue;
        char name[17] = {};
        std::memcpy(name, texture + 0xbc, 16);
        if (!IsFont(name)) continue;
        if (images) reinterpret_cast<void (*)(void*)>(0x1001f7d58)(texture);
        ReloadInfo(texture);
        if (images) reinterpret_cast<void (*)(void*, void*)>(0x1001f7d16)(reinterpret_cast<void*>(0x100635b88), texture);
    }
    if (images) reinterpret_cast<void (*)()>(0x1001fa0cc)();
}

}  // namespace fonts
}  // namespace kmrp

// The TXI load's common return (0x1001f887a, Windows 0x00422CC1), before the texture reaches any
// caller: r14 the texture. Both loose TXI and embedded metadata have finished parsing. A missing
// TXI and a texture that is no font have no font information. The five dimensional fields are
// scaled to the height this font is to have, glyph coordinates and the source files staying, and
// fontheight is set exactly, so repeat notifications cannot compound.
extern "C" __attribute__((visibility("default"))) void KmrpFontMetricsLoaded(void* object) {
    using namespace kmrp::fonts;
    if (!object) return;
    char* const texture = static_cast<char*>(object);
    float* const info = *reinterpret_cast<float**>(texture + 0x48);
    if (!info) return;
    char name[17] = {};
    std::memcpy(name, texture + 0xbc, 16);
    const std::string lower = Lower(name);
    if (IndexOf(lower) < 0) return;
    const float own = info[1];
    if (!(own > 0.001f) || !(own < 100.0f)) return;
    State& state = TheState();
    auto found = state.heights.find(lower);
    if (found == state.heights.end()) {
        // Parsed before the view was prepared, or a font with no height noted: what it holds is
        // the size at 50%.
        found = state.first.find(lower);
        if (found == state.first.end()) found = state.first.emplace(lower, own).first;
    }
    const float target = SizedAt(static_cast<unsigned>(IndexOf(lower)), state.height, found->second,
                                 static_cast<float>(kmrp::textfit::TextSizeForFont(name)) / KmrpTextOptions::Default);
    const float factor = target / own;
    if (!(factor > 0.01f) || !(factor < 128.0f) || own == target) return;
    for (int field = 1; field <= 5; ++field) info[field] *= factor;
    info[1] = target;
}
