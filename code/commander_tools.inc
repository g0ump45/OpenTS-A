// SPDX-License-Identifier: GPL-3.0-or-later
namespace {
struct CommanderStateData {
    bool away=false;
    int orders=0, builds=0, passes=0;
    struct Mark {int x,y,expiry;bool line;};
    std::vector<Mark> marks;
};
std::array<CommanderStateData,4> teamData;
int tool=-1;
bool savePending=false;
int SlotFor(int id){
    for(int i=0;i<Session.Players.Count();++i){
        auto p=Session.Players[i];
        if(p && p->Player.ID==id && p->Name[0]>='1' && p->Name[0]<='4')return p->Name[0]-'1';
    }
    return -1;
}
int SeatFor(int slot){
    for(int i=0;i<Session.Players.Count();++i){
        auto p=Session.Players[i];
        if(p && p->Name[0]=='1'+slot)return p->Player.ID;
    }
    return -1;
}
}
void Android_Commander_Reset(){teamData={};tool=-1;savePending=false;}
std::string Android_Commander_Name(int slot){
    if(!Android_LAN_Co_Commanders())return {};
    for(auto const& seat:ActiveLobby->Roster())
        if(int(seat.Slot)==slot)return seat.Info.Name;
    return {};
}
std::string Android_Commander_Stats(int slot){
    if(slot<0 || slot>=4)return {};
    auto const& d=teamData[slot];
    return std::to_string(d.orders)+" / "+std::to_string(d.builds)+" / "+std::to_string(d.passes);
}
void Android_Commander_Order(int id,int category){
    if(!Android_LAN_Co_Commanders())return;
    int slot=SlotFor(id);
    if(slot<0)return;
    if(category==0)++teamData[slot].orders;
    else ++teamData[slot].builds;
}
bool Android_Commander_Away(int id){
    if(!Android_LAN_Co_Commanders())return false;
    int slot=SlotFor(id);
    return slot>=0 && teamData[slot].away;
}
bool Android_Commander_Production(int id,int type,int index){
    if(!Android_LAN_Co_Commanders())return true;
    int slot=SlotFor(id);
    if(slot<0)return true;
    if(teamData[slot].away)return false;
    auto const& rules=ActiveLobby->Rules();
    if(!rules.Assigned())return true;
    int need=3;
    if(type==RTTI_BUILDINGTYPE && index>=0 && index<BuildingTypes.Count())
        need=BuildingTypes[index]->IsBaseDefense?2:1;
    if(type==RTTI_UNITTYPE && index>=0 && index<UnitTypes.Count() && Rule->HarvesterUnit.Is_In_List(UnitTypes[index]))need=1;
    if(rules.Duty(slot)==need)return true;
    for(int i=0;i<4;++i)if(SeatFor(i)>=0 && !teamData[i].away && rules.Duty(i)==need){
        if(id==Session.Local_Network_Player_ID()){
            char text[90];
            snprintf(text,sizeof(text),"Production assigned to %s",rules.Duty_Name(need));
            Session.Messages.Add_Message(nullptr,0,text,PlayerPtr->Scheme,TextPrintType(TPF_6PT_GRAD|TPF_FULLSHADOW),60);
        }
        return false;
    }
    return true;
}
void Android_Commander_Request(int destination){
    if(!Android_LAN_Co_Commanders())return;
    int me=Session.Local_Network_Player_ID();
    if(destination==7){OutList.push_back(EventClass(me,EventClass::COMMANDER_DUTY,2));return;}
    if(destination==6){
        OutList.push_back(EventClass(me,EventClass::COMMANDER_DUTY,Android_Commander_Away(me)?0:1));
        tool=-1;
    }else if(destination>=4)tool=destination;
    else if(destination>=0 && SeatFor(destination)>=0 && SeatFor(destination)!=me){
        for(int i=0;i<CurrentObject.Count();++i){
            auto obj=CurrentObject[i];
            if(obj && obj->Owner_HouseClass()==PlayerPtr && obj->RTTI!=RTTI_BUILDING)
                OutList.push_back(EventClass(me,EventClass::COMMANDER_PASS_0+destination,TargetClass(obj)));
        }
    }
}
bool Android_Commander_Mark(int x,int y){
    if(!Android_LAN_Co_Commanders() || tool<0)return false;
    int kind=tool==4?EventClass::COMMANDER_PING:EventClass::COMMANDER_LINE;
    tool=-1;
    if(x>=-32768 && x<=32767 && y>=-32768 && y<=32767)
        OutList.push_back(EventClass(Session.Local_Network_Player_ID(),kind,int(uint32_t(uint16_t(x))|(uint32_t(uint16_t(y))<<16))));
    return true;
}
void Android_Commander_Apply(int sender,int kind,int value,xTargetClass const* target){
    if(!Android_LAN_Is_Commander_Seat(sender))return;
    int slot=SlotFor(sender);
    if(slot<0)return;
    auto& d=teamData[slot];
    if(kind==EventClass::COMMANDER_DUTY){
        if(value==2){savePending=!Android_Shared_Skirmish() && MatchSeatCount>=2;return;}
        d.away=value!=0;
        if(d.away){
            Reservations.Remove_Seat(sender);
            if(sender==Session.Local_Network_Player_ID())
                for(int i=CurrentObject.Count()-1;i>=0;--i)CurrentObject[i]->Unselect();
        }
        Map.Flag_To_Redraw();
        return;
    }
    if(d.away)return;
    if(target){
        int dest=kind-EventClass::COMMANDER_PASS_0;
        if(dest<0 || dest>=4 || dest==slot || teamData[dest].away || !Reservations.Owns(sender,target->Value()))return;
        int recipient=SeatFor(dest);
        if(recipient<0 || *target!=RTTI_ABSTRACT)return;
        auto obj=target->As_Techno();
        if(!obj || !obj->IsActive || obj->IsInLimbo || obj->Strength<=0 || obj->House!=PlayerPtr || obj->RTTI==RTTI_BUILDING)return;
        Reservations.Release(sender,target->Value());
        // Pass to the recipient as a selection. Release again if its local UI cannot select.
        Android_LAN_Apply_Selection(recipient,*target,true);
        if(recipient==Session.Local_Network_Player_ID() && !obj->IsSelected && !obj->Select())
            Android_LAN_Request_Selection(*obj,false);
        ++d.passes;
    }else{
        bool line=kind==EventClass::COMMANDER_LINE && !d.marks.empty() && d.marks.back().expiry>Frame;
        if(!line)d.marks.clear();
        if(d.marks.size()>=16)d.marks.erase(d.marks.begin());
        for(auto& m:d.marks)m.expiry=Frame+300;
        d.marks.push_back({int16_t(value&65535),int16_t(uint32_t(value)>>16),Frame+300,line});
    }
    Map.Flag_To_Redraw(GS_REDRAW_ALL);
}
bool Android_Commander_Guest(){return Android_LAN_Co_Commanders() && !ActiveLobby->Is_Host();}
bool Android_Commander_Point(int slot,int index,int& x,int& y,int& colour){
    if(!Android_LAN_Co_Commanders() || slot<0 || slot>=4 || index<0)return false;
    auto const& marks=teamData[slot].marks;
    if(size_t(index)>=marks.size() || marks[index].expiry<=Frame)return false;
    x=marks[index].x;y=marks[index].y;colour=Commander_Slot_Colour(slot);
    return colour>=0;
}
void Android_Commander_Draw(int x,int y){
    for(int i=0;i<4;++i){
        auto& marks=teamData[i].marks;
        if(marks.empty())continue;
        if(marks.back().expiry<=Frame){marks.clear();Map.Flag_To_Redraw(GS_REDRAW_ALL);continue;}
        int colour=Commander_Slot_Colour(i);
        if(colour<0)continue;
        Point2D last;
        for(auto const& m:marks){
            Point2D p(m.x-x,m.y-y);
            if(m.line && &m!=&marks.front())LogicalSurface->Draw_Line(TacticalRect,last,p,colour);
            LogicalSurface->Draw_Rect(TacticalRect,Rect(p.X-8,p.Y-8,17,17),colour);
            last=p;
        }
    }
}
std::string Android_Commander_Checkpoint(){
    std::ifstream file(User_File_Write_Name("COOP-CHECKPOINT.txt"));
    std::string map;
    if(file>>map && AndroidLanProbe::Campaign_Mission(map))return map;
    return {};
}
bool Android_Commander_Save(){
    if(!ActiveLobby || !AndroidLanProbe::Campaign_Mission(ActiveLobby->Map))return false;
    auto path=User_File_Write_Name("COOP-CHECKPOINT.txt");
    auto tmp=path+".tmp";
    std::ofstream f(tmp);
    f<<ActiveLobby->Map<<"\n";f.close();
    return f.good() && std::rename(tmp.c_str(),path.c_str())==0;
}

