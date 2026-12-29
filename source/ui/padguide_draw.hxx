static int guideFlags=0;
static bool guideFromMenu=false;
static void CloseGuide(){
    guideFlags=0;
    if(guideFromMenu)bOpen=false;
    guideFromMenu=false;
}

// Vector artwork shares the menu's font scale. The physical button bits
// are read before any southpaw or trigger remapping.
static void DrawPadGuide(){
    const bool xbox=guideFlags&1,south=guideFlags&2,swap=guideFlags&4,mp=IsMultiplayer();
    const auto pad=LatestPad();
    const auto origin=ImGui::GetCursorScreenPos();
    auto* d=ImGui::GetWindowDrawList();
    const float u=ImGui::GetContentRegionAvail().x/60.f;
    auto pt=[&](float x,float y){return ImVec2(origin.x+x*u,origin.y+y*u);};
    constexpr ImU32 ivory=IM_COL32(241,232,210,255),gold=IM_COL32(217,180,112,255),
        dark=IM_COL32(26,26,29,255),rim=IM_COL32(105,103,98,255),muted=IM_COL32(174,158,132,255);
    auto ink=[&](int k,ImU32 c){return k>=0 && (pad.nButtons&(1<<k)) ? gold:c;};
    auto line=[&](float x,float y,float a,float b,ImU32 c,float w=.09f){d->AddLine(pt(x,y),pt(a,b),c,u*w);};
    auto disk=[&](float x,float y,float r,ImU32 c){d->AddCircleFilled(pt(x,y),r*u,c,40);};
    auto box=[&](float x,float y,float a,float b,float r,ImU32 c){d->AddRectFilled(pt(x,y),pt(a,b),c,r*u);};
    auto label=[&](float x,float y,const char* s,ImU32 c,float size=1.f,bool center=false){
        float fs=u*size;
        if(center)x-=ImGui::CalcTextSize(s).x*size/(2*ImGui::GetFontSize());
        d->AddText(ImGui::GetFont(),fs,pt(x,y-size*.5f),c,s);
    };
    label(0,1,xbox?"XBOX  /  CONTROLS":"DUALSENSE  /  CONTROLS",gold,1.3f);
    label(36,1,south?"SOUTHPAW STICKS":"DEFAULT STICKS",muted,.9f);
    label(48,1,swap?"SWAPPED BUTTONS":"DEFAULT BUTTONS",muted,.9f);
    line(0,2.4f,60,2.4f,rim,.05f);
    const char* run=mp?"Alt. fire":IsUnitedOffensive()?"Sprint":"";
    const char* left=swap?"Melee":run;
    const char* right=swap?run:"Melee";
    const char* tags[]={xbox?"LT":"L2",xbox?"LB":"L1",xbox?"LS":"L3","Left","Up","Down","L / R",xbox?"View":"Share",
                        xbox?"RT":"R2",xbox?"RB":"R1",xbox?"RS":"R3","Right",xbox?"Y":"Triangle",xbox?"X":"Square",xbox?"A":"Cross",xbox?"B":"Circle",xbox?"Menu":"Options"};
    const char* actions[]={swap?"Fire":"Aim / assist",mp?"Prev. weapon":"Grenade",left,south?"Look":"Move",mp?"-":"Quicksave",mp?"-":"Quickload","Lean",mp?"Scores":"Objectives",
                           swap?"Aim / assist":"Fire",mp?"Next weapon":"Grenade",right,south?"Move":"Look","Switch weapon","Use / reload","Jump / stand","Crouch / prone","Pause"};
    int keys[]={BTN_LT,BTN_LB,BTN_LS,-1,BTN_UP,BTN_DOWN,BTN_LEFT,BTN_BACK,BTN_RT,BTN_RB,BTN_RS,-1,BTN_Y,BTN_X,BTN_A,BTN_B,BTN_START};
    for(int i=0;i<17;++i){
        if (!actions[i][0]) continue;
        float x=i<8?0.f:44.f,y=4.4f+(i<8?i:i-8)*2.15f;
        auto c=ink(keys[i],i==6?ink(BTN_RIGHT,muted):muted);
        box(x,y-.78f,x+4.95f,y+.78f,.38f,c==gold?gold:IM_COL32(61,53,42,255));
        label(x+2.475f,y,tags[i],c==gold?dark:ivory,.87f,true);
        label(x+5.5f,y,actions[i],c==gold?gold:ivory,.97f);
    }
    if (!mp && !xbox) {
        const auto c = pad.touchClick ? gold : ivory;
        label(2.475f,21.6f,"Pad",c,.87f,true);
        label(5.5f,21.6f,"Fire mode",c,.97f);
    }
    for(int side:{-1,1}){
        float x=30+side*7.f;
        box(x-1.85f,4,x+1.85f,6.6f,.87f,ink(side<0?BTN_LT:BTN_RT,rim));
        box(x-2.23f,5.9f,x+2.23f,8.35f,.86f,ink(side<0?BTN_LB:BTN_RB,IM_COL32(76,75,76,255)));
        label(x,5,side<0?tags[0]:tags[8],ivory,.9f,true);
        label(x,6.65f,side<0?tags[1]:tags[9],ivory,.85f,true);
    }
    d->PathLineTo(pt(23,7.3f));
    d->PathBezierCubicCurveTo(pt(27,7.7f),pt(33,7.7f),pt(37,7.3f));
    d->PathBezierCubicCurveTo(pt(41,7),pt(43,15),pt(43,20.8f));
    d->PathBezierCubicCurveTo(pt(43,25),pt(40,24.8f),pt(36,19));
    d->PathBezierCubicCurveTo(pt(32,18),pt(28,18),pt(24,19));
    d->PathBezierCubicCurveTo(pt(20,24.8f),pt(17,25),pt(17,20.8f));
    d->PathBezierCubicCurveTo(pt(17,15),pt(19,7),pt(22.98f,7.3f));
    d->PathFillConcave(xbox?IM_COL32(71,73,71,255):IM_COL32(212,212,208,255));
    if(!xbox){
        box(24.6f,12.6f,35.4f,18.75f,1.6f,dark);
        box(26.1f,7.9f,33.9f,12.25f,1,IM_COL32(62,90,138,255));
        box(26.25f,7.9f,33.75f,12.05f,.95f,IM_COL32(181,185,192,255));
    }else{
        disk(30,9.3f,1.02f,dark);label(30,9.3f,"X",ivory,1.2f,true);
    }
    for(int side:{-1,1}){
        float x=30+side*(xbox?2.5f:4.7f),y=xbox?11.8f:9.6f;
        disk(x,y,.59f,ink(side<0?BTN_BACK:BTN_START,dark));
        for(int i=-1;i<=1;i++)line(x-.26f,y+i*.17f,x+.26f,y+i*.17f,ivory,.06f);
    }
    auto stick=[&](float x,float y,int k){
        disk(x,y,2.28f,dark);disk(x,y,1.92f,ink(k,rim));disk(x,y,1.7f,dark);
        label(x,y,k==BTN_LS?tags[2]:tags[10],ink(k,ivory),.93f,true);
    };
    stick(xbox?22.6f:26.15f,xbox?12:16.5f,BTN_LS);
    stick(33.85f,16.5f,BTN_RS);
    float dx=xbox?26.15f:22.45f,dy=xbox?16.5f:12.45f;
    box(dx-.72f,dy-2.18f,dx+.72f,dy+2.18f,.24f,dark);
    box(dx-2.18f,dy-.72f,dx+2.18f,dy+.72f,.24f,dark);
    for(int i=0;i<4;i++)disk(dx+(i==2?-1.5f:i==3?1.5f:0),dy+(i==0?-1.5f:i==1?1.5f:0),.21f,ink(BTN_UP+i,rim));
    constexpr ImU32 colors[]={IM_COL32(255,201,60,255),IM_COL32(81,162,249,255),IM_COL32(109,211,95,255),IM_COL32(242,88,74,255)};
    for(int i=0;i<4;i++){
        float x=37.6f+(i==1?-1.86f:i==3?1.86f:0),y=12.4f+(i==0?-1.86f:i==2?1.86f:0);
        disk(x,y,1.13f,ink(keys[12+i],dark));
        auto c=ink(keys[12+i],ivory)==gold?dark:ivory;
        if(xbox)label(x,y,tags[12+i],c==dark?dark:colors[i],1.3f,true);
        else if(i==0)d->AddTriangle(pt(x,y-.59f),pt(x-.57f,y+.43f),pt(x+.57f,y+.43f),c,.12f*u);
        else if(i==1)d->AddRect(pt(x-.48f,y-.48f),pt(x+.48f,y+.48f),c,0,0,.12f*u);
        else if(i==2){for(int j:{-1,1})line(x-.48f,y-.48f*j,x+.48f,y+.48f*j,c,.12f);}
        else d->AddCircle(pt(x,y),.55f*u,c,24,.12f*u);
    }
    line(0,25.2f,60,25.2f,rim,.05f);
    label(0,27,mp?"Hold crouch to go prone.":"Hold crouch to go prone. Hold a bumper to delay the throw.",muted,.95f);
    ImGui::SetCursorScreenPos(pt(50,26));
    if(ImGui::Button("Back##guide",ImVec2(10*u,2*u)))CloseGuide();
}
