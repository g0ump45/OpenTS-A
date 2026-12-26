"""Compile the actual radar maths and tracker without requiring game assets."""
from pathlib import Path
import subprocess,tempfile
code=Path(__file__).resolve().parents[1]/'code'
radar=(code/'radar.cpp').read_text()
event=(code/'revent.cpp').read_text()
header=(code/'radar.h').read_text()
def part(text,a,b):
    i=text.index(a)
    return text[i:text.index(b,i)]
projection=part(radar,'Rect RadarClass::Cell_To_Radar_Pixel','\n}')+'\n}'
center=part(event,'Point2D const center =','for (auto & point')
assert event.count(center)==2
overlay=part(radar,'RadarTracking.For_Each_Pixel([&]', '});')+'});'
source=r"""
#include "battlefield_preview.h"
#include <algorithm>
#include <cassert>
#include <vector>
#include <map>
#include <iostream>
#include "rect.h"
struct TechnoClass {
    bool IsRadarTracked=true,visible=true;
    void Update_Radar_Position(bool force) {
        assert(force && !IsRadarTracked);
        IsRadarTracked=visible;
    }
};
using Cell=Point2D;
struct RadarClass {
    Rect RadarRect{15,28,140,108};
    int RadarX=70, RadarY=40;
    float ZoomFactor=1, ZoomFactorY=.5f;
    Rect Cell_To_Radar_Pixel(Cell const &);
} Map;
"""+part(radar,"namespace radar_panel {","// namespace radar_panel")+projection+part(header,'class RadarTrackingClass','class RadarClass:')+part(radar,'bool RadarTrackingClass::Track','void RadarClass::Init_Radar')+r"""
struct LoadFixture {
    struct Pool : std::vector<TechnoClass*> { int Count() const {return size();} } Technos;
    bool RadarSurface=true, PixelFlags=true, PlayerPtr=true, redraw=false;
    void Redraw_Radar(bool full){redraw=full;}
    void restore() {
"""+part(radar[radar.index("void RadarClass::Post_Load_Radar_Fixup"):],"for (int i = 0; i < Technos.Count();","if (RadarMode == RMODE_MOVIE)")+r"""
    }
};
int main() {
    TechnoClass seen,hidden;
    hidden.visible=false;
    LoadFixture fixture;
    fixture.Technos.assign({&seen,&hidden});
    for(int i=0;i<100;++i){
        fixture.redraw=false;
        fixture.PixelFlags=false;
        fixture.restore();
        assert(!fixture.redraw && !seen.IsRadarTracked && !hidden.IsRadarTracked);
        fixture.PixelFlags=true;
        fixture.restore();
        assert(fixture.redraw && seen.IsRadarTracked && !hidden.IsRadarTracked);
    }
    std::cout<<"Passed 100 simulated radar reload cycles\n";
    for(auto origin : {Point2D(15,28), Point2D(0,0), Point2D(37,9)}) {
        Map.RadarRect.Set(origin.X,origin.Y,140,108);
        for(auto Location : {Cell(50,50), Cell(80,30), Cell(40,90)}) {
"""+center+r"""
            assert(center.X==70+Location.X-Location.Y);
            assert(center.Y==(Location.X+Location.Y-40)/2);
        }
    }
    RadarTrackingClass RadarTracking;
    TechnoClass ally, enemy;
    Rect srcRect(15,28,140,108);
    for(int size:{80,99,120,136}){field2::width=size;
    auto panel=radar_panel::bounds(srcRect);
    assert(panel.X==15+(140-size)/2 && panel.Y==28 && panel.Width==size && panel.Height==108);
    assert(!panel.Is_Point_Within(Point2D(panel.X-1,28)));
    assert(!panel.Is_Point_Within(Point2D(panel.X+size,28)));
    for(int y=0;y<108;++y) for(int x=0;x<140;++x){
        Point2D p(x,y);
        auto display=Point2D(radar_panel::project(x,140,size),radar_panel::project(y,108,108));
        assert(panel.Is_Point_Within(display+Point2D(panel.Top_Left())));
        auto pick=[&](){return radar_panel::resolve(display,srcRect,[&](Point2D q){return RadarTracking.First(q)!=nullptr;});};
        Point2D terrain=pick();
        assert(terrain.X==display.X*140/size && terrain.Y==y);
        RadarTracking.Track(p,&enemy,false);
        RadarTracking.Track(p,&ally,true);
        assert(pick()==p && RadarTracking.First(pick())==&ally);
        RadarTracking.Track(terrain,&enemy,false);
        assert(pick()==p);
        RadarTracking.Clear();
        assert(!RadarTracking.First(p));
    }
    std::cout<<"Passed 15120 radar coordinate round trips and tracker resets\n";
    for(int row : {0,54,107}) for(int col=0;col<140;++col) {
        int width=140,height=108,srcPitch=144,dstPitch=144;
        std::vector<unsigned short> src(srcPitch*height), dst(dstPitch*height);
        Point2D pos(col,row);
        assert(RadarTracking.Track(pos,&enemy,false));
        assert(!RadarTracking.Track(pos,&enemy,false));
        assert(RadarTracking.Track(pos,&ally,true));
        assert(RadarTracking.First(pos)==&ally);
        src[row*srcPitch+col]=123;
"""+overlay+r"""
        assert(std::count(dst.begin()+row*dstPitch,dst.begin()+row*dstPitch+size,123)==1);
        assert(RadarTracking.Untrack(pos,&ally));
        assert(RadarTracking.First(pos)==&enemy);
        assert(RadarTracking.Untrack(pos,&enemy));
        assert(!RadarTracking.First(pos));
    }
    std::cout<<"Passed 9 event projections and 420 blip and tracking cases\n";
}
}
"""
with tempfile.TemporaryDirectory() as folder:
    path=Path(folder)/'test.cpp'
    path.write_text(source)
    binary=path.with_suffix('.out')
    subprocess.run(['g++','-std=c++20','-fsanitize=address,undefined','-I',code,path,'-o',binary],check=True)
    subprocess.run([binary],check=True)
