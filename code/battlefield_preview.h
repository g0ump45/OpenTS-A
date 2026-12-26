#pragma once
#include <algorithm>
#include <string>
#include <cstdio>
namespace field2 {
inline const char* labels[]={"Stop","Guard","Deploy","Scatter","All","Type","Route","Line","Base","Cancel","Queue","Info"};
inline const char* orders[]={"StopObject","GuardObject","DeployObject","ScatterObject","AllUnits","SelectType","WaypointMode","@Line","CenterBase","@Cancel","@Queue","@Inspect"};
inline int slots[8]={0,1,2,3,4,6,7,10};
inline bool radial=false,haptic=false,open=false,line=false,drag=false,consume=false;
inline int width=99,batch=1,cx,cy,x0,y0,x1,y1;
inline std::string pending;
inline int dx[]={0,75,110,75,0,-75,-110,-75},dy[]={-76,-49,0,49,76,49,0,-49};
inline void reset(){open=line=drag=consume=false;pending.clear();}
inline bool persist(std::string path,bool save){
 auto tmp=path+".new";
 FILE*f=fopen(save?tmp.c_str():path.c_str(),save?"w":"r");if(!f)return false;
 if(save){
  fprintf(f,"%d %d %d %d",radial,haptic,width,batch);
  for(auto s:slots)fprintf(f," %d",s);
  bool ok=!ferror(f);return fclose(f)==0&&ok&&rename(tmp.c_str(),path.c_str())==0;
 }
 int a[12];for(int& v:a)if(fscanf(f,"%d",&v)!=1){fclose(f);return false;}
 fclose(f);reset();radial=a[0]!=0;haptic=a[1]!=0;width=std::clamp(a[2],80,136);batch=std::clamp(a[3],1,5);
 for(int i=0;i<8;i++)slots[i]=std::clamp(a[4+i],0,11);
 return true;
}
}
