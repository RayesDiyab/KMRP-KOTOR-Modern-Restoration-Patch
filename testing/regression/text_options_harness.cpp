// Production UI code against native-ABI mocks. This is not a game playtest.
#include <windows.h>
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <array>
#define KMRP_TEXT_OPTIONS_TEST
#include "../../src/controller-native/K1TextOptions.cpp"

namespace Mock {
std::map<void*,std::map<std::string,void*>> controls;
std::set<void*> active;
std::map<void*,std::string> captions;
std::map<void*,unsigned> sizes;
void* source=nullptr;
int resets=0,loads=0,images=0,reflows=0,applies=0,builds=0;
std::uint64_t moddedSet=0;   // KmrpRuntimeOverrideFontSetK1: the fonts in Override, 0 for none
int boxesMade=0,boxesShown=0,boxMode=0,cancelAllowed=0;
std::string boxMessage;
std::vector<void*> refresh;
bool fail=false;
bool missingTxi=false;               // the TXI load finds no .txi and makes no font info
int rescaled=0;                      // KmrpFontMetricsLoadedK1 calls
bool glyphless=false;                // the TXI read has no upper-left coordinates
int infoDestroyed=0;                 // ~CAurFontInfo (0x420610) calls
void* fontInfo=nullptr;              // fnt_console's CAurFontInfo, the object every font reads
bool held=false;
std::map<void*,float> textColours;    // by CSWGuiTextParams::SetColor alone, as the engine's text
std::map<unsigned,void*> functions;
std::map<std::uintptr_t,std::array<unsigned char,65536>> pages;
const char* tags[]={"LBL_TITLE","SLI_GAMMA","LBL_GAMMA","LB_DESC","BTN_DEFAULT","BTN_BACK","BTN_RESOLUTION","BTN_ADVANCED","CB_SHADOWS"};
const int ids[]={0,1,2,3,4,5,6,13,9};

void* __fastcall DummyDtor(void* self,void*,unsigned) {
    captions.erase(static_cast<char*>(self)+0xE8);
    captions.erase(static_cast<char*>(self)+0x16C);
    assert(sizes.erase(self));std::free(self);return self;
}
void __fastcall SetRect(void* self,void*,const Rect* r){At<Rect>(self,4)=*r;}
void* Ctor(void* self,std::uintptr_t v) {
    At<std::uintptr_t>(self,0)=v;At<unsigned>(self,0x44)=0x0A;return self;
}
void* __fastcall ButtonCtor(void* self,void*){return Ctor(self,ButtonTable);}
void* __fastcall LabelCtor(void* self,void*){return Ctor(self,0x73E5B8);}
void* __fastcall ChoiceCtor(void* self,void*){return Ctor(self,0x758258);}
void* __fastcall SliderCtor(void* self,void*){return Ctor(self,0x73E9D0);}
void* __cdecl Allocate(unsigned n){void* p=std::calloc(1,n);assert(p);sizes[p]=n;return p;}
void __cdecl Free(void* p){assert(sizes.erase(p));std::free(p);}
void __fastcall String(void* p,void*,const char* value){At<char*>(p,0)=_strdup(value);}
void __fastcall FreeString(void* p,void*){std::free(At<void*>(p,0));}
void __fastcall Caption(void* p,void*,void* s){captions[p]=At<char*>(s,0);}
int fontSelections=0;
void __fastcall SetFont(void* mockSelf,void*,const char* base) {
    // SetBaseFont calls GetUpdatedFontName, which appends a resolution/user
    // suffix. A resource name already ending in that suffix requests a missing
    // atlas (the original crash used fnt_d16x16bb).
    const std::set<std::string> bases={"fnt_d16x16","dialogfont16x16","dialogfont10x10","fnt_console"};
    assert(bases.count(base));
    for(char suffix : {'a','b'}) {
        const std::string resolved=std::string(base)+suffix;
        assert(bases.count(base)); // canonical bases resolve via the native a/b policy (console is exempt)
    }
    ++fontSelections;
}
void __fastcall Clone(void* p,void*,const Rect* r,void* proto){At<Rect>(p,4)=*r;At<unsigned>(p,0x44)=At<unsigned>(proto,0x44);}
void __fastcall Add(void* panel,void*,void* c) {
    const int n=At<int>(panel,0x24);
    At<void**>(panel,0x20)[n]=c;At<int>(panel,0x24)=n+1;At<void*>(c,0x34)=panel;
}
void __fastcall BindControl(void* p,void*,void* c,void* name,int filed) {
    assert(!filed);
    auto at=controls[source].find(At<char*>(name,0));
    if(at==controls[source].end())return;
    At<Rect>(c,4)=At<Rect>(at->second,4);At<int>(c,0x50)=At<int>(at->second,0x50);
}
void* __fastcall PanelCtor(void* p,void*,void* m) {
    At<void*>(p,0x18)=m;At<void**>(p,0x20)=new void*[512]{};At<int>(p,0x24)=14;return p;
}
void __fastcall PanelDtor(void* p,void*) {
    KmrpTextOptionsDestroyedK1(p);delete[] At<void**>(p,0x20);controls.erase(p);
}
void __fastcall Start(void* p,void*,void*){At<void*>(p,0x2C)=p;}
void __fastcall Release(void* p,void*){At<void*>(p,0x2C)=nullptr;}
void __fastcall AddEvent(void* mockSelf,void*,int,void*,void*){}
void __fastcall SetFocus(void* p,void*,void* c,int){At<void*>(p,0x1C)=c;}
int __fastcall Exists(void* mockSelf,void*,void* p){return active.count(p)?1:0;}
int __fastcall Remove(void* mockSelf,void*,void* p){return active.erase(p)?1:0;}
void __fastcall AddPanel(void* mockSelf,void*,void* p,int mode,int){active.insert(p);if(p==warningBox){++boxesShown;boxMode=mode;}}
void __fastcall SetSelected(void* self,void*,unsigned selected){At<unsigned>(self,0x1C8)=(At<unsigned>(self,0x1C8)&~1u)|(selected&1);}
void __fastcall SetMax(void* s,void*,int n){At<int>(s,0x70)=n;}
void __fastcall SetValue(void* s,void*,int n){At<int>(s,0x74)=n;}
void __fastcall Reset(void* self,void*){++resets;At<unsigned>(self,0x58)=0;At<void*>(self,0x40)=nullptr;At<unsigned char>(self,0xE0)=0;At<unsigned char>(self,0xE6)=0;}
void __fastcall DestroyInfo(void*,void*){++infoDestroyed;}
// The engine's TXI load (CAurTextureBasic::Init, 0x00422AF0). With the texture's
// TXI-loaded flag (+0xE6) set it parses its stored TXI into +0x38 as it is: never a new
// object, so a null there is the crash seen in game (ParseField on a null this,
// 2026-12-06), and no coordinates, so a new object is left with none (all text gone,
// also seen). With the flag clear (after Reset) a null +0x38 gets a new object first,
// and a missing .txi, or one with no glyphs, has it destroyed, freed and +0x38 set to 0.
// Either way the flag is set at the end. A parse of a TXI found writes its load's
// number in the first int and the glyph count at +0x1C.
void __fastcall Load(void* self,void*,const char*){
    ++loads;
    void* info=At<void*>(self,0x38);
    if(At<unsigned char>(self,0xE6)){
        assert(info && "TXI parsed into a null CAurFontInfo");
        assert(At<int>(info,0x1C)>0 && "a stored TXI cannot give coordinates");
        return;
    }
    At<unsigned char>(self,0xE6)=1;
    if(!info){info=Allocate(0x30);At<void*>(self,0x38)=info;}
    if(missingTxi||glyphless){DestroyInfo(info,nullptr);Free(info);At<void*>(self,0x38)=nullptr;return;}
    At<int>(info,0)=loads;At<int>(info,0x1C)=1;
}
void __fastcall Image(void* self,void*){++images;At<unsigned char>(self,0xE0)=1;}
void __fastcall Enqueue(void* self,void*,void* texture) {
    assert(self==Native(0x7A4770));refresh.push_back(texture);
}
void __cdecl BuildAll() {
    for(void* texture:refresh) {
        if(!At<unsigned char>(texture,0xE0))Image(texture,nullptr);
        At<unsigned>(texture,0x58)=++builds;
        At<unsigned>(texture,0xFC)=builds;
        At<void*>(texture,0x40)=static_cast<char*>(texture)+0xFC;
    }
    refresh.clear();
}
// The game's message box, as far as the page uses it.
struct Text2 {const char* text;unsigned size;};
void* __fastcall BoxCtor(void* self,void*,void* manager) {
    ++boxesMade;At<std::uintptr_t>(self,0)=0x74FDB0;At<void*>(self,0x18)=manager;
    // As FixMessageLabel leaves them, each as snug as its caption, one under the other.
    At<Rect>(self,4)=Rect{740,600,420,240};
    for(unsigned at:{0x2F4u,0x4B8u})At<std::uintptr_t>(static_cast<char*>(self)+at,0)=0x73E658;
    At<Rect>(static_cast<char*>(self)+0x2F4,4)=Rect{160,100,100,46};
    At<Rect>(static_cast<char*>(self)+0x4B8,4)=Rect{100,150,220,46};
    return self;
}
void __fastcall SetColour(void* params,void*,const float* rgb) {textColours[params]=rgb[0];}
void __fastcall BoxCancel(void* self,void*,int allow) {cancelAllowed=allow;At<unsigned>(self,0x64)=(At<unsigned>(self,0x64)&~2u)|(allow?2u:0u);}
void __fastcall BoxMessage(void*,void*,Text2 message) {boxMessage=message.text?message.text:"";std::free(const_cast<char*>(message.text));}
void Jump(unsigned at,void* to) {
    functions[at]=to;
}
void Setup() {
    for(auto v:{0x73E010,0x73E658,0x73E5B8,0x73E9D0,0x758258}) {
        auto table=static_cast<void**>(Native(v));table[0]=reinterpret_cast<void*>(&DummyDtor);table[1]=reinterpret_cast<void*>(&SetRect);
    }
#define MAP(address,name) Jump(address,reinterpret_cast<void*>(&name))
    MAP(0x6FA7E6,Allocate);MAP(0x6FA390,Free);MAP(0x41C0F0,ButtonCtor);MAP(0x41ACD0,LabelCtor);MAP(0x41BAA0,SliderCtor);
    MAP(0x418D80,Clone);MAP(0x40B9A0,Add);MAP(0x5E5A90,String);MAP(0x5E5C20,FreeString);MAP(0x415E00,Caption);
    MAP(0x40B930,BindControl);MAP(0x40B570,PanelCtor);MAP(0x40CF70,PanelDtor);MAP(0x40A680,Start);MAP(0x40B8F0,Release);
    MAP(0x41AB20,AddEvent);MAP(0x40A630,SetFocus);MAP(0x40BD70,Exists);MAP(0x40C830,Remove);MAP(0x40BC70,AddPanel);
    MAP(0x6E00D0,ChoiceCtor);MAP(0x685540,SetSelected);
    MAP(0x417EC0,SetMax);MAP(0x417EE0,SetValue);MAP(0x415DD0,SetFont);
    MAP(0x420670,Reset);MAP(0x422AF0,Load);MAP(0x420610,DestroyInfo);MAP(0x41FA30,Image);
    MAP(0x46BD10,Enqueue);MAP(0x4217F0,BuildAll);
    MAP(0x626DF0,BoxCtor);MAP(0x627130,BoxCancel);MAP(0x414E10,SetColour);
    {
        auto table=static_cast<void**>(Native(0x74FDB0));table[0]=reinterpret_cast<void*>(&DummyDtor);
        table[0x70/4]=reinterpret_cast<void*>(&BoxMessage);
    }
#undef MAP
    auto texture=static_cast<char*>(std::calloc(1,0x100));fontInfo=std::calloc(1,0x30);At<void*>(texture,0x38)=fontInfo;
    strcpy_s(texture+0x98,16,"fnt_console");At<unsigned>(texture,0x58)=At<unsigned>(texture,0xE8)=99;
    auto normal=static_cast<char*>(std::calloc(1,0x100));At<void*>(normal,0x38)=normal;
    strcpy_s(normal+0x98,16,"NormCubeMap");
    auto textures=new void*[2]{texture,normal};*static_cast<void***>(Native(0x7A4798))=textures;*static_cast<int*>(Native(0x7A479C))=2;
}
void CleanupFonts() {
    auto textures=*static_cast<void***>(Native(0x7A4798));std::free(textures[0]);std::free(textures[1]);delete[] textures;std::free(fontInfo);
}
}

