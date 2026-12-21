#include <windows.h>
#include <array>
#include <cassert>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "../../src/controller-native/K1RuntimeAssets.cpp"

extern "C" int KmrpGuiBlend(const char*,unsigned,unsigned,const char*,const char*) {return 1;}
extern "C" int KmrpGuiBlendCovers(const char*,unsigned,unsigned) {return 0;}
extern "C" int KmrpAbilityIcons(const char*,unsigned,const char*,const char*) {return 1;}
extern "C" int KmrpGameArt(const char*,const char*,unsigned,const char*) {return 1;}
extern "C" int KmrpSwoopHud(const char*,const char*,unsigned,unsigned) {return 1;}
extern "C" int KmrpGalaxyMap(const char*,const char*,const char*,const char*) {return 1;}
extern "C" int KmrpMainMenuBars(const char*,const char*) {return 1;}
extern "C" int KmrpLiveLayoutSet(const char*,const char*,const char*,int,int,const char*,const char*) {return 1;}
extern "C" int KmrpHudCues(const char*,const char*) {return 1;}
extern "C" const char* KmrpHudFileName(int) {return nullptr;}
extern "C" int KmrpLiveLayoutCount(void) {return 0;}
extern "C" const char* KmrpLiveLayoutName(int) {return nullptr;}
// The mod compatibility merges (kmrp-merge.c, kmrp-gameart.c, kmrp-swoophud.c,
// kmrp-guiadapt.c): never reached, as the harness's sets hold no kmrp_derive.txt.
extern "C" const char* KmrpLiveLayoutNotes(void) {return "";}
// The Icon Size slider (issue 80): at its default, nothing to apply.
int KmrpIconSizePercentK1() {return 50;}
bool KmrpRuntimeEngineRefreshK1() {return true;}
extern "C" int KmrpReadKeyedResource(const char*,const char*,int,unsigned char** data,std::size_t* size) {*data=nullptr;*size=0;return 1;}
extern "C" int KmrpMerge2da(const char*,const unsigned char*,std::size_t,const unsigned char*,std::size_t,const unsigned char*,
                            std::size_t,unsigned char** out,std::size_t* size,char** notes,int*) {*out=nullptr;*size=0;*notes=nullptr;return 3;}
extern "C" void KmrpMergeFree(void*) {}
extern "C" int KmrpDeriveImage(const char*,int,int,int,int,const char*,const char*) {return 1;}
extern "C" int KmrpSwoopHudModel(const char*,const char*,const char*,unsigned,unsigned) {return 1;}
// The art pack is not read here (K1AssetPack.cpp, not in this harness): the font callback
// takes its metrics from the fixture. Until 2026-10-28 this stubbed KmrpXpressDecode, the
// bank's decoder before the pack (b5cbd6a, 2026-10-19), and the harness no longer linked.
namespace KmrpPack {
bool ReadHeader(const unsigned char*,std::size_t,Key&,std::uint32_t&) {return false;}
bool ReadIndex(const unsigned char*,std::size_t,std::uint64_t,Index&) {return false;}
bool Unpack(const Block&,const unsigned char*,unsigned char*) {return false;}
bool Unfilter(unsigned char,unsigned char*,std::size_t) {return false;}
std::string IdentityText(const Key&) {return std::string();}
}
void KmrpRuntimeLog(const char*) {}
int testTextPercent=50;
bool testGrouped=false;
const std::array<int,4> mixedSizes{{35,80,60,95}};
int KmrpTextSizePercentK1() {return testTextPercent;}
int KmrpTextSizeForFontK1(const char* name) {return testGrouped?mixedSizes[KmrpTextOptions::FontGroup(name)]:testTextPercent;}
int KmrpTextFontStyleK1() {return KmrpTextOptions::HdOriginal;}
// Unrelated roster preparation is never reached by the font callback.
bool KmrpBuildPartyRosterGui(const std::vector<unsigned char>&,const std::vector<unsigned char>&,std::vector<unsigned char>&,std::string&) {assert(false);return false;}
bool KmrpGeneratePartyRosterGui(const std::vector<unsigned char>&,std::vector<unsigned char>&,std::string&) {assert(false);return false;}

