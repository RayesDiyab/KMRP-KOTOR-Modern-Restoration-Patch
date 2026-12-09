// KMRP for macOS: the engine side of KMRP's menu layouts, as a KotOR Patch Manager patch.
//
// The Mac build runs on the widescreen patch (third_party/Kotor-Patch-Manager, Patches/K1WidescreenPatch)
// with UseGuiFileLayouts=1, which unlocks the resolution and lays nothing out, and KMRP's .gui
// set for the resolution in Override. On Windows, KMRP's executable also carries what those
// layouts need from the engine; this patch writes the same into KOTOR_Exe 1.4.0
// (C1FCB8D3...6D71) when the game starts:
//
//   resolution_sizes.cpp  the sizes KMRP's Windows installer writes per resolution: text-list
//                         rows, item and skill rows, the stack-count label, feat and power
//                         chain rows
//   listbox_padding.cpp   PADDING in a list box as a gutter on the scrollbar's side only
//                         (Windows gold v11 and v12)
//                         and out of every other "too tall" test (Windows 2026-12-07)
//   area_map.cpp          the area map's canvas, marker overlay, marker positions and sizes
//   popup_fit.cpp         the message popup fitted to its contents
//   granted_popup.cpp     the granted popup's rows: hex as tall as the text frame, text inset,
//                         rows spaced like the inventory's
//
// The resolution is the one the widescreen patch runs at: [Graphics Options] ForceWidth and
// ForceHeight, which KMRP's installer writes, or the main display's size in points (both
// dimensions: the area map is sized from the width too). With
// UseGuiFileLayouts off, the widescreen patch lays out the vanilla menus itself, and this
// patch writes nothing.
//
// Every site is checked for its vanilla bytes (or, where noted, the widescreen patch's) before
// it is written, a group at a time: sizes that must move together are written together or not
// at all. A site holding anything else belongs to another patch and is left alone, with a line
// on stderr. macos/WINDOWS-PARITY.md maps each group to its Windows sites, and
// testing/regression/Test-KmrpLayoutPatch.py checks every site against the game binary.
//
// No C++ global in these files may need initialising at run time: the constructor below can run
// before such initialisers do (a global std::vector was still empty when it read it, 2026-09-29).
// The test checks the module has one initialiser, this one.
#include "sites.h"
#include "options.h"

#include <map>
#include <mach/mach.h>
#include <mach/mach_vm.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <strings.h>