// The match event queues one save on all machines after deferred deletion.
// Alternate data files so a failed write cannot invalidate the previous manifest.
namespace {
struct BattleSave {
    std::string map;
    unsigned key=0;
    int file=0,count=0,stage=-1,frame=0;
    int seats[4]{},orders[4]{},builds[4]{},passes[4]{};
    int primaries[4][4]{},queues[4][4]{};
    const char* filename()const{return file?"coop-b.sav":"coop-a.sav";}
    template<class F> void fields(F visit){
        visit(map);visit(key);visit(file);visit(count);visit(stage);visit(frame);
        for(int i=0;i<4;++i){
            visit(seats[i]);visit(orders[i]);visit(builds[i]);visit(passes[i]);
            for(int c=0;c<4;++c){visit(primaries[i][c]);visit(queues[i][c]);}
        }
    }
    bool read(){
        std::ifstream f(User_File_Write_Name("COOP-BATTLE.txt"));
        fields([&](auto& v){f>>v;});
        if(!f || !AndroidLanProbe::Campaign_Mission(map) || count<2 || count>4 || file<0 || file>1 || !key)return false;
        return bool(std::ifstream(Saved_Game_Name(filename()),std::ios::binary));
    }
};
}
void Android_Commander_Write_Pending(){
    if(!savePending)return;
    savePending=false;
    if(!Android_LAN_Co_Commanders() || Android_Shared_Skirmish() || !PlayerPtr)return;
    BattleSave previous,save;
    save.file=previous.read()?1-previous.file:0;
    save.map=ActiveLobby->Map;
    save.frame=Frame;save.stage=CampaignStage;
    save.count=Session.Players.Count();
    save.key=(ActiveLobby->Seed ^ (uint32_t(Frame)*2654435761u))|1u;
    for(int i=0;i<4;++i){
        int seat=save.seats[i]=SeatFor(i);
        save.orders[i]=teamData[i].orders;save.builds[i]=teamData[i].builds;save.passes[i]=teamData[i].passes;
        for(int c=0;c<4;++c){
            save.primaries[i][c]=save.queues[i][c]=-1;
            if(seat<0)continue;
            auto category=ProductionCategory(c);
            auto primary=Production.Primary(seat,category);
            if(primary==ProductionLines::NoBuilding)continue;
            for(int b=0;b<Buildings.Count();++b)if(TargetClass(Buildings[b]).Value()==primary)save.primaries[i][c]=b;
            auto queue=Production.Queue(seat,category);
            if(queue)for(int j=0;j<Factories.Count();++j)if(Factories[j]==queue)save.queues[i][c]=j;
        }
    }
    bool ok=Save_Game(save.filename(),"Co-Commanders");
    if(ok){
        auto path=User_File_Write_Name("COOP-BATTLE.txt"),tmp=path+".tmp";
        std::ofstream f(tmp);
        save.fields([&](auto& v){f<<v<<" ";});f.close();
        ok=f.good() && std::rename(tmp.c_str(),path.c_str())==0;
    }
    char msg[96];
    snprintf(msg,sizeof(msg),"%s",ok?"Battle saved on this device. Check all commanders saved.":"Battle save failed on this device.");
    Session.Messages.Add_Message(nullptr,0,msg,PlayerPtr->Scheme,TextPrintType(TPF_6PT_GRAD|TPF_FULLSHADOW),90);
}
bool Android_Commander_Resume_Setup(AndroidLanProbe* lobby){
    BattleSave save;
    if(!save.read())return false;
    if(!lobby)return true;
    if(!lobby->Set_Map(save.map,save.key,4))return false;
    auto rules=lobby->Rules();
    rules.Flags|=AndroidLanProbe::MatchRules::ResumeBattle;
    return lobby->Set_Rules(rules);
}
bool Android_Commander_Matching_Save(AndroidLanProbe const& lobby){
    BattleSave save;
    if(!save.read() || save.map!=lobby.Map || save.key!=lobby.Seed)return false;
    auto roster=lobby.Roster();
    if(int(roster.size())!=save.count)return false;
    std::vector<unsigned char> colours;
    if(!lobby.Resolve_Colours(colours))return false;
    for(auto const& seat:roster){
        if(seat.Slot>=4)return false;
        int rank=0;
        for(auto const& other:roster)rank+=colours[other.Slot]<colours[seat.Slot];
        if(save.seats[seat.Slot]!=rank)return false;
    }
    return true;
}
bool Android_Commander_Resuming(){return ActiveLobby && ActiveLobby->Rules().Resuming();}
bool Android_Commander_Load(){
    BattleSave save;
    if(!Android_Commander_Resuming() || !Android_Commander_Matching_Save(*ActiveLobby) || !save.read())return false;
    if(!Load_Game(save.filename()) || Frame!=save.frame || !PlayerPtr || Session.Type!=GAME_IPX)return false;
    CampaignStage=save.stage;
    for(int j=0;j<Session.Players.Count();++j){
        auto player=Session.Players[j];
        int slot=player->Name[0]-'1';
        if(slot<0 || slot>=4)return false;
        int seat=save.seats[slot];
        if(seat<0 || seat>=Houses.Count() || Houses[seat]==PlayerPtr)return false;
        player->Player.ID=seat;
        Houses[seat]->IniName=player->Name;
        auto& d=teamData[slot];
        d.orders=save.orders[slot];d.builds=save.builds[slot];d.passes=save.passes[slot];
        for(int c=0;c<4;++c){
            int b=save.primaries[slot][c],q=save.queues[slot][c];
            if(b<0)continue;
            if(b>=Buildings.Count() || Buildings[b]->House!=PlayerPtr || q>=Factories.Count())return false;
            auto cat=ProductionCategory(c);
            auto id=TargetClass(Buildings[b]).Value();
            Production.Toggle_Primary(seat,cat,id);
            if(q>=0)Production.Set_Queue(seat,cat,id,Factories[q]);
        }
    }
    return Android_LAN_Bind_Commanders(*PlayerPtr);
}
