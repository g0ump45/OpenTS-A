#pragma once
#include <algorithm>
namespace route_ui {
enum Button { None, Loop, Undo, Delete, All, Done, Hide, Confirm, Cancel };
struct Toolbar {
    int center=0,top=0,step=0;
    bool visible=false,confirm=false;
    Button pressed=None,pending=None;
    int x(int index)const{return center+(2*index-5)*step/2;}
    void hide(){visible=confirm=false;pressed=pending=None;}
    Button hit(int px,int py)const{
        if(!visible||py<top||py>=top+36)return None;
        for(int i=0;i<6;i++)if(std::abs(px-x(i))<(step-2)/2){
            if(confirm)return i==3?Confirm:i==4?Cancel:None;
            return Button(i+1);
        }
        return None;
    }
    bool down(int px,int py){
        pressed=hit(px,py);
        return pressed!=None||confirm;
    }
    void up(int px,int py){
        if(pressed!=None&&pressed==hit(px,py)){
            if(pressed==All)confirm=true;
            else if(pressed==Cancel)confirm=false;
            else {pending=pressed;confirm=false;}
        }
        pressed=None;
    }
};
inline Toolbar bar;
// Local presentation only. Never modify stored paths or orders when toggling.
inline bool hidden=false;
inline void reset(){hidden=false;bar.hide();}
}