void* KmrpTextOptionsTestFunction(unsigned address){assert(Mock::functions.count(address));return Mock::functions.at(address);}
void* KmrpTextOptionsTestAddress(std::uintptr_t address){
    if(address<0x400000 || address>=0x800000)return reinterpret_cast<void*>(address);
    const auto page=address&~std::uintptr_t(65535);return Mock::pages[page].data()+(address-page);
}
bool KmrpTextOptionsTestConfirmHeld(){return Mock::held;}
bool KmrpHudOptionsOpenK1(){return false;}

void* KmrpRuntimeControlByTagK1(void* p,const char* tag){
    const auto at=Mock::controls[p].find(tag);return at==Mock::controls[p].end()?nullptr:at->second;
}
std::vector<void*> KmrpRuntimePanelsK1(const char*) {
    std::vector<void*> result;for(auto& p:Mock::controls)result.push_back(p.first);return result;
}
void KmrpReflowTextK1(){++Mock::reflows;}
bool KmrpRuntimeIsFontK1(const char* name){return !_stricmp(name,"fnt_console");}
extern "C" void __cdecl KmrpFontMetricsLoadedK1(void*){++Mock::rescaled;}
static void* captionFollows=nullptr,*captionLeads=nullptr;
void KmrpTextLayoutCaptionLikeK1(void* control,void* like){captionFollows=control;captionLeads=like;}
std::uint64_t KmrpRuntimeOverrideFontSetK1(){return Mock::moddedSet;}
bool KmrpRuntimeApplyTextPreferencesK1(){++Mock::applies;if(Mock::fail){Mock::fail=false;return false;}return true;}
// The Icon Size slider (issue 80): applied and counted.
int iconApplies=0;
bool KmrpRuntimeApplyIconSizeK1(){++iconApplies;return true;}

