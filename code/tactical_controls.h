// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "battlefield_preview.h"
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>
#include <vector>

namespace touch_shortcuts {
constexpr int Groups=10, Base=11, OptionsButton=12, Orders=13, Info=14,
    Attack=15, Stop=16, Guard=17, Deploy=18, Cancel=19, Help=20, AllUnits=21, ScatterUnits=22;
constexpr unsigned CancelMessage=0x8049; // Private, direct engine UI message.
enum class Phase { Down, Move, Up, Cancel, Extra };
struct Settings {
    int size=0, spacing=0, placement=1, guide=0;
    bool loaded=false;
    void load(std::string const& path) {
        if(loaded)return;
        loaded=true;
        FILE* f=std::fopen(path.c_str(),"r");if(!f)return;
        int v,a,b,c,d;
        if(std::fscanf(f,"%d%d%d%d%d",&v,&a,&b,&c,&d)==5 && v==1) {
            size=std::clamp(a,0,2);spacing=std::clamp(b,0,2);
            placement=std::clamp(c,0,3);guide=d!=0;
        }
        std::fclose(f);
    }
    bool save(std::string const& path) const {
        auto tmp=path+".tmp";FILE*f=std::fopen(tmp.c_str(),"w");if(!f)return false;
        bool ok=std::fprintf(f,"1 %d %d %d %d\n",size,spacing,placement,guide)>0;
        bool closed=std::fclose(f)==0;
        return ok&&closed&&std::rename(tmp.c_str(),path.c_str())==0;
    }
};
inline Settings settings;
inline std::atomic<int> menuDepth{0};
inline std::atomic<bool> resumeMenuRequested{false};
struct OverlayRect {int x=0,y=0,w=0,h=0;};
inline OverlayRect overlayRects[4];
inline int overlayCount=0,overlayPitch=0;
inline void const* overlayPixels=nullptr;
struct Layout {
    int x=0,y=0,direction=-1,w=64,h=36,gap=2;
    bool visible=false,expanded=false,orders=false;
    bool split=false, groupsOnly=false;
    int availableLeft=0, availableWidth=0;
    int groupWidth()const{return 9*h+8*gap;}
    bool group_row()const{return groupsOnly&&expanded&&availableWidth>=groupWidth();}
    int panel_left()const{return group_row()?std::max(availableLeft,x+columns()-groupWidth())-4:x-4;}
    int panel_right()const{return panel_left()+(group_row()?groupWidth():columns())+8;}
    int step()const{return h+gap;}
    int columns()const{return 3*w+2*gap;}
    int rows()const{if(group_row())return 2;return (groupsOnly?1:2)+(expanded?3:orders?3:0);}
    int row(int id)const{
        if(id<Groups&&group_row())return 1;
        if(id==Groups||id==Orders)return 0;
        if(id==Base)return 1;
        if(id>=OptionsButton&&id<=Info)return 1;
        if(id>=Attack)return 2+(id-Attack)/3;
        return (groupsOnly?1:2)+(direction<0?(9-id)/3:(id-1)/3);
    }
    int col(int id)const{
        if(id==Orders&&split)return 0;if(id==Groups)return 0;if(id==Base)return 1;if(id==Orders)return 2;
        if(id>=OptionsButton&&id<=Info)return id-OptionsButton;
        return id>=Attack?(id-Attack)%3:(id-1)%3;
    }
    int left(int id)const{if(id<Groups&&group_row())return panel_left()+4+(id-1)*(h+gap);return x+col(id)*(w+gap);}
    int top(int id)const{return y+direction*step()*row(id);}
    int width(int id)const{if(id<Groups&&group_row())return h;if(split&&(id==Groups||id==Orders))return columns(); return id==Groups?2*w+gap:w;}
    int panel_top()const{return y-(direction<0?(rows()-1)*step():0)-4;}
    int panel_height()const{return rows()*step()-gap+8;}
    bool shown(int id)const{
        if(split && groupsOnly!=(id<=Groups))return false;
        return visible&&((id>=Groups&&id<=Info)||(id<Groups&&expanded)||(id>=Attack&&orders));
    }
    bool contains(int px,int py)const{
        return visible&&px>=panel_left()&&px<panel_right()&&py>=panel_top()&&py<panel_top()+panel_height();
    }
    int hit(int px,int py)const{
        for(int id=1;id<=ScatterUnits;++id)if(shown(id)&&px>=left(id)&&px<left(id)+width(id)&&py>=top(id)&&py<top(id)+h)return id;
        return 0;
    }
};
inline const char* label(int id,bool expanded=false,bool orders=false){
    switch(id){case Groups:return expanded?"Groups -":"Groups +";case Base:return "Base";
    case OptionsButton:return "Menu";case Orders:return orders?"Orders -":"Orders +";case Info:return "Info";
    case Attack:return "Attack";case Stop:return "Stop";case Guard:return "Guard";
    case Deploy:return "Deploy";case Cancel:return "Cancel";case Help:return "Help";case AllUnits:return "All Units";case ScatterUnits:return "Scatter";default:return "";}
}
class Panel {
    std::mutex mutex;
    Layout layout;
    int anchorX=0, anchorY=0, minX=0, minY=0, rangeX=0, rangeY=0;
    bool moving=false;
    int positionX=-1, positionY=-1;
    bool captured=false,targetCapture=false;
    int pressed=0,startX=0,startY=0,target=0;
    std::int64_t startTime=0;
    std::vector<std::string> pending;
    std::string information;
public:
    Layout frame(bool visible,int x=0,int y=0,int direction=-1,int size=0,int spacing=0,
        bool split=false,bool groupsOnly=false,int left=0,int top=0,int width=0,int height=0,
        int savedX=-1,int savedY=-1){
        std::lock_guard<std::mutex>lock(mutex);
        int w=64+size*12,h=36+size*8,gap=2+spacing*4;
        minX=left+4;
        minY=top+4;
        rangeX=std::max(0,width-3*w-2*gap-8);
        rangeY=std::max(0,height-h-8);
        if(savedX>=0)x=minX+rangeX*savedX/1000;
        if(savedY>=0){
            y=minY+rangeY*savedY/1000;
            int extent=(groupsOnly?3:4)*(h+gap);
            direction=y-minY>=extent?-1:1;
            if(direction>0)y=std::min(y,minY+std::max(0,rangeY-extent));
        }
        if(!visible)moving=false;
        if(!visible||split!=layout.split||x!=layout.x||y!=layout.y||direction!=layout.direction||w!=layout.w||gap!=layout.gap){
            pressed=0;layout.expanded=false;layout.orders=false;
            // Keep ownership of an in-flight press until its release.
            pending.clear();target=0;information.clear();
        }
        layout.availableLeft=minX;layout.availableWidth=width-8;
        layout.split=split;layout.groupsOnly=groupsOnly;
        layout.visible=visible;layout.x=x;layout.y=y;layout.direction=direction;
        layout.w=w;layout.h=h;layout.gap=gap;return layout;
    }
    bool touch(Phase phase,int x,int y,std::int64_t time,bool edit=false){
        std::lock_guard<std::mutex>lock(mutex);
        if(phase==Phase::Down){
            pressed=layout.hit(x,y);captured=layout.contains(x,y);
            moving=edit&&captured;
            anchorX=layout.x;anchorY=layout.y;
            if(edit){target=0;information.clear();layout.expanded=layout.orders=false;}
            targetCapture=layout.visible&&!captured&&(target||!information.empty());
            captured=captured||targetCapture;startX=x;startY=y;startTime=time;
        }
        if(!captured)return false;
		if (moving) {
			if (phase == Phase::Move || phase == Phase::Up) {
				positionX = rangeX ? (std::clamp(anchorX + x - startX - minX, 0, rangeX) * 1000 + rangeX / 2) / rangeX : 0;
				positionY = rangeY ? (std::clamp(anchorY + y - startY - minY, 0, rangeY) * 1000 + rangeY / 2) / rangeY : 0;
			}
			if (phase == Phase::Up || phase == Phase::Cancel) moving = captured = false;
			return true;
		}
        bool invalid=phase==Phase::Cancel||phase==Phase::Extra||std::abs(x-startX)>12||std::abs(y-startY)>12;
        if(invalid||(!targetCapture&&layout.hit(x,y)!=pressed)){pressed=0;targetCapture=false;}
        if(phase==Phase::Up){
            if(targetCapture){
                if(target)pending.push_back(std::string(target==Attack?"@Attack:":"@Info:")+std::to_string(x)+":"+std::to_string(y));
                target=0;information.clear();
            }else if(pressed==Groups){layout.expanded=!layout.expanded;layout.orders=false;}
            else if(pressed==Orders&&field2::radial){layout.orders=layout.expanded=false;field2::open=true;}
            else if(pressed==Orders){layout.orders=!layout.orders;layout.expanded=false;}
            else if(pressed==Attack||pressed==Info){target=pressed;information.clear();}
            else if(pressed==Cancel){bool targeting=target!=0;target=0;information.clear();if(!targeting)pending.emplace_back("@Cancel");}
            else if(pressed==Base)pending.emplace_back("CenterBase");
            else if(pressed==OptionsButton)pending.emplace_back("@Menu");
            else if(pressed==Help)pending.emplace_back("@Help");
            else if(pressed==AllUnits)pending.emplace_back("AllUnits");
            else if(pressed==ScatterUnits)pending.emplace_back("ScatterObject");
            else if(pressed==Stop)pending.emplace_back("StopObject");
            else if(pressed==Guard)pending.emplace_back("GuardObject");
            else if(pressed==Deploy)pending.emplace_back("DeployObject");
            else if(pressed>0&&pressed<Groups)pending.push_back(std::string(time-startTime>=500000000LL?"TeamCreate_":"TeamSelect_")+std::to_string(pressed));
        }
        if(phase==Phase::Up||phase==Phase::Cancel)captured=false;
        return true;
    }
	void inspect(){std::lock_guard<std::mutex> lock(mutex);target=Info;}
    bool take_position(int & x, int & y) {
		std::lock_guard<std::mutex> lock(mutex);
		if (positionX < 0) return false;
		x = positionX;
		y = positionY;
		positionX = positionY = -1;
		return true;
	}
    void request(std::string command){std::lock_guard<std::mutex>lock(mutex);pending.push_back(std::move(command));}
    std::vector<std::string> take(){std::lock_guard<std::mutex>lock(mutex);std::vector<std::string>r;r.swap(pending);return r;}
    void show_info(std::string text){std::lock_guard<std::mutex>lock(mutex);information=std::move(text);}
    std::string message(){std::lock_guard<std::mutex>lock(mutex);return target==Attack?"ATTACK MOVE: choose destination. Cancel to clear.":target==Info?"INFORMATION: choose a build icon or your unit.":information;}
    bool cancel_target(){std::lock_guard<std::mutex>lock(mutex);bool active=target!=0;target=0;information.clear();return active;}
    int mode(){std::lock_guard<std::mutex>lock(mutex);return target;}
};
inline Panel panel, groupsPanel;
void Process_Tactical_Controls();
void Show_Tactical_Control_Help();
}
