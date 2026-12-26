// Shared frame-space overlay, using the original sidebar artwork and game fonts.
#include "german_display.h"
#include "tactical_controls.h"
#include "android_shortcuts.h"
#include "gamedirs.h"
#include "sidebar.h"
#include "_convert.h"
#include "scenario.h"
#include "special.hh"
#include "movies.h"
#include "scheme.h"
#include "font.h"
#include "dialog.h"
#include "draw.h"
#include "shapeset.h"
#include <optional>
#include <memory>
#include "techno.h"
#include "house.h"
#ifdef __ANDROID__
#include "android_controls.h"
#include "route_toolbar.h"
#include "waypoint.h"
#endif
namespace {
void Draw_Tactical_Panel(bool battlefield,touch_shortcuts::Panel & current,bool groupsOnly) {
    using namespace touch_shortcuts;

    settings.load(User_File_Write_Name("TACTICAL-CONTROLS.cfg"));
    bool show=menuDepth.load()==0&&battlefield&&ScenarioActive&&GameInFocus&&_dialog_count==0&&!Session.Play&&
        !Session.Messages.Is_Edit()&&SpecialDialog==SDLG_NONE&&!Movie_Is_Playing();
#ifdef __ANDROID__
    show=show&&!AndroidMenuActive.load();
#endif
    // Menu stays reachable during scripted input locks; gameplay orders are gated separately.
    int placement=AndroidControls.ShortcutPlacement.load();
    bool split=placement==3;
    show=show&&(!groupsOnly||split)&&(!AndroidControls.ConfirmPlacement.load()||!Map.PendingObject||AndroidEditShortcuts.load());
    auto &pos=split&&!groupsOnly?AndroidControls.OrdersPosition:AndroidControls.GroupsPosition;
    int size=settings.size, spacing=settings.spacing;
    // Keep both split panels accessible on narrow battlefields.
    int maxWidth=(TacticalRect.Width-24)/(split?2:1);
    while(spacing>0 && 3*(64+size*12)+2*(2+spacing*4)>maxWidth) --spacing;
    while(size>0 && 3*(64+size*12)+2*(2+spacing*4)>maxWidth) --size;
    int w=64+size*12,h=36+size*8,gap=2+spacing*4;
    int panelWidth=3*w+2*gap;
    int left=Options.IsSidebarOnRight?TacticalRect.X:SidebarRect.Width;
    int x=split&&!groupsOnly?left+8:left+TacticalRect.Width-panelWidth-8;
    int y=placement==2?TacticalRect.Y+8:TacticalRect.Y+TacticalRect.Height-h-8;
    auto layout=current.frame(show&&placement!=0,x,y,placement==2?1:-1,size,spacing,
        split,groupsOnly,left,TacticalRect.Y,TacticalRect.Width,TacticalRect.Height,pos.X.load(),pos.Y.load());
    if(!layout.visible)return;
    #ifdef OPENTS_PORTMASTER
    static std::unique_ptr<DSurface> overlay;
    if(!overlay||overlay->Get_Width()!=VisibleSurface->Get_Width()||overlay->Get_Height()!=VisibleSurface->Get_Height())
        overlay=std::make_unique<DSurface>(VisibleSurface->Get_Width(),VisibleSurface->Get_Height());
    if(!overlay->Get_Buffer())return;
    auto& surface=*overlay;
    overlayPixels=overlay->Get_Buffer();overlayPitch=overlay->Stride();
#else
    auto& surface=*VisibleSurface;
#endif
    Rect frame(layout.panel_left(),layout.panel_top(),layout.panel_right()-layout.panel_left(),layout.panel_height());
    overlayRects[overlayCount++]={frame.X,frame.Y,frame.Width,frame.Height};
    surface.Fill_Rect(frame,DSurface::Build_Hicolor_Pixel(13,19,13));
    surface.Draw_Rect(frame,DSurface::Build_Hicolor_Pixel(114,115,95));
    auto const* art=SidebarClass::SidebarMiddleShape;
    static std::optional<DSurface> sample;
    static ShapeSet const* cachedArt=nullptr;
    static ConvertClass const* cachedDrawer=nullptr;
    if(art&&SidebarDrawer&&(!sample||cachedArt!=art||cachedDrawer!=SidebarDrawer)&&art->Get_Width()>=SidebarClass::SIDE_WIDTH&&art->Get_Height()>=36){
        cachedArt=art;cachedDrawer=SidebarDrawer;
        sample.emplace(art->Get_Width(),art->Get_Height());
        if(sample->Get_Buffer())Draw_Shape(*sample,*SidebarDrawer,art,0,Point2D(0,0),sample->Get_Rect(),SHAPE_WIN_REL);
        else sample.reset();
    }
    auto* scheme=Fetch_Scheme_By_Name(DEFAULT_GADGET_SCHEME);
    if(!scheme||!scheme->Converter)return;
    bool groupAssigned[9]{};
    if(layout.expanded)for(int i=0;i<Technos.Count();++i){auto* unit=Technos[i];
        if(unit&&!unit->IsInLimbo&&unit->House&&unit->House->Is_Player_Control()&&unit->Group>=0&&unit->Group<9)
            groupAssigned[unit->Group]=true;
    }
    int targetMode=current.mode();
    for(int id=1;id<=ScatterUnits;++id){
        if(!layout.shown(id))continue;
        Rect slot(layout.left(id),layout.top(id),layout.width(id),layout.h);
        if(sample)for(int yy=0;yy<slot.Height;yy+=36)for(int xx=0;xx<slot.Width;xx+=56)
            surface.Blit_From(Rect(slot.X+xx,slot.Y+yy,std::min(56,slot.Width-xx),std::min(36,slot.Height-yy)),
                *sample,Rect(SidebarClass::COLUMN_ONE_X+5,0,std::min(56,slot.Width-xx),std::min(36,slot.Height-yy)));
        bool active=targetMode==id;
        bool assigned=id<Groups&&groupAssigned[id-1];
        if(assigned)surface.Fill_Rect(Rect(slot.X+4,slot.Y+4,3,3),DSurface::Build_Hicolor_Pixel(139,218,78));
        surface.Draw_Rect(slot,DSurface::Build_Hicolor_Pixel(active?139:114,active?218:115,active?78:95));
        std::string text=id<Groups?std::to_string(id):German_Display(Android_Menu_String(label(id,layout.expanded,layout.orders)));
        Simple_Text_Print(text.c_str(),surface,slot,Point2D(slot.Width/2,(slot.Height-Font_From_TPF(TPF_BUTTON)->Get_Height())/2),
            scheme,TBLACK,TPF_BUTTON,PURPLE);
    }
    auto text=current.message();
    if (targetMode == Attack || targetMode == Info) text=German_Display(text.c_str());
    if(!text.empty()){
        int width=std::min(TacticalRect.Width-16,420);
        int lines=1+int(std::count(text.begin(),text.end(),'\n'));
        int height=std::clamp(lines*(Font_From_TPF(TPF_MAP)->Get_Height()+2)+12,24,104);
        Rect box(left+8,TacticalRect.Y+24,width,height);
        overlayRects[overlayCount++]={box.X,box.Y,box.Width,box.Height};
        surface.Fill_Rect(box,DSurface::Build_Hicolor_Pixel(13,19,13));
        surface.Draw_Rect(box,DSurface::Build_Hicolor_Pixel(139,218,78));
        Fancy_Text_Print(text.c_str(),surface,Rect(box.X+6,box.Y+5,box.Width-12,box.Height-10),Point2D(0,0),
            Fetch_Scheme_By_Name("Green"),TBLACK,TPF_MAP);
    }
}

void Draw_Tactical_Controls(bool battlefield) {
    using namespace touch_shortcuts;
    overlayCount=0;
    Draw_Tactical_Panel(battlefield,panel,false);
    Draw_Tactical_Panel(battlefield,groupsPanel,true);
#ifdef __ANDROID__
    route_ui::bar.visible=false;
    if(!battlefield||!ScenarioActive||menuDepth.load()||AndroidMenuActive.load()||Movie_Is_Playing()){field2::reset();return;}
    auto& s=*VisibleSurface;
    field2::cx=(Options.IsSidebarOnRight?TacticalRect.X:SidebarRect.Width)+TacticalRect.Width/2;
    field2::cy=TacticalRect.Y+TacticalRect.Height/2;
    auto chip=[&](int x,int y,const char* name,int w){
        Rect slot(x-w/2,y-18,w,36);
        s.Fill_Rect(slot,DSurface::Build_Hicolor_Pixel(13,19,13));
        s.Draw_Rect(slot,DSurface::Build_Hicolor_Pixel(139,218,78));
        Simple_Text_Print(name,s,slot,Point2D(w/2,9),Fetch_Scheme_By_Name("Green"),TBLACK,TPF_BUTTON,PURPLE);
    };
    auto& bar=route_ui::bar;
    if(Map.IsWaypointMode&&PlayerPtr&&!AndroidEditShortcuts.load()&&!field2::open&&!field2::line){
        bar.visible=true;bar.center=field2::cx;bar.step=std::min(108,(TacticalRect.Width-8)/6);
        bar.top=TacticalRect.Y+42;
        auto id=PlayerPtr->SelectedPath;
        auto path=id>=PATH_FIRST&&id<PATH_COUNT?PlayerPtr->Paths[id]:nullptr;
        bool loop=path&&path->Current_Waypoint()>=0;
        if(bar.confirm){
            chip(bar.x(1),bar.top+18,"Delete ALL routes?",3*bar.step-2);
            chip(bar.x(3),bar.top+18,"Yes",bar.step-2);
            chip(bar.x(4),bar.top+18,"No",bar.step-2);
        }else{
            const char* labels[]={loop?"Looped":"Loop","Undo","Delete","Clear All","Done","Hide"};
            for(int i=0;i<6;i++)chip(bar.x(i),bar.top+18,labels[i],bar.step-2);
        }
    }else bar.hide();
    if(field2::open)chip(field2::cx,field2::cy,route_ui::hidden?"Show":"Hide",68);
    if(field2::open)for(int i=0;i<8;i++)chip(field2::cx+field2::dx[i],field2::cy+field2::dy[i],field2::labels[field2::slots[i]],68);
    if(field2::line){
        chip(field2::cx,TacticalRect.Y+54,"Drag formation or tap to cancel",300);
        if(field2::drag)for(int i=0;i<=32;i++){
            int x=field2::x0+(field2::x1-field2::x0)*i/32,y=field2::y0+(field2::y1-field2::y0)*i/32;
            if(x>=0&&y>=0&&x+3<s.Get_Width()&&y+3<s.Get_Height())s.Fill_Rect(Rect(x,y,3,3),DSurface::Build_Hicolor_Pixel(120,255,80));
        }
    }
#endif
}
}