int main(int argc,char** argv) {
    assert(argc==2);Mock::Setup();initialized=true;
    std::ifstream input(argv[1]);assert(input);std::string name;unsigned cases=0;
    while(input>>name) {
        char manager[128]{};
        void* owner=Mock::Allocate(0x64);Mock::PanelCtor(owner,nullptr,manager);At<std::uintptr_t>(owner,0)=GraphicsTable;
        Mock::source=owner;Mock::active.insert(owner);
        for(unsigned i=0;i<9;++i) {
            Rect r{};input>>r.left>>r.top>>r.width>>r.height;assert(input);
            void* c=Mock::Allocate(0x300);Mock::Ctor(c,i==8?0x758258:i==1?0x73E9D0:i>=4?ButtonTable:0x73E5B8);
            At<Rect>(c,4)=r;At<int>(c,0x50)=Mock::ids[i];At<void*>(c,0x34)=owner;
            At<void**>(owner,0x20)[Mock::ids[i]]=c;Mock::controls[owner][Mock::tags[i]]=c;
            if(i==3)At<int>(c,0x110)=(std::max)(1,r.width*86/1381);   // LB_DESC's scrollbar, as at 3440x1440
        }
        sizing=requestedSizing=Sizes{};style=requestedStyle=HdOriginal;dirty=false;blockReopen=false;releasedFrames=2;
        // Every other fixture with a font in Override: Modded Font's row shown (2026-11-08).
        moddedOffered=(cases%2)==1;moddedSet=moddedOffered?0xABCDull:0;
        iconSize=requestedIcon=KMRP_ICON_DEFAULT;iconApplies=0;
        auto adv=Mock::controls[owner]["BTN_ADVANCED"];auto above=Mock::controls[owner]["BTN_RESOLUTION"];
        At<void*>(adv,0x5C)=above;At<void*>(above,0x64)=adv;At<unsigned>(adv,0x44)|=4;
        KmrpTextOptionsFrameK1(manager);assert(entries[owner].button);
        void* entry=entries[owner].button;const Rect expected=KmrpTextOptions::Entry(At<Rect>(adv,4));
        assert(!std::memcmp(&At<Rect>(entry,4),&expected,sizeof expected));assert(At<int>(owner,0x24)==15);
        assert(At<void*>(adv,0x5C)==entry && At<void*>(above,0x64)==entry);
        At<unsigned>(adv,0x44)&=~4u;KmrpTextOptionsFrameK1(manager);assert(!(At<unsigned>(entry,0x44)&4));
        Mock::held=true;Open(owner,nullptr,nullptr);KmrpTextOptionsFrameK1(manager);assert(current && sliders[0] && fontChoices[1] && (fontChoices[2]!=nullptr)==moddedOffered);
        // The right-hand column inside the frame round the list, as far from it on the
        // right as on the left, clear of the scrollbar's strip (since 2026-10-19).
        {
            void* list=Mock::controls[owner]["LB_DESC"];
            const Rect at=At<Rect>(list,4);const int bar=At<int>(list,0x110);
            const int frameLeft=at.left-(bar*23+43)/86, frameRight=at.left+at.width-bar-(bar*13+43)/86;
            std::vector<void*> column(std::begin(fontChoices),std::end(fontChoices));
            column.insert(column.end(),std::begin(previews),std::end(previews));
            for(void* c:column) {
                if(!c)continue;   // Modded Font's row, when not offered
                const Rect r=At<Rect>(c,4);
                assert(r.left-frameLeft>0 && r.left-frameLeft==frameRight-(r.left+r.width));
            }
            // The icon size's three icons (issue 80) inside the frame, under the text
            // previews and inside the list, with no caption of the template's.
            const Rect lastText=At<Rect>(previews[TextGroupCount-1],4);
            for(void* icon:iconPreviews) {
                const Rect r=At<Rect>(icon,4);
                assert(r.left>frameLeft && r.left+r.width<frameRight);
                assert(r.width==r.height && r.width>0 && r.top>=lastText.top+lastText.height && r.top+r.height<=at.top+at.height);
                assert(Mock::captions[static_cast<char*>(icon)+0xE8].empty());
            }
        }
        assert(At<int>(sliders[0],0x74)==(Default-Minimum)/Step && At<int>(sliders[0],0x70)==SliderMaximum);
        assert(Mock::captions[static_cast<char*>(sizeLabels[0])+0xE8]=="Menus & Replies: 50%");
        // Two fonts since 2026-10-31: the old HD font is gone.
        assert(Mock::captions[static_cast<char*>(fontChoices[ChoiceOf(HdOriginal)])+0x16C]=="HD Font");
        assert(Mock::captions[static_cast<char*>(fontChoices[ChoiceOf(Original)])+0x16C]=="Original Font");
        auto selected=[](int wanted){
            int count=0;for(int i=0;i<FontChoiceCount;++i){
                if(!fontChoices[i])continue;
                assert(At<int>(fontChoices[i],0x1C4)==-1);
                const bool on=(At<unsigned>(fontChoices[i],0x1C8)&1)!=0;
                assert(on==(FontChoices[i]==wanted));count+=on;
            }assert(count==1);
        };
        selected(HdOriginal);
        if(moddedOffered) {
            assert(Mock::captions[static_cast<char*>(fontChoices[ChoiceOf(Modded)])+0x16C]=="Modded Font");
            // Third, under HD Font, and the previews under it.
            const Rect hd=At<Rect>(fontChoices[ChoiceOf(HdOriginal)],4),modded=At<Rect>(fontChoices[ChoiceOf(Modded)],4);
            assert(modded.top>hd.top+hd.height-1 && At<Rect>(previews[0],4).top>=modded.top+modded.height);
            // Up and down round the three.
            assert(At<void*>(fontChoices[0],0x5C)==fontChoices[2] && At<void*>(fontChoices[2],0x64)==fontChoices[0]);
            assert(At<void*>(fontChoices[1],0x64)==fontChoices[2] && At<void*>(fontChoices[2],0x60)==linkSizes);
        } else {
            assert(At<void*>(fontChoices[0],0x5C)==fontChoices[1] && At<void*>(fontChoices[1],0x64)==fontChoices[0]);
        }
        assert(owned.size()==28u+(moddedOffered?1u:0u));   // and the Icon Size caption, slider and three icon previews   // with the glyphs beside Default's and Close's captions
        // "Link Text Sizes" at the top of the left column, the slider pairs under it, the
        // last above Default (since 2026-10-19; the link was under the pairs).
        {
            const auto link=At<Rect>(linkSizes,4);
            assert(link.top==At<Rect>(Mock::controls[owner]["LBL_GAMMA"],4).top);
            assert(link.top+link.height<=At<Rect>(sizeLabels[0],4).top);
        }
        for(int i=0;i<TextGroupCount;++i) {
            const auto label=At<Rect>(sizeLabels[i],4), track=At<Rect>(sliders[i],4);
            assert(label.left==track.left && label.width==track.width);
            assert(label.top+label.height<=track.top);
            assert(track.top+track.height<=At<Rect>(i+1<TextGroupCount?sizeLabels[i+1]:iconLabel,4).top);
        }
        {   // The icon size's pair: the left column's fifth, above Default (issue 80).
            const auto label=At<Rect>(iconLabel,4), track=At<Rect>(iconSlider,4);
            assert(label.left==track.left && label.width==track.width && label.top+label.height<=track.top);
            assert(track.top+track.height<=At<Rect>(Mock::controls[owner]["BTN_DEFAULT"],4).top);
        }
        // The page opens on the link; right from it is the font chosen; the sliders lead
        // nowhere left or right (their own left and right move them); Default and Close are
        // reached by no pad link from the link, the sliders or the fonts.
        assert(At<void*>(current,0x1C)==linkSizes);
        assert(At<void*>(linkSizes,0x68)==fontChoices[ChoiceOf(HdOriginal)] && At<void*>(linkSizes,0x60)==fontChoices[ChoiceOf(HdOriginal)]);
        assert(At<void*>(linkSizes,0x64)==sliders[0] && At<void*>(linkSizes,0x5C)==iconSlider);
        for(void* slider:sliders)assert(!At<void*>(slider,0x60) && !At<void*>(slider,0x68));
        assert(!At<void*>(iconSlider,0x60) && !At<void*>(iconSlider,0x68));
        assert(At<void*>(iconSlider,0x5C)==sliders[TextGroupCount-1] && At<void*>(iconSlider,0x64)==linkSizes);
        {
            std::vector<void*> reachable{linkSizes};
            for(void* c:sliders)reachable.push_back(c);
            for(void* c:fontChoices)if(c)reachable.push_back(c);
            reachable.push_back(iconSlider);   // the left column's fifth slider
            for(void* c:reachable)for(unsigned at:{0x5Cu,0x60u,0x64u,0x68u}) {
                void* to=At<void*>(c,at);
                assert(to==nullptr || std::find(reachable.begin(),reachable.end(),to)!=reachable.end());
            }
        }
        // Y restores the defaults and B closes wherever the focus is (Input).
        assert(table[15]==reinterpret_cast<std::uintptr_t>(&Input));
        assert((At<unsigned>(linkSizes,0x1C8)&1) && At<int>(linkSizes,0x1C4)==-1);
        std::set<int> ids;
        for(void* c:owned){assert(ids.insert(At<int>(c,0x50)).second);assert(At<void**>(current,0x20)[At<int>(c,0x50)]==c);}
        // Ignore the confirm that opened the page, then accept subsequent presses.
        SelectOriginal(current,nullptr,nullptr);Back(current,nullptr,nullptr);
        assert(!dirty && !(At<unsigned>(current,0x44)&0x400));
        Mock::held=false;KmrpTextOptionsFrameK1(manager);assert(!Armed());
        KmrpTextOptionsFrameK1(manager);assert(Armed());
        Mock::held=true;At<int>(sliders[0],0x74)=0;KmrpTextOptionsFrameK1(manager);assert(sizing.values[Menus]==Minimum);
        for(int value:sizing.values)assert(value==Minimum);
        // Each slider works independently; re-linking matches the last changed group.
        const int beforeLinkLoads=Mock::loads;
        ToggleLink(current,nullptr,nullptr);KmrpTextOptionsFrameK1(manager);assert(!sizing.linked && Mock::loads==beforeLinkLoads);
        for(int i=0;i<TextGroupCount;++i) {
            At<int>(sliders[i],0x74)=(40+i*5-Minimum)/Step;KmrpTextOptionsFrameK1(manager);
            assert(sizing.values[i]==40+i*5);
        }
        assert(KmrpTextSizeForFontK1("dialogfont16x16b")==40);
        assert(KmrpTextSizeForFontK1("fnt_d16x16b")==45);
        assert(KmrpTextSizeForFontK1("dialogfont10x10b")==50);
        assert(KmrpTextSizeForFontK1("fnt_console")==55);
        // A click is acted on once: the second call of the same press (the pad's A
        // reaches the handler going down and coming up) is ignored until the confirm
        // button has been released for two frames.
        ToggleLink(current,nullptr,nullptr);KmrpTextOptionsFrameK1(manager);assert(!sizing.linked);
        Mock::held=false;KmrpTextOptionsFrameK1(manager);KmrpTextOptionsFrameK1(manager);
        ToggleLink(current,nullptr,nullptr);KmrpTextOptionsFrameK1(manager);assert(sizing.linked);
        Mock::held=true;
        for(int value:sizing.values)assert(value==55);
        At<int>(sliders[Body],0x74)=0;KmrpTextOptionsFrameK1(manager);
        for(int value:sizing.values)assert(value==Minimum);
        // Every percentage is reachable without snapping, with native one-position
        // moves in either direction and the other linked sliders synchronized.
        for(int value=Minimum;cases==0 && value<=Maximum;++value) {
            At<int>(sliders[Menus],0x74)=value-Minimum;KmrpTextOptionsFrameK1(manager);
            for(int group=0;group<TextGroupCount;++group) {
                assert(sizing.values[group]==value);
                assert(At<int>(sliders[group],0x74)==value-Minimum);
            }
        }
        At<int>(sliders[Hud],0x74)=SliderMaximum;KmrpTextOptionsFrameK1(manager);
        --At<int>(sliders[Hud],0x74);KmrpTextOptionsFrameK1(manager);
        for(int value:sizing.values)assert(value==Maximum-1);
        // Between clicks the confirm button is let go for two frames, as a player does:
        // a click is acted on once (the second call of the same press is ignored).
        const auto release=[&]{const bool was=Mock::held;Mock::held=false;KmrpTextOptionsFrameK1(manager);KmrpTextOptionsFrameK1(manager);Mock::held=was;};
        release();
        const int resetBefore=Mock::resets;const int buildBefore=Mock::builds;
        SelectOriginal(current,nullptr,nullptr);KmrpTextOptionsFrameK1(manager);assert(style==Original);
        auto texture=(*static_cast<void***>(Native(0x7A4798)))[0];
        assert(At<unsigned>(texture,0x58)!=0 && At<void*>(texture,0x40)!=nullptr);
        assert(Mock::resets==resetBefore+1 && Mock::builds==buildBefore+1 && Mock::refresh.empty());
        // The font info every font reads stays the same object, holding the newest TXI,
        // and the fresh object the load made is destroyed and freed (crash audit C-07).
        assert(At<void*>(texture,0x38)==Mock::fontInfo && At<int>(Mock::fontInfo,0)==Mock::loads);
        {
            // A TXI that cannot be read leaves the fonts' object as it was, never freed;
            // the load frees only the object it was given.
            const int stamp=At<int>(Mock::fontInfo,0),loadsBefore=Mock::loads,destroyed=Mock::infoDestroyed;
            Mock::missingTxi=true;
            At<unsigned char>(texture,0xE6)=0;
            --At<int>(sliders[Hud],0x74);KmrpTextOptionsFrameK1(manager);
            assert(Mock::loads>loadsBefore && At<void*>(texture,0x38)==Mock::fontInfo);
            assert(At<int>(Mock::fontInfo,0)==stamp && Mock::infoDestroyed==destroyed+1);
            Mock::missingTxi=false;
            At<unsigned char>(texture,0xE6)=0;
            ++At<int>(sliders[Hud],0x74);KmrpTextOptionsFrameK1(manager);
            assert(At<void*>(texture,0x38)==Mock::fontInfo && At<int>(Mock::fontInfo,0)==Mock::loads);
            assert(Mock::infoDestroyed==destroyed+2);
        }
        {
            // A TXI with no glyphs: the same, the load frees what it was given.
            const int stamp=At<int>(Mock::fontInfo,0),destroyed=Mock::infoDestroyed;
            Mock::glyphless=true;
            At<unsigned char>(texture,0xE6)=0;
            --At<int>(sliders[Hud],0x74);KmrpTextOptionsFrameK1(manager);
            assert(At<void*>(texture,0x38)==Mock::fontInfo && At<int>(Mock::fontInfo,0)==stamp);
            assert(Mock::infoDestroyed==destroyed+1);
            Mock::glyphless=false;
            At<unsigned char>(texture,0xE6)=0;
            ++At<int>(sliders[Hud],0x74);KmrpTextOptionsFrameK1(manager);
            assert(At<int>(Mock::fontInfo,0)==Mock::loads);
        }
        {
            // A change of size alone leaves the textures loaded (flag set): no load at all,
            // which could only parse into the object as it is and give no coordinates; the
            // measures are scaled by KMRP's hook and the fonts' object, glyphs and all, is
            // left as it was, across several steps up and down.
            assert(At<unsigned char>(texture,0xE6));
            const int stamp=At<int>(Mock::fontInfo,0),destroyed=Mock::infoDestroyed;
            for(int step=0;step<4;++step){
                const int loadsBefore=Mock::loads,rescaledBefore=Mock::rescaled;
                At<int>(sliders[Hud],0x74)+=step%2?1:-1;KmrpTextOptionsFrameK1(manager);
                assert(Mock::loads==loadsBefore && Mock::rescaled==rescaledBefore+1);
                assert(At<void*>(texture,0x38)==Mock::fontInfo && At<int>(Mock::fontInfo,0)==stamp);
                assert(At<int>(Mock::fontInfo,0x1C)==1 && Mock::infoDestroyed==destroyed);
            }
        }
        selected(Original);
        release();SelectOriginal(current,nullptr,nullptr);KmrpTextOptionsFrameK1(manager);assert(style==Original);selected(Original);
        release();const int sameBuild=Mock::builds;
        SelectOriginal(current,nullptr,nullptr);KmrpTextOptionsFrameK1(manager);assert(Mock::builds==sameBuild);selected(Original);
        release();SelectHdOriginal(current,nullptr,nullptr);KmrpTextOptionsFrameK1(manager);assert(style==HdOriginal);selected(HdOriginal);
        // Modded Font: chosen like the others while offered, and does nothing when not.
        release();SelectModded(current,nullptr,nullptr);KmrpTextOptionsFrameK1(manager);
        assert(style==(moddedOffered?Modded:HdOriginal));selected(style);
        if(moddedOffered) {
            assert(At<void*>(linkSizes,0x68)==fontChoices[ChoiceOf(Modded)]);
            release();SelectHdOriginal(current,nullptr,nullptr);KmrpTextOptionsFrameK1(manager);assert(style==HdOriginal);selected(HdOriginal);
        }
        // Save (the maintainer, 2026-11-01): greyed until something differs from what is saved,
        // "Saving..." while the fonts are made, greyed again; nothing made or written before it,
        // and a warning on closing without it.
        {
            const auto frame=[&]{KmrpTextOptionsFrameK1(manager);};
            const auto slide=[&](int position){At<int>(sliders[Menus],0x74)=position;frame();};
            const auto caption=[&]{return Mock::captions[static_cast<char*>(saveButton)+0x16C];};
            const auto greyed=[&]{return Mock::textColours[static_cast<char*>(saveButton)+0x16C]==saveCaption[0]*SaveDimmed && At<float>(saveButton,FrameColour)==saveFrame[0]*SaveDimmed;};
            const auto closing=[&]{return (At<unsigned>(current,0x44)&0x400u)!=0;};
            const auto keepOpen=[&]{At<unsigned>(current,0x44)&=~0x700u;};
            // The mock's buttons have no colours of their own to dim.
            saveCaption[0]=saveFrame[0]=1.0f;shownSaveState=-1;
            saved=Settings{sizing,style,iconSize};fitted=sizing;saved.sizing=requestedSizing;frame();
            assert(!Unsaved() && greyed() && caption()=="Save");
            assert(captionFollows==saveButton && captionLeads==defaultsButton);   // on Default's line
            // Three of one width in a row, inside the two ends the game has, at every size.
            const Rect left=At<Rect>(defaultsButton,4),middle=At<Rect>(saveButton,4),right=At<Rect>(backButton,4);
            assert(left.width==middle.width && middle.width==right.width);
            assert(left.left+left.width<middle.left && middle.left+middle.width<right.left);
            if(cases==0) {
            // Greyed, pressing it does nothing, by the mouse or the pad's X.
            release();SaveClicked(nullptr,nullptr,nullptr);frame();assert(!saveFrames);
            Input(current,nullptr,0x29,1);assert(!saveFrames);
            release();
            // A change: shown at once by the metrics alone, and nothing else happens.
            const int applied=Mock::applies,reset=Mock::resets,built=Mock::builds,loaded=Mock::loads;
            const int rescaled=Mock::rescaled;
            slide(10);
            // The fonts are loaded already, so their measures are scaled, not loaded again.
            assert(sizing.values[Menus]==Minimum+10 && Mock::rescaled>rescaled && Mock::loads==loaded);
            assert(Unsaved() && !greyed());
            for(int i=0;i<600;++i)frame();
            assert(Mock::applies==applied && Mock::resets==reset);          // however long it waits
            // Save, by the pad's X: Saving is on screen for a frame before the work holds it up.
            Input(current,nullptr,0x29,1);frame();
            assert(caption()=="Saving..." && greyed() && Mock::applies==applied);
            frame();
            assert(Mock::applies==applied+1 && Mock::resets==reset+1 && Mock::builds==built+1);
            assert(!Unsaved() && greyed() && caption()=="Save" && !closing());
            assert(saved.sizing.values==sizing.values && fitted.values==sizing.values);
            // Saved, closing asks nothing.
            release();Back(current,nullptr,nullptr);assert(closing() && !Mock::boxesShown);keepOpen();
            // Unsaved, closing asks, and the page stays. Save is the first button, what A
            // presses, and B answers Don't Save.
            release();slide(11);const int makes=Mock::applies;
            Back(current,nullptr,nullptr);
            assert(!closing() && Mock::boxesShown==1 && Mock::boxesMade==1 && Mock::boxMode==1 && Mock::cancelAllowed==1);
            assert(Mock::boxMessage=="You have unsaved changes.");
            assert(Mock::captions[static_cast<char*>(warningBox)+BoxOk+0x16C]=="Save");
            assert(Mock::captions[static_cast<char*>(warningBox)+BoxCancel+0x16C]=="Don't Save");
            assert(At<void*>(warningBox,BoxCallback)==reinterpret_cast<void*>(&WarningClosed));
            // Save is what the box focuses, and A presses, not Don't Save.
            assert(At<int>(warningBox,BoxForceOk)==1);
            {
                const Rect first=At<Rect>(static_cast<char*>(warningBox)+BoxOk,4),second=At<Rect>(static_cast<char*>(warningBox)+BoxCancel,4);
                assert(first.width==220+46 && second.width==first.width);   // half a line at each end
                assert(first.left==(420-first.width)/2 && second.left==first.left);
                assert(first.top==100 && second.top==150);                  // no higher or lower
                assert(first.left>=46+46/4);                                // the pad's A fits beside them
            }
            // Don't Save: as it was saved, nothing fitted, as the atlases already are, and closed.
            At<unsigned>(warningBox,BoxFlags)&=~1u;WarningClosed(warningBox,nullptr,nullptr);frame();
            assert(sizing.values==saved.sizing.values && !Unsaved() && Mock::applies==makes && closing());
            assert(At<int>(sliders[Menus],0x74)==10);
            keepOpen();release();
            // Save in the box: saved, then closed.
            slide(12);Back(current,nullptr,nullptr);assert(Mock::boxesShown==2 && Mock::boxesMade==1 && !closing());
            At<unsigned>(warningBox,BoxFlags)|=1u;WarningClosed(warningBox,nullptr,nullptr);
            frame();assert(!closing());frame();
            assert(saved.sizing.values[Menus]==Minimum+12 && !Unsaved() && closing());
            keepOpen();release();
            // It cannot be closed while it saves.
            slide(13);Input(current,nullptr,0x29,1);Input(current,nullptr,0x28,1);
            assert(!closing() && Mock::boxesShown==2);
            frame();frame();assert(!Unsaved());release();
            // A failed fit stays unsaved, open, and says so, even when asked to close after it.
            slide(14);Back(current,nullptr,nullptr);
            At<unsigned>(warningBox,BoxFlags)|=1u;WarningClosed(warningBox,nullptr,nullptr);
            Mock::fail=true;const int failing=Mock::applies;frame();frame();
            assert(Mock::applies==failing+1 && Unsaved() && !closing() && !greyed() && !Mock::fail);
            for(int i=0;i<60;++i)frame();assert(Mock::applies==failing+1);  // not tried again by itself
            Input(current,nullptr,0x29,1);frame();frame();assert(!Unsaved());release();
            // A font is shown as it is chosen, as a choice needs to be, and is only kept by Save.
            const int fontApplied=Mock::applies;
            SelectOriginal(current,nullptr,nullptr);frame();
            assert(style==Original && Unsaved() && Mock::applies==fontApplied+1);
            release();Back(current,nullptr,nullptr);
            At<unsigned>(warningBox,BoxFlags)&=~1u;WarningClosed(warningBox,nullptr,nullptr);frame();
            assert(style==HdOriginal && !Unsaved() && closing());keepOpen();release();
            // Original Font's atlases are made at their drawn size too since 2026-12-08: Save
            // fits them as HD Font's (until then it kept its atlas, and Save only wrote).
            SelectOriginal(current,nullptr,nullptr);frame();release();
            Input(current,nullptr,0x29,1);frame();frame();assert(!Unsaved());
            const int original=Mock::applies;slide(15);Input(current,nullptr,0x29,1);frame();frame();
            assert(Mock::applies==original+1 && !Unsaved());
            // The icon slider and the link count as changes too.
            At<int>(iconSlider,0x74)=3;frame();assert(Unsaved() && !greyed());
            Input(current,nullptr,0x29,1);frame();frame();assert(!Unsaved() && saved.icon==iconSize);
            release();ToggleLink(current,nullptr,nullptr);frame();assert(Unsaved());
            release();ToggleLink(current,nullptr,nullptr);frame();assert(!Unsaved() && greyed());
            release();SelectHdOriginal(current,nullptr,nullptr);frame();selected(HdOriginal);
            Input(current,nullptr,0x29,1);frame();frame();assert(!Unsaved());
            release();
            }
        }
        release();SelectOriginal(current,nullptr,nullptr);KmrpTextOptionsFrameK1(manager);selected(Original);
        release();ToggleLink(current,nullptr,nullptr);KmrpTextOptionsFrameK1(manager);assert(!sizing.linked);
        At<int>(sliders[Body],0x74)=(80-Minimum)/Step;KmrpTextOptionsFrameK1(manager);assert(sizing.values[Body]==80);
        // The Icon Size slider: caption, size and rows at once, while it is still held, and
        // on disk only by Save.
        const int iconsBefore=iconApplies;
        {wchar_t ini[MAX_PATH];assert(ConfigPath(ini) && WritePrivateProfileStringW(L"KMRP Text",L"IconSize",nullptr,ini));}
        Mock::held=true;At<int>(iconSlider,0x74)=(75-Minimum)/Step;KmrpTextOptionsFrameK1(manager);
        assert(Mock::captions[static_cast<char*>(iconLabel)+0xE8]=="Feat & Skill Icons: 75%");
        assert(KmrpIconSizePercentK1()==75 && iconApplies==iconsBefore+1);
        Mock::held=false;
        {wchar_t ini[MAX_PATH];assert(ConfigPath(ini) && GetPrivateProfileIntW(L"KMRP Text",L"IconSize",-1,ini)!=75);}
        Input(current,nullptr,0x29,1);KmrpTextOptionsFrameK1(manager);KmrpTextOptionsFrameK1(manager);
        {wchar_t ini[MAX_PATH];assert(ConfigPath(ini) && GetPrivateProfileIntW(L"KMRP Text",L"IconSize",-1,ini)==75);}
        Mock::held=false;KmrpTextOptionsFrameK1(manager);KmrpTextOptionsFrameK1(manager);
        Mock::held=true;KmrpTextOptionsFrameK1(manager);
        Defaults(current,nullptr,nullptr);KmrpTextOptionsFrameK1(manager);
        assert(sizing.values[Menus]==Default && style==HdOriginal && At<int>(sliders[0],0x74)==(Default-Minimum)/Step);selected(HdOriginal);
        for(int value:sizing.values)assert(value==Default);
        assert(sizing.linked && (At<unsigned>(linkSizes,0x1C8)&1));
        Input(current,nullptr,0x29,1);KmrpTextOptionsFrameK1(manager);KmrpTextOptionsFrameK1(manager);assert(!Unsaved());
        release();Mock::fail=true;SelectOriginal(current,nullptr,nullptr);KmrpTextOptionsFrameK1(manager);assert(style==HdOriginal && requestedStyle==HdOriginal);selected(HdOriginal);
        // Restoring the entry while A remains held must never reopen the modal.
        release();Mock::held=true;Back(current,nullptr,nullptr);
        assert((At<unsigned>(current,0x44)&0x700)==0x400);
        Destroy(current,nullptr,1);KmrpTextOptionsFrameK1(manager);
        Open(owner,nullptr,nullptr);assert(!pending && !current);
        KmrpTextOptionsFrameK1(manager);Open(owner,nullptr,nullptr);assert(!pending);
        Mock::held=false;KmrpTextOptionsFrameK1(manager);Open(owner,nullptr,nullptr);assert(!pending);
        KmrpTextOptionsFrameK1(manager);Open(owner,nullptr,nullptr);KmrpTextOptionsFrameK1(manager);assert(current);
        // Parent destruction while this modal exists must only queue its close.
        auto originals=Mock::controls[owner];KmrpTextOptionsDestroyedK1(owner);
        assert(!parent && (At<unsigned>(current,0x44)&0x700)==0x400);
        Destroy(current,nullptr,1);assert(!current && owned.empty());
        Mock::active.erase(owner);Mock::PanelDtor(owner,nullptr);
        for(auto c:originals)Mock::DummyDtor(c.second,nullptr,1);
        // All freed but the warning box, which is kept for the game's life, and there is one.
        Mock::Free(owner);assert(entries.empty() && Mock::sizes.size()==(warningBox?1u:0u) && Mock::boxesMade==1);++cases;
    }
    Mock::CleanupFonts();
    assert(Mock::fontSelections==2*TextGroupCount*cases);
    assert(cases>=66 && Mock::loads>0 && Mock::images>0 && Mock::reflows>0);
    Mock::moddedSet=0;moddedOffered=false;   // the ini checks below start with no font in Override
    wchar_t path[MAX_PATH];assert(ConfigPath(path));
    assert(GetPrivateProfileIntW(L"KMRP Text",L"Size",-1,path)==Default);
    assert(GetPrivateProfileIntW(L"KMRP Text",L"OriginalFont",-1,path)==1);
    assert(GetPrivateProfileIntW(L"KMRP Text",L"FontStyle",-1,path)==HdOriginal);
    // Existing two-style installs migrate, and all three explicit styles persist.
    assert(WritePrivateProfileStringW(L"KMRP Text",L"FontStyle",nullptr,path));
    assert(WritePrivateProfileStringW(L"KMRP Text",L"OriginalFont",L"1",path));
    for(const wchar_t* key:groupKeys)assert(WritePrivateProfileStringW(L"KMRP Text",key,nullptr,path));
    assert(WritePrivateProfileStringW(L"KMRP Text",L"LinkSizes",nullptr,path));
    assert(WritePrivateProfileStringW(L"KMRP Text",L"Size",L"85",path));
    sizing=Sizes{};initialized=false;assert(KmrpTextFontStyleK1()==HdOriginal);
    assert(WritePrivateProfileStringW(L"KMRP Text",L"OriginalFont",L"0",path));
    // The old HD font's saved choice is HD Font now (removed 2026-10-31).
    initialized=false;assert(KmrpTextFontStyleK1()==HdOriginal);
    assert(WritePrivateProfileStringW(L"KMRP Text",L"FontStyle",L"0",path));
    initialized=false;assert(KmrpTextFontStyleK1()==HdOriginal);
    assert(WritePrivateProfileStringW(L"KMRP Text",L"FontStyle",nullptr,path));
    // Nothing saved: the default, HD Original.
    assert(WritePrivateProfileStringW(L"KMRP Text",L"OriginalFont",nullptr,path));
    initialized=false;assert(KmrpTextFontStyleK1()==HdOriginal);
    for(int value:sizing.values)assert(value==85);
    assert(sizing.linked);
    sizing.values={{41,47,53,59}};sizing.linked=false;assert(Save());
    sizing=Sizes{};initialized=false;assert(KmrpTextSizePercentK1()==41);
    assert((!sizing.linked && sizing.values==std::array<int,TextGroupCount>{{41,47,53,59}}));
    sizing=Sizes{};assert(Save());
    for(int expected:{Original,HdOriginal}) {
        style=expected;assert(Save());initialized=false;
        assert(KmrpTextFontStyleK1()==expected && KmrpTextSizePercentK1()==Default);
    }
    // Modded Font (2026-11-08). No font in Override: a saved 3 is HD Font, nothing written.
    Mock::moddedSet=0;
    assert(WritePrivateProfileStringW(L"KMRP Text",L"ModdedFonts",nullptr,path));
    assert(WritePrivateProfileStringW(L"KMRP Text",L"FontStyle",L"3",path));
    initialized=false;assert(KmrpTextFontStyleK1()==HdOriginal && !moddedOffered);
    assert(GetPrivateProfileIntW(L"KMRP Text",L"FontStyle",-1,path)==3);
    // Fonts in Override not seen before: chosen by themselves, and saved with their set.
    assert(WritePrivateProfileStringW(L"KMRP Text",L"FontStyle",L"1",path));
    Mock::moddedSet=0x1234;initialized=false;assert(KmrpTextFontStyleK1()==Modded && moddedOffered);
    assert(GetPrivateProfileIntW(L"KMRP Text",L"FontStyle",-1,path)==Modded);
    wchar_t seen[32]{};GetPrivateProfileStringW(L"KMRP Text",L"ModdedFonts",L"",seen,32,path);
    assert(!std::wcscmp(seen,L"0000000000001234"));
    // The same fonts at the next start: Modded Font still.
    initialized=false;assert(KmrpTextFontStyleK1()==Modded);
    // Another font chosen and saved stays at the next start while the fonts are the same.
    for(int expected:{Original,HdOriginal}) {
        style=expected;assert(Save());initialized=false;
        assert(KmrpTextFontStyleK1()==expected);
    }
    // New fonts in Override choose Modded Font again.
    Mock::moddedSet=0x5678;initialized=false;assert(KmrpTextFontStyleK1()==Modded);
    GetPrivateProfileStringW(L"KMRP Text",L"ModdedFonts",L"",seen,32,path);
    assert(!std::wcscmp(seen,L"0000000000005678"));
    // Taken out of Override again: HD Font, the saved 3 kept for when they come back.
    Mock::moddedSet=0;initialized=false;assert(KmrpTextFontStyleK1()==HdOriginal);
    assert(GetPrivateProfileIntW(L"KMRP Text",L"FontStyle",-1,path)==Modded);
    Mock::moddedSet=0x5678;initialized=false;assert(KmrpTextFontStyleK1()==Modded);
    Mock::moddedSet=0;style=HdOriginal;assert(Save());
    assert(WritePrivateProfileStringW(L"KMRP Text",L"ModdedFonts",nullptr,path));
    initialized=false;assert(KmrpTextFontStyleK1()==HdOriginal);
    std::cout<<"PASS: "<<cases<<" native UI fixtures; cloned geometry/focus policy, unique IDs, navigation, 50% default, four independent/linked sliders, two exclusive fonts, three with Modded Font while Override has fonts (HD Font by default; the old HD font's saved choice read as HD Font; Modded Font chosen by itself for new fonts in Override, a later choice kept across starts), the Icon Size slider (caption, size and save at once, its pair in the left column, its icons on the right), defaults, failed-style rollback and parent/modal cleanup. ABI is mocked; game execution remains a separate check.\n";
}