namespace kmrp {

std::vector<uint8_t> Bytes(std::initializer_list<uint8_t> bytes) { return bytes; }

std::vector<uint8_t> Int32(int32_t value) {
    std::vector<uint8_t> out(4);
    memcpy(out.data(), &value, 4);
    return out;
}

std::vector<uint8_t> Join(std::initializer_list<std::vector<uint8_t>> parts) {
    std::vector<uint8_t> out;
    for (const auto& part : parts) out.insert(out.end(), part.begin(), part.end());
    return out;
}

namespace {

// ------------------------------------------------------------------------ the resolution

struct GraphicsIni {
    int forceWidth = 0, forceHeight = 0;
    bool guiFileLayouts = false;
};

}  // namespace

// How swkotor.ini is opened: fopen, unless the module carries KMRP's menu sets, whose part then
// answers for UseGuiFileLayouts itself (kmrp-assets/layouts_ini.cpp sets this before any
// constructor of this part runs). A plain pointer, so it needs no initialiser of its own.
FILE* (*g_iniOpen)(const char*, const char*) = nullptr;

// Called once a GUI frame with the manager, from the frame hook (KmrpGuiFrame, or KmrpCoreGuiFrame
// in a build without the controller): kmrp-assets/layout.cpp lays the panels out again there
// after a change of resolution. Null in a build without the menu sets.
void (*g_frameHook)(void* manager) = nullptr;

// Set when the module lets the game's Screen Resolution list offer every size it has menus for
// (kmrp-assets/resolution.cpp hooks the game's whitelist itself). The one size written into that
// whitelist below is then not needed, and must not be written: it is inside the hook's bytes.
bool g_resolutionListOpen = false;

// Set when the widescreen patch is a patch of its own that KMRP requires (make_kmrp_patch.py
// --split). Since FTD's update of 2026-10-03 its .gui mode writes every site this part does (it
// took them over from here: InstallListboxPaddingFix, InstallAreaMapLayout,
// InstallMessageBoxLayout, InstallDialogueReplyStretch, InstallCheckboxScaling,
// InstallGrantedPopupLayout and its row constants), and applies them again when the resolution
// changes. So this part writes none of them then. Measured 2026-10-04 at 1512x982 with that
// patch in its .gui mode: of the 53 sites of the 16 groups below, 41 held exactly the bytes this
// part writes (every size and constant), 11 held a jump or call to that patch's own stub where
// this part puts one to its own, and one of the area map's four was left vanilla by a different
// route to the same end. With debug logs on, layout-sites.log shows the comparison again.
bool g_widescreenOwnsLayout = false;

namespace {

// The file and keys the widescreen patch reads (LoadGraphicsIniSettings in mac_widescreen.cpp).
GraphicsIni ReadGraphicsIni() {
    GraphicsIni ini;
    char path[1024];
    FILE* f = nullptr;
    if (const char* home = getenv("HOME")) {
        snprintf(path, sizeof path, "%s/Library/Application Support/Knights of the Old Republic/swkotor.ini", home);
        f = g_iniOpen ? g_iniOpen(path, "r") : fopen(path, "r");
    }
    if (!f) f = g_iniOpen ? g_iniOpen("swkotor.ini", "r") : fopen("swkotor.ini", "r");
    if (!f) return ini;
    char line[256];
    bool graphics = false;
    while (fgets(line, sizeof line, f)) {
        char* p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '[') {
            graphics = strncasecmp(p, "[Graphics Options]", 18) == 0;
            continue;
        }
        char* eq = strchr(p, '=');
        if (!graphics || !eq) continue;
        const int value = atoi(eq + 1);
        if (strncasecmp(p, "ForceWidth", 10) == 0) ini.forceWidth = value;
        else if (strncasecmp(p, "ForceHeight", 11) == 0) ini.forceHeight = value;
        else if (strncasecmp(p, "UseGuiFileLayouts", 17) == 0) ini.guiFileLayouts = value != 0;
    }
    fclose(f);
    return ini;
}

struct CGRectShape { double x, y, width, height; };

// The main display's size in points, as the widescreen patch detects it; {0, 0} if unavailable.
void DisplayPointSize(int* width, int* height) {
    *width = *height = 0;
    void* cg = dlopen("/System/Library/Frameworks/CoreGraphics.framework/CoreGraphics", RTLD_LAZY | RTLD_LOCAL);
    if (!cg) return;
    auto mainDisplay = reinterpret_cast<uint32_t (*)()>(dlsym(cg, "CGMainDisplayID"));
    auto bounds = reinterpret_cast<CGRectShape (*)(uint32_t)>(dlsym(cg, "CGDisplayBounds"));
    if (mainDisplay && bounds) {
        const CGRectShape rect = bounds(mainDisplay());
        *width = static_cast<int>(rect.width);
        *height = static_cast<int>(rect.height);
    }
    dlclose(cg);
}

// ------------------------------------------------------------------------ writing

// 4 KB pages, as the x86_64 process sees them (under Rosetta too).
const uintptr_t kPageMask = 0xFFF;

bool Write(const Site& site) {
    const uintptr_t first = site.address & ~kPageMask;
    const uintptr_t last = (site.address + site.value.size() + kPageMask) & ~kPageMask;
    if (vm_protect(mach_task_self(), first, last - first, FALSE,
                   VM_PROT_READ | VM_PROT_WRITE | VM_PROT_COPY) != KERN_SUCCESS) {
        return false;
    }
    memcpy(reinterpret_cast<void*>(site.address), site.value.data(), site.value.size());
    vm_protect(mach_task_self(), first, last - first, FALSE, VM_PROT_READ | VM_PROT_EXECUTE);
    return true;
}

// Writes every site of the group, or none if any of them does not hold its expected bytes. After
// a change of resolution in the game a site holds what the size before wrote there instead
// (previous, by address), and that counts as expected too.
void Apply(const Group& group, const std::map<uintptr_t, std::vector<uint8_t>>& previous) {
    for (const Site& site : group.sites) {
        const auto before = previous.find(site.address);
        const bool ours = before != previous.end() && before->second.size() == site.value.size() &&
            memcmp(reinterpret_cast<const void*>(site.address), before->second.data(), before->second.size()) == 0;
        if (!ours && (site.expected.size() != site.value.size() ||
            memcmp(reinterpret_cast<const void*>(site.address), site.expected.data(), site.expected.size()) != 0)) {
            fprintf(stderr, "[KMRP] %s: 0x%lx holds other bytes, group left alone:", group.name,
                    static_cast<unsigned long>(site.address));
            const uint8_t* found = reinterpret_cast<const uint8_t*>(site.address);
            for (size_t i = 0; i < site.expected.size(); i++) fprintf(stderr, " %02x", found[i]);
            fputc('\n', stderr);
            return;
        }
    }
    for (const Site& site : group.sites) {
        if (!Write(site)) {
            fprintf(stderr, "[KMRP] %s: could not write 0x%lx\n", group.name, static_cast<unsigned long>(site.address));
            return;
        }
    }
}

// A page for code and data the game's own instructions must reach with a 32-bit displacement
// (a 5-byte call, a RIP-relative operand): within 2 GB of its code at 0x100000000, above its
// image, where KotorPatcher also places its wrappers. Returns 0 if none is free.
uintptr_t NearPage() {
    for (mach_vm_address_t address = 0x101000000; address < 0x170000000; address += 0x1000000) {
        mach_vm_address_t page = address;
        if (mach_vm_allocate(mach_task_self(), &page, 0x1000, VM_FLAGS_FIXED) == KERN_SUCCESS) {
            return static_cast<uintptr_t>(page);
        }
    }
    return 0;
}

}  // namespace

