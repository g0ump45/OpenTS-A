#include "german_display.h"
#include "tactical_controls.h"
#include "cctooltip.h"
#include "_keyboar.h"
#include "_tooltip.h"
#include "_rect.h"
#include "house.h"
#include "sidebar.h"
#include "object.h"
#include "cell.h"
#include "techno.h"
#include "init.h"
#include "dbgprint.h"
#include "movies.h"
#ifdef __ANDROID__
#include "android_video.h"
#include "route_toolbar.h"
#include "waypoint.h"
#include "foot.h"
void Command_Feedback();
#include "android_controls.h"
#else
#include "portmaster_input.h"
#endif
namespace touch_shortcuts {
void Process_Tactical_Controls(){
    if(resumeMenuRequested.exchange(false)&&menuDepth.load()==0&&PlayerPtr&&ScenarioActive&&
        (Session.Type==GAME_NORMAL||Session.Type==GAME_SKIRMISH))Queue_Options();
#ifdef __ANDROID__
    auto action=route_ui::bar.pending;
    route_ui::bar.pending=route_ui::None;
    if(action!=route_ui::None&&Map.IsWaypointMode&&PlayerPtr&&!Map.DraggedWaypoint&&GameActive
       &&ScenarioActive&&GameInFocus&&!Session.Play&&menuDepth.load()==0&&!Movie_Is_Playing()
       &&!AndroidMenuActive.load()&&Scen&&!Scen->IsInputLocked){
        Command_Feedback();
        auto id=PlayerPtr->SelectedPath;
        auto path=id>=PATH_FIRST&&id<PATH_COUNT?PlayerPtr->Ensure_Path(id):nullptr;
        if(action==route_ui::Hide||action==route_ui::Done){
            Map.Waypoint_Mode_Control(0);
            route_ui::hidden=action==route_ui::Hide;
            route_ui::bar.hide();
        }
        else if(action==route_ui::Confirm){
            for(PathType p=PATH_FIRST;p<PATH_COUNT;p=PathType(int(p)+1))if(PlayerPtr->Paths[p])PlayerPtr->Paths[p]->Clear();
            PlayerPtr->SelectedPath=PATH_FIRST;
            PlayerPtr->Ensure_Path(PATH_FIRST);
        }else if(path){
            if(action==route_ui::Loop&&path->Waypoint_Count()>=2)
                path->Select_Waypoint(path->Get_Waypoint(0)->Location);
            if(action==route_ui::Undo&&path->Waypoint_Count()>0)Execute_Command("DeleteWaypoint");
            if(action==route_ui::Delete)path->Clear();
        }
        // Do not let a unit following a removed point inherit a reused route slot.
        if(action==route_ui::Delete||action==route_ui::Confirm||action==route_ui::Undo){
            for(int i=0;i<Feet.Count();++i){
                auto unit=Feet[i];
                if(!unit||unit->House!=PlayerPtr||unit->CurrentPath==PATH_NONE)continue;
                if(action==route_ui::Confirm||(unit->CurrentPath==id&&path&&!path->Get_Waypoint(unit->NextWaypoint)))
                    unit->Set_Waypoint_Path(PATH_NONE,0);
            }
        }
        Map.Flag_To_Redraw(GS_REDRAW_ALL);
    }
#endif
    auto commands=panel.take();
    if(!field2::pending.empty()){commands.push_back(field2::pending);field2::pending.clear();}
    auto groups=groupsPanel.take();
    commands.insert(commands.end(),groups.begin(),groups.end());
    for(auto const& name:commands){
        DebugString("Tactical control: %s\n",name.c_str());
        if(menuDepth.load()!=0||!GameActive||!ScenarioActive||!GameInFocus||Session.Play||Movie_Is_Playing()||Session.Messages.Is_Edit())continue;
        if(name=="@Menu"){if(PlayerPtr)Queue_Options();continue;}
        if(Scen&&Scen->IsInputLocked)continue;
#ifdef __ANDROID__
        Command_Feedback();
        if(name=="@Visibility"){
            if(Map.IsWaypointMode)Map.Waypoint_Mode_Control(0);
            route_ui::hidden=!route_ui::hidden;
            route_ui::bar.hide();
            Map.Flag_To_Redraw(GS_REDRAW_ALL);
            continue;
        }
        if(name=="@Line"){field2::line=true;continue;}
        if(name=="@Queue"){field2::batch=field2::batch==1?2:field2::batch==2?5:1;panel.show_info("Train per tap: "+std::to_string(field2::batch));continue;}
        if(name=="@Inspect"){panel.inspect();continue;}
        if(name=="@Form"){
            std::vector<TechnoClass*> movers;
            for(int i=0;i<CurrentObject.Count();i++){
                auto t=dynamic_cast<TechnoClass*>(CurrentObject[i]);
                if(t&&t->Can_Player_Move()&&t->House&&t->House->Is_Player_Control())movers.push_back(t);
            }
            int n=int(movers.size());
            if(TacticalMap)for(int i=0;i<n;i++){
                int sx=field2::x0+(field2::x1-field2::x0)*i/std::max(1,n-1);
                int sy=field2::y0+(field2::y1-field2::y0)*i/std::max(1,n-1),x,y;
                if(sx<field2::cx-TacticalRect.Width/2||sx>=field2::cx+TacticalRect.Width/2||sy<TacticalRect.Y||sy>=TacticalRect.Y+TacticalRect.Height)continue;
                Android_Video_Map_Touch(sx,sy,x,y);
                auto cell=TacticalMap->Pixel_To_Cell(Point2D(x,y));
                if(Map.In_Radar(cell))movers[i]->Player_Assign_Mission(MISSION_MOVE,nullptr,&Map[cell]);
            }
            continue;
        }
#endif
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
