#include "german_display.h"
#include "tactical_controls.h"
#include "cctooltip.h"
#include "_keyboar.h"
#include "_tooltip.h"
#include "_rect.h"
#include "house.h"
#include "sidebar.h"
#include "object.h"
#include "techno.h"
#include "init.h"
#include "dbgprint.h"
#include "movies.h"
#ifdef __ANDROID__
#include "android_video.h"
#include "android_controls.h"
#else
#include "portmaster_input.h"
#endif
namespace touch_shortcuts {
void Process_Tactical_Controls(){
    if(resumeMenuRequested.exchange(false)&&menuDepth.load()==0&&PlayerPtr&&ScenarioActive&&
        (Session.Type==GAME_NORMAL||Session.Type==GAME_SKIRMISH))Queue_Options();
    auto commands=panel.take();
    auto groups=groupsPanel.take();
    commands.insert(commands.end(),groups.begin(),groups.end());
    for(auto const& name:commands){
        DebugString("Tactical control: %s\n",name.c_str());
        if(menuDepth.load()!=0||!GameActive||!ScenarioActive||!GameInFocus||Session.Play||Movie_Is_Playing()||Session.Messages.Is_Edit())continue;
        if(name=="@Menu"){if(PlayerPtr)Queue_Options();continue;}
        if(Scen&&Scen->IsInputLocked)continue;
        if(name=="@Help"){Show_Tactical_Control_Help();continue;}
        if(name=="@Cancel"){
            Map.Abort_Drag_Select();
            Map.Message_Handler(nullptr,CancelMessage,0,0);
            continue;
        }
        if(name.rfind("@Attack:",0)==0||name.rfind("@Info:",0)==0){
            bool info=name[1]=='I';int x=0,y=0;
            if(std::sscanf(name.c_str()+(info?6:8),"%d:%d",&x,&y)!=2)continue;
            Point2D frame(x,y);
            if(info&&Map.IsSidebarActive){
                std::string text;
                // These are the same live button rectangles used by production,
                // including sidebar placement and scrolling. No Windows tooltip
                // manager is required and no click is delivered to production.
                for(int column=0;column<SidebarClass::COLUMNS;++column)
                    for(int row=0;row<Map.Max_Visible();++row){
                        auto const& button=SidebarClass::StripClass::SelectButton[column][row];
                        if(frame.X>=button.X&&frame.X<button.X+button.Width&&frame.Y>=button.Y&&frame.Y<button.Y+button.Height)
                            text=Map.Column[column].Information_Text(row);
                    }
                if(!text.empty()){panel.show_info(text);Map.Flag_To_Redraw(GS_REDRAW_ALL);continue;}
            }
            int left=Options.IsSidebarOnRight?TacticalRect.X:SidebarRect.Width;
            if(frame.X<left||frame.X>=left+TacticalRect.Width||frame.Y<TacticalRect.Y||frame.Y>=TacticalRect.Y+TacticalRect.Height)continue;
#ifdef __ANDROID__
            Android_Video_Map_Touch(frame.X,frame.Y,x,y);
#else
            auto mapped=PortMaster_Pointer_From_Frame(frame);x=mapped.X;y=mapped.Y;
#endif
            if(!TacticalMap)continue;
            auto cell=TacticalMap->Pixel_To_Cell(Point2D(x,y));
            if(!Map.In_Radar(cell))continue;
            if(info){
                // Only disclose a player's own object; no hidden enemy information.
                auto* object=Map.Cell_Object(cell,Point2D(x,y));
                auto* techno=object?object->Techno_Type_Class():nullptr;
                if(techno&&object->Is_Techno()&&static_cast<TechnoClass*>(object)->House&&static_cast<TechnoClass*>(object)->House->Is_Player_Control())
                    panel.show_info(std::string(German_Display(object->Full_Name()))+"\n"+German_Display("Select a build icon for cost and role."));
                else panel.show_info(German_Display("Choose one of your units or a sidebar build icon."));
            }else if(!Map.PendingObjectPtr)Map.Active_Click(nullptr,cell,ACTION_PATROL_WAYPOINT);
        }else Execute_Command(name.c_str());
        Map.Flag_To_Redraw(GS_REDRAW_ALL);
    }
}
}