std::vector<Group> Groups(int width, int height, uintptr_t nearPage) {
    std::vector<Group> groups;
    // Windows ResolutionPatch replaces the first IsKnownResolution pair at
    // 0x005F0C65/0x005F0C6F. Aspyr has a separate GUI whitelist in addition to
    // its display-mode validator: K4/K9 alone do not update this one.
    if (!g_resolutionListOpen) groups.push_back({"resolution menu acceptance", {
        {0x10026f1f2, Join({Bytes({0x81, 0xfe}), Int32(800)}),
                       Join({Bytes({0x81, 0xfe}), Int32(width)})},
        {0x10026f1ff, Join({Bytes({0x81, 0xfa}), Int32(600)}),
                       Join({Bytes({0x81, 0xfa}), Int32(height)})},
    }});
    AddResolutionSizes(groups, height);
    AddListboxPadding(groups);
    AddListboxFit(groups);
    AddAreaMap(groups, width, height, nearPage);
    AddPopupFit(groups, nearPage);
    AddGrantedPopup(groups, nearPage);
    AddDialogueReplies(groups, nearPage);
    // The message popup's widening step. CSWGuiMessageBox::FixMessageLabel (0x100306552) grows a
    // box whose text does not fit by 40 px of width and one line of height per pass, up to its
    // two caps. The caps follow the screen (800 and 450 at 720 lines, the widescreen patch's
    // InstallMessageBoxLayout) and a line is the font's, but the 40 was left: at 3840x2160 a
    // pass added 40 px across and about 66 down, so a long text made a tall, narrow box where
    // 1280x720 makes a wide one (the maintainer, 2026-10-08, on a 4K television: "doesn't
    // expand horizontally as wide as normally"). The step is 40 at 720 lines too now, and the
    // panel moves left by half of it as before:
    //   mov eax, step ; add [rbp-0x58], eax ; add edi, eax ; mov [rbp-0x30], edi ;
    //   sar eax, 1 ; sub [rbp-0x38], eax
    // in the 18 bytes of  mov eax, 0x28 ; add [rbp-0x58], eax ; add edi, 0x28 ;
    // mov [rbp-0x30], edi ; add dword [rbp-0x38], -0x14.  eax is not read before the call that
    // follows, and nothing jumps into these bytes.
    {
        const int step = height > 720 ? (40 * height + 360) / 720 : 40;
        Group popupStep{"message popup widening step", {
            {0x1003068a0,
             Bytes({0xb8, 0x28, 0x00, 0x00, 0x00, 0x01, 0x45, 0xa8, 0x83, 0xc7, 0x28, 0x89, 0x7d, 0xd0, 0x83, 0x45, 0xc8, 0xec}),
             Join({Bytes({0xb8}), Int32(step),
                   Bytes({0x01, 0x45, 0xa8, 0x01, 0xc7, 0x89, 0x7d, 0xd0, 0xd1, 0xf8, 0x29, 0x45, 0xc8})})},
        }};
        popupStep.own = true;
        groups.push_back(popupStep);
    }
    return groups;
}

