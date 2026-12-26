void Tactical_Guide(Menu& menu){
    menu.Show("Tactical Controls",{{1,"Back",220,390,200}}, {
        "Menu: Options, Save / Load and Resume.",
        "Orders: Attack Move, Stop, Guard, Deploy, Cancel.",
        "All Units: tap for units in view",
        "Double-tap for units across the map",
        "Scatter spreads out selected units",
        "Swipe up or down to scroll production",
        "Hold an icon 0.5s and release to pause",
        "Hold again to cancel, tap to resume",
        "Attack: choose a destination. Cancel clears it.",
        "Press Info, then choose a build icon or your unit.",
#ifdef __ANDROID__
        "Two-finger tap also pauses or cancels",
        "Phone Back opens Options; it does not quit.",
#else
        "Start / Options opens the game menu.",
#endif
        "Groups: tap to recall, hold to assign.",
        "Online matches keep their existing pause rules."});
}
void Tactical_Settings(Menu& menu){
    using namespace touch_shortcuts;
    settings.load(User_File_Write_Name("TACTICAL-CONTROLS.cfg"));
    for(;;){
        const char* sizes[]={"Normal","Large","Largest"};
        const char* spaces[]={"Compact","Comfortable","Wide"};
        const char* positions[]={"Hidden","Bottom","Top","Split"};
        int result=menu.Show("Tactical Buttons",{
            {1,std::string("Button size: ")+sizes[settings.size],110,130,420},
            {2,std::string("Spacing: ")+spaces[settings.spacing],110,180,420},
            {3,std::string("Position: ")+positions[settings.placement],110,230,420},
            {4,"Controls Guide",110,290,420},{5,"Back",220,390,200}});
        if(result==1)settings.size=(settings.size+1)%3;
        else if(result==2)settings.spacing=(settings.spacing+1)%3;
        else if(result==3){
            settings.placement=(settings.placement+1)%4;
            AndroidControls.ShortcutPlacement=settings.placement;
            Android_Save_Control_Settings();
        }
        else if(result==4){Tactical_Guide(menu);continue;}
        else return;
        if(!settings.save(User_File_Write_Name("TACTICAL-CONTROLS.cfg")))menu.Message("Tactical Buttons","Settings active, but could not save to storage.");
    }
}
