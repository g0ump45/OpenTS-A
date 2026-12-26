#include "route_toolbar.h"
#include <cassert>
int main(){
 using namespace route_ui;
 for(int step:{74,90,108}){
  Toolbar t;t.visible=true;t.top=60;t.step=step;t.center=300;
  for(int i:{0,1,2,4,5}){
   assert(t.down(t.x(i),70));t.up(t.x(i),70);assert(t.pending==Button(i+1));t.pending=None;
  }
  t.down(t.x(2),70);t.up(t.x(3),70);assert(!t.confirm&&t.pending==None);
  for(int i:{4,3}){
   t.down(t.x(3),70);t.up(t.x(3),70);assert(t.confirm&&t.pending==None);
   assert(t.down(0,0));t.up(0,0);assert(t.confirm);
   t.down(t.x(i),70);t.up(t.x(i),70);assert(!t.confirm&&t.pending==(i==3?Confirm:None));
  }
  hidden=true;t.hide();assert(hidden);reset();assert(!hidden);assert(!t.down(t.x(1),70));
 }
}