namespace {

// What the last size wrote: plain values, so they need no initialiser of their own.
uintptr_t s_page = 0;
bool s_pageTried = false;
int s_width = 0, s_height = 0;

}  // namespace

// Writes the sizes, lists, popups and map of KMRP's layouts for a screen size: when the module
// loads, and again when the resolution is changed in the game (kmrp-assets/resolution.cpp), where
// every site then holds what the size before wrote and is rewritten from that.
void ApplyLayoutForSize(int width, int height) {
    if (width < 640 || height < 480 || (width == s_width && height == s_height)) return;
    if (!s_pageTried) {
        s_pageTried = true;
        s_page = NearPage();
        if (!s_page) fprintf(stderr, "[KMRP] no page free near the game's code: area map positions left vanilla\n");
    }
    std::map<uintptr_t, std::vector<uint8_t>> previous;
    if (s_width)
        for (const Group& group : Groups(s_width, s_height, s_page))
            for (const Site& site : group.sites) previous[site.address] = site.value;
    if (s_page) {
        const std::vector<uint8_t> contents = AreaMapPage(height);
        vm_protect(mach_task_self(), s_page, 0x1000, FALSE, VM_PROT_READ | VM_PROT_WRITE);
        memcpy(reinterpret_cast<void*>(s_page), contents.data(), contents.size());
        vm_protect(mach_task_self(), s_page, 0x1000, FALSE, VM_PROT_READ | VM_PROT_EXECUTE);
    }
    const std::vector<Group> groups = Groups(width, height, s_page);
    // With debug logs on: every site as it was found, before anything is written, beside what
    // this part writes there. How a widescreen patch that has written the same sites first is
    // compared with this one.
    if (DebugLogs()) {
        if (const char* home = getenv("HOME")) {
            char path[1024];
            snprintf(path, sizeof path, "%s/Library/Logs/KMRP/layout-sites.log", home);
            if (FILE* log = fopen(path, "w")) {
                fprintf(log, "# %dx%d: group, address, vanilla, KMRP's value, found\n", width, height);
                for (const Group& group : groups) {
                    for (const Site& site : group.sites) {
                        fprintf(log, "%s\t%lx\t", group.name, static_cast<unsigned long>(site.address));
                        for (uint8_t b : site.expected) fprintf(log, "%02x", b);
                        fputc('\t', log);
                        for (uint8_t b : site.value) fprintf(log, "%02x", b);
                        fputc('\t', log);
                        const uint8_t* found = reinterpret_cast<const uint8_t*>(site.address);
                        for (size_t i = 0; i < site.value.size(); i++) fprintf(log, "%02x", found[i]);
                        fputc('\n', log);
                    }
                }
                fclose(log);
            }
        }
    }
    for (const Group& group : groups)
        if (!g_widescreenOwnsLayout || group.own) Apply(group, previous);
    s_width = width;
    s_height = height;
}