struct FontFixture {
    std::array<float,12> info{};
    std::array<unsigned char,0xD0> texture{};
    FontFixture(const std::string& name) {
        texture.fill(0xA5);
        float* pointer=info.data();std::memcpy(texture.data()+0x38,&pointer,sizeof pointer);
        std::memset(texture.data()+0x98,0,16);std::memcpy(texture.data()+0x98,name.data(),name.size());
        for(unsigned i=0;i<12;++i) {unsigned value=0x12010000+i;std::memcpy(&info[i],&value,4);}
    }
    void loaded() {KmrpFontMetricsLoadedK1(texture.data());}
};
bool CloseEnough(float a,float b) {return std::fabs(a-b)<=(std::max)(1e-6f,std::fabs(b)*2e-6f);}
// Independent copy of SizedOnWholePixels (K1AtlasAtSize.h), so expectations are not the code they check.
float WholeSize(float target,float scale,float perSized) {
    const double per=perSized>0.0f?perSized:1.0;
    const double drawn=static_cast<double>(target)*scale*per*100.0;
    if(!(drawn>0.0)||!(drawn<1.0e6))return target*scale;
    const double whole=(std::max)(1.0,std::round(drawn));
    return static_cast<float>(whole/100.0/per);
}

// OverrideFontFitted (2026-11-08) on the fixture Test-OverrideFontMetrics.py puts in the
// Override folder beside this program: dialogfont10x10 a KMRP HD atlas (square, 2048 since issue 122,
// fontheight 0.6, as the KMRP Font Converter writes), fnt_console the same with a .tpc,
// dialogfont12x16 a .tga without .txi, dialogfont16x16 a 24-bit .tga, fnt_credits none.
std::string Text(const std::wstring& path) {std::vector<unsigned char> b;assert(Read(path,b));return std::string(b.begin(),b.end());}
double Field(const std::string& text,const char* key) {
    const auto at=text.find(std::string("\n")+key+" ");assert(at!=std::string::npos);
    return std::atof(text.c_str()+at+std::strlen(key)+2);
}
unsigned long long AlphaSum(const std::vector<unsigned char>& tga) {
    const size_t pixels=static_cast<size_t>(tga[12]|(tga[13]<<8))*(tga[14]|(tga[15]<<8));
    unsigned long long sum=0;for(size_t i=0;i<pixels;++i)sum+=tga[18+tga[0]+i*4+3];return sum;
}
void TestOverrideFit() {
    wchar_t exe[MAX_PATH];GetModuleFileNameW(nullptr,exe,MAX_PATH);*wcsrchr(exe,L'\\')=0;
    const std::wstring folder(exe),source=folder+L"\\override\\dialogfont10x10";
    root=folder+L"\\cache";CreateDirectoryW(root.c_str(),nullptr);CreateDirectoryW((root+L"\\fonts").c_str(),nullptr);
    // Override as listed once (Modded Font, 2026-11-08): which names it has, which of them KMRP
    // can show itself (a .tga with its .txi and no .tpc), and a number for the set.
    const std::uint64_t set=OverrideFontSet();
    assert(set && overrideAtStart[0] && overrideAtStart[8] && overrideAtStart[3] && overrideAtStart[4] && !overrideAtStart[9]);
    assert(OverridePair(0) && !OverridePair(8) && !OverridePair(3) && OverridePair(4) && !OverridePair(9));
    std::wstring txi,tga,txi2,tga2;
    assert(OverrideFontFitted(0,0.24f,txi,tga));                 // factor 0.4
    std::vector<unsigned char> in,out;assert(Read(source+L".tga",in)&&Read(tga,out));
    assert(out[2]==2 && out[16]==32 && out[17]==in[17]);
    const int side=in[12]|(in[13]<<8),made=out[12]|(out[13]<<8);
    assert((in[14]|(in[15]<<8))==side);
    // Since 2026-12-08 each cell is made again at the drawn size on whole pixels
    // (K1AtlasAtSize.h, Test-AtlasAtSize.py): a square, a power of two a side, smaller than
    // the source, its texturewidth that side over 100 and a millionth.
    assert((out[14]|(out[15]<<8))==made && made>0 && !(made&(made-1)) && made<side);
    // Coverage kept: each new texel the area average of the old ones it covers (a cell
    // narrowed to its rounded width, never cut, keeps all but the narrowing). Only the cells
    // the TXI uses are made again (the source holds every code page's letters since issue 122),
    // so the ink of those cells, each once, is what is weighed.
    const std::string before=Text(source+L".txi"),after=Text(txi);
    unsigned long long used=0;
    {
        std::vector<std::pair<double,double>> corners;
        std::istringstream lines(before.substr(before.find("upperleftcoords")));
        std::string line;
        while(std::getline(lines,line)) {
            std::istringstream fields(line);double u,v;
            if(fields>>u>>v)corners.push_back({u,v});
        }
        assert(corners.size()==512);
        std::set<std::array<long,4>> cells;
        for(size_t c=0;c<256;++c)
            cells.insert({std::lround(corners[c].first*side),std::lround((1-corners[c].second)*side),
                          std::lround(corners[256+c].first*side),std::lround((1-corners[256+c].second)*side)});
        const bool down=(in[17]&0x20)!=0;
        for(const auto& b:cells)
            for(long y=b[1];y<b[3];++y)for(long x=b[0];x<b[2];++x) {
                const long row=down?y:side-1-y;
                used+=in[18+in[0]+(static_cast<size_t>(row)*side+x)*4+3];
            }
    }
    const double kept=static_cast<double>(AlphaSum(out))/(used*0.4*0.4);
    assert(kept>0.97 && kept<1.01);
    assert(std::fabs(Field(after,"fontheight")-0.24)<1e-6);
    assert(std::fabs(Field(after,"texturewidth")-made/100.0)<2.5e-6 && Field(after,"texturewidth")>made/100.0);
    assert(std::fabs(Field(after,"baselineheight")-Field(before,"baselineheight")*0.4)<1e-5);
    // Every corner a whole texel of the new square.
    {
        std::istringstream lines(after.substr(after.find("upperleftcoords")));
        std::string line;unsigned corners=0;
        while(std::getline(lines,line)) {
            std::istringstream fields(line);double u,v;
            if(!(fields>>u>>v))continue;
            const float fu=static_cast<float>(u)*made,fv=static_cast<float>(v)*made;
            assert(fu==std::floor(fu) && fv==std::floor(fv));++corners;
        }
        assert(corners==512);
    }
    // Made once: a second call finds the same copy and writes nothing.
    WIN32_FILE_ATTRIBUTE_DATA first,second;GetFileAttributesExW(tga.c_str(),GetFileExInfoStandard,&first);
    Sleep(20);assert(OverrideFontFitted(0,0.24f,txi2,tga2) && txi2==txi && tga2==tga);
    GetFileAttributesExW(tga.c_str(),GetFileExInfoStandard,&second);
    assert(!CompareFileTime(&first.ftLastWriteTime,&second.ftLastWriteTime));
    // Another size is another copy; the mod's own files are never written.
    assert(OverrideFontFitted(0,0.36f,txi2,tga2) && tga2!=tga);
    std::vector<unsigned char> again;assert(Read(source+L".tga",again) && again==in && Text(source+L".txi")==before);
    // A changed Override file is a new copy.
    HANDLE h=CreateFileW((source+L".txi").c_str(),FILE_WRITE_ATTRIBUTES,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    FILETIME later=first.ftLastWriteTime;later.dwHighDateTime+=1;assert(SetFileTime(h,nullptr,nullptr,&later));CloseHandle(h);
    assert(OverrideFontFitted(0,0.24f,txi2,tga2) && tga2!=tga);
    // Left to Override, as before: not larger than drawn, a .tpc, no .txi, not 32-bit, none.
    assert(!OverrideFontFitted(0,0.6f,txi2,tga2) && !OverrideFontFitted(0,0.8f,txi2,tga2));
    assert(!OverrideFontFitted(8,0.24f,txi2,tga2));   // fnt_console
    assert(!OverrideFontFitted(3,0.24f,txi2,tga2));   // dialogfont12x16
    assert(!OverrideFontFitted(4,0.24f,txi2,tga2));   // dialogfont16x16
    assert(!OverrideFontFitted(9,0.24f,txi2,tga2));   // fnt_credits
    assert(OverrideFontSet()!=set);   // a changed file is a new set: Modded Font is chosen again
    std::cout<<"PASS: Override font fitted to its size (0.4 of its size, each cell on whole pixels, coverage of the cells used "<<kept<<"), every corner a whole texel, the mod's files untouched, made once, a new copy for a new size or file; .tpc, no .txi, 24-bit, not larger and absent left to Override; Override's font names listed, the pairs KMRP can show, a new set number for a changed file.\n";
}

// A header that claims 32768 x 32768 at 32 bits: 2^32 bytes of pixels, which a 32-bit size_t
// (this harness is built x86, as the module is) wraps to 0, so a size check in size_t passes
// a 20-byte file. The atlas maker (FitAtlas until 2026-12-08, KmrpAtlasAtSize::Build since)
// must refuse it, and an atlas whose new size is past its largest side.
void TestAtlasSizeOverflow() {
    const std::string oneCell="numchars 1\nfontheight 0.160000\ntexturewidth 0.160000\n"
                              "upperleftcoords 1\n0.000000 1.000000 0\nlowerrightcoords 1\n1.000000 0.000000 0\n";
    std::vector<unsigned char> txi(oneCell.begin(),oneCell.end());
    std::vector<unsigned char> tga(20,0);
    tga[2]=2;tga[16]=32;tga[13]=0x80;tga[15]=0x80;
    int made=0;
    assert(!KmrpAtlasAtSize::Build(txi,tga,0.5,1.0,made));
    std::vector<unsigned char> tiny(18+16*16*4,255);
    tiny[0]=0;tiny[1]=0;tiny[2]=2;tiny[12]=16;tiny[13]=0;tiny[14]=16;tiny[15]=0;tiny[16]=32;tiny[17]=0;
    std::vector<unsigned char> copy=tiny,copyTxi=txi;
    assert(!KmrpAtlasAtSize::Build(copyTxi,copy,5000.0,1.0,made));   // 80,000 wide: past 4096
    // One cell 32 texels a side, with its 2-texel gap counted: the next power of two, 64.
    assert(KmrpAtlasAtSize::Build(txi,tiny,2.0,1.0,made)&&made==64);
    std::cout<<"PASS: the atlas maker refuses a header whose pixel size wraps 32 bits and a new size past its largest side.\n";
}

// Whole-pixel heights (issues 141 and 147) at 3840x2160 for fnt_d16x16b and fnt_credits.
void TestWholePixelSizes() {
    float target,sized,drawn;
    for(int percent:{69,70}) {
        testGrouped=false;testTextPercent=percent;
        assert(FontSizes(15,2160,target,sized,drawn) && std::fabs(target-0.48f)<1e-6f);
        const float expected=percent==69?0.66f:0.67f;
        assert(std::fabs(sized-expected)<1e-6f && drawn==sized && std::fabs(sized-WholeSize(target,percent/50.0f,1.0f))<1e-6f);
        assert(std::fabs(sized*100.0f-std::round(sized*100.0f))<1e-4f && std::fabs(target*(percent/50.0f)-sized)>1e-3f);
    }
    testGrouped=false;testTextPercent=69;const float perSized=2160.0f/480.0f;
    assert(FontSizes(9,2160,target,sized,drawn) && std::fabs(target-0.19f)<1e-6f && std::fabs(sized-WholeSize(target,69/50.0f,perSized))<1e-6f);
    assert(std::fabs(drawn*100.0f-118.0f)<1e-4f && std::round(drawn*100.0f)==118 && std::fabs(drawn-sized*perSized)<1e-6f && target*(69/50.0f)!=sized);
    std::cout<<"PASS: whole-pixel heights at 3840x2160: fnt_d16x16b at 69%/70% (0.66/0.67) and fnt_credits at 69% (118 px drawn).\n";
}

// The metrics hook gives the cached font the same whole-pixel height as FontSizes (issues 141, 147).
void TestWholePixelHook() {
    const char* names[]={"fnt_d16x16b","fnt_credits"};const unsigned indices[]={15,9};
    for(unsigned k=0;k<2;++k)for(int percent:{69,70}) {
        testGrouped=false;testTextPercent=percent;fontHeight=2160;
        float target,sized,drawn;
        assert(FontSizes(indices[k],2160,target,sized,drawn));FontFixture font(names[k]);font.info[1]=0.19f;const auto original=font.info;
        overrideFontHeights.clear();overrideFontHeights[names[k]]=target;font.loaded();assert(font.info[1]==sized);
        for(unsigned i=1;i<=5;++i)assert(CloseEnough(font.info[i],original[i]*(sized/original[1])));
        const auto adjusted=font.info;font.loaded();assert(font.info==adjusted);
    }
    testTextPercent=50;testGrouped=false;fontHeight=720;overrideFontHeights.clear();
    std::cout<<"PASS: the metrics hook finds the FontSizes whole-pixel height for fnt_d16x16b and fnt_credits at 69% and 70% on 2160 lines, idempotently.\n";
}

int main(int argc,char** argv) {
    assert(argc==2);std::ifstream input(argv[1]);assert(input);
    TestAtlasSizeOverflow();
    TestOverrideFit();
    TestWholePixelSizes();
    TestWholePixelHook();
    for(const char* font:fontNames)assert(KmrpRuntimeIsFontK1(font));
    assert(KmrpRuntimeIsFontK1("FNT_CONSOLE"));
    assert(!KmrpRuntimeIsFontK1(nullptr) && !KmrpRuntimeIsFontK1("") && !KmrpRuntimeIsFontK1("NormCubeMap"));
    const int expectedGroups[]={2,2,2,0,0,0,0,0,3,1,1,1,1,1,1,1,1,0};
    std::map<std::string,int> groupsByName;
    for(unsigned i=0;i<18;++i){assert(KmrpTextOptions::FontGroup(fontNames[i])==expectedGroups[i]);groupsByName[fontNames[i]]=expectedGroups[i];}
    std::string name;float target,shared;int screenHeight;std::array<float,5> metrics;unsigned cases=0;
    while(input>>name>>target>>metrics[0]>>metrics[1]>>metrics[2]>>metrics[3]>>metrics[4]>>screenHeight>>shared) {
        const bool credits=name=="fnt_credits"||name=="fnt_creditsa"||name=="fnt_creditsb";
        assert(FontTargetHeight(shared,credits?720:screenHeight)==target);
        fontHeight=screenHeight;
        const float perSized=credits&&fontHeight>0?static_cast<float>(fontHeight)/480.0f:1.0f;
        for(int selectedPercent:{25,50,75,100,-1}) for(float translationSize:{1.0f,0.8f}) {
            testGrouped=selectedPercent<0;
            const int sizePercent=testGrouped?mixedSizes[groupsByName.at(name)]:selectedPercent;
            testTextPercent=sizePercent;
            const float sizedTarget=WholeSize(target,sizePercent/50.0f,perSized);
            FontFixture font(name);
            for(unsigned i=0;i<5;++i)font.info[i+1]=metrics[i]*translationSize;
            const auto original=font.info;const auto texture=font.texture;
            overrideFontHeights.clear();overrideFontHeights[name]=target;
            // This newly parsed texture is not registered in any global array.
            // A caller's first measurement must already see the target size.
            font.loaded();
            const float factor=sizedTarget/original[1];
            for(unsigned i=1;i<=5;++i)assert(CloseEnough(font.info[i],original[i]*factor));
            assert(font.info[1]==sizedTarget);
            assert(!std::memcmp(font.info.data(),original.data(),4));
            assert(!std::memcmp(font.info.data()+6,original.data()+6,6*4));
            assert(font.texture==texture);
            const auto adjusted=font.info;font.loaded();assert(font.info==adjusted);
            // A mode switch reparses the source TXI, then finalizes that new
            // target before the next caller; switching back must not compound.
            for(float next:{target*1.25f,target*0.75f,target}) {
                font.info=original;overrideFontHeights[name]=next;font.loaded();
                const float expected=WholeSize(next,sizePercent/50.0f,perSized);
                assert(font.info[1]==expected);
                for(unsigned i=1;i<=5;++i)assert(CloseEnough(font.info[i],original[i]*expected/original[1]));
            }
            // Unknown/unoverridden fonts are completely unchanged.
            overrideFontHeights.clear();font.info=original;font.loaded();assert(font.info==original);
            ++cases;
        }
    }
    assert(cases>=18*4*2);
    testGrouped=false;testTextPercent=50;
    FontFixture font("FNT_D16X16B");font.info[1]=0.19f;overrideFontHeights["fnt_d16x16b"]=0.27f;
    font.loaded();assert(font.info[1]==0.27f); // native names are case-insensitive
    for(float invalid:{0.0f,-1.0f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()}) {
        font.info[1]=invalid;const auto before=font.info;font.loaded();assert(!std::memcmp(font.info.data(),before.data(),sizeof before));
    }
    font.info[1]=0.19f;overrideFontHeights["fnt_d16x16b"]=100.0f;
    const auto before=font.info;font.loaded();assert(font.info==before); // unsupported ratios
    overrideFontHeights["fnt_d16x16b"]=0.27f;
    float* missing=nullptr;std::memcpy(font.texture.data()+0x38,&missing,sizeof missing);
    const auto texture=font.texture;font.loaded();assert(font.texture==texture && font.info==before);
    KmrpFontMetricsLoadedK1(nullptr);
    std::cout<<"PASS: "<<cases<<" original/translation font cases, including independently sized groups; first-use metrics, reload and mode round trip; no double scaling; UV/pointer/texture bytes preserved; absent/invalid guards.\n";
}