namespace {

__attribute__((constructor)) void ApplyLayoutSupport() {
    if (g_widescreenOwnsLayout) return;
    const GraphicsIni ini = ReadGraphicsIni();
    if (!ini.guiFileLayouts) return;
    int width = ini.forceWidth, height = ini.forceHeight;
    if (width < 640 || height < 480) DisplayPointSize(&width, &height);
    ApplyLayoutForSize(width, height);
}

}  // namespace
}  // namespace kmrp

// For the regression test: writes "group<TAB>address<TAB>expected hex<TAB>value hex" lines,
// one per site, for a screen size and a near page's address, then "rowscale<TAB>s" (the
// text-list row stub's factor), "overlay<TAB>w<TAB>h" (the map stubs') and "page<TAB>hex" (the
// near page's contents). Not called by the game.
extern "C" float kmrp_row_scale;
extern "C" int32_t kmrp_overlay_width, kmrp_overlay_height;
extern "C" void KMRP_LayoutGroups(int width, int height, uintptr_t nearPage, FILE* out) {
    for (const kmrp::Group& group : kmrp::Groups(width, height, nearPage)) {
        for (const kmrp::Site& site : group.sites) {
            fprintf(out, "%s\t%lx\t", group.name, static_cast<unsigned long>(site.address));
            for (uint8_t b : site.expected) fprintf(out, "%02x", b);
            fputc('\t', out);
            for (uint8_t b : site.value) fprintf(out, "%02x", b);
            fputc('\n', out);
        }
    }
    fprintf(out, "rowscale\t%.9g\n", kmrp_row_scale);
    fprintf(out, "overlay\t%d\t%d\npage\t", kmrp_overlay_width, kmrp_overlay_height);
    for (uint8_t b : kmrp::AreaMapPage(height)) fprintf(out, "%02x", b);
    fputc('\n', out);
}

// For the regression test: the stubs' bytes, "stub<TAB>name<TAB>hex" lines. Not called by the game.
extern "C" const uint8_t kmrp_rows_stub[], kmrp_rows_stub_end[];
extern "C" const uint8_t kmrp_scroll_stub[], kmrp_scroll_stub_end[];
extern "C" const uint8_t kmrp_button_stub[], kmrp_button_stub_end[];
extern "C" const uint8_t kmrp_notes_stub[], kmrp_map_stubs_end[];
extern "C" const uint8_t kmrp_popup_stub[], kmrp_popup_stub_end[];
extern "C" const uint8_t kmrp_replies_stub[], kmrp_replies_stub_end[];
extern "C" void KMRP_LayoutStubs(FILE* out) {
    const struct { const char* name; const uint8_t *begin, *end; } stubs[] = {
        {"rows", kmrp_rows_stub, kmrp_rows_stub_end},
        {"scroll", kmrp_scroll_stub, kmrp_scroll_stub_end},
        {"button", kmrp_button_stub, kmrp_button_stub_end},
        {"map", kmrp_notes_stub, kmrp_map_stubs_end},
        {"popup", kmrp_popup_stub, kmrp_popup_stub_end},
        {"replies", kmrp_replies_stub, kmrp_replies_stub_end},
    };
    for (const auto& stub : stubs) {
        fprintf(out, "stub\t%s\t", stub.name);
        for (const uint8_t* p = stub.begin; p < stub.end; p++) fprintf(out, "%02x", *p);
        fputc('\n', out);
    }
}
