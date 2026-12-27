#pragma once
// Match night. Local x runs along the adjacent expressways; the upper bowl
// is projected separately so the spectator rows sweep towards the camera.
inline void arena(){
    const float power=1.f;
    // Compose after the 200-high airborne embers, without lifting the geometry.
    const float layer=262.f;
    const float tau=6.28318530718f;
    const V center{662,4177},D{.943f,.33279f},N=D.rotate();
    const C ink{7,4,6},glass{12,12,18},brick{80,10,7},amber{245,82,19},
            pearl{506,363,202},cream{725,610,433},cold{243,348,411},
            chalk{185,216,183};
    auto at=[&](float x,float y,float h=0)->V{
        return project(center+D*x+N*y,h);
    };
    auto bar=[&](V a,V b,float w,float z,C c){line(a,b,w,z+layer,c*power);};
    auto rule=[&](float x,float y,float xx,float yy,float w,float z,C c){
        bar(at(x,y),at(xx,yy),w,z,c);
    };
    auto dot=[&](V p,float side,float z,C c){
        V s=D*(side*.5f);bar(p-s,p+s,side,z,c);
    };
    auto box=[&](float x,float y,float w,float h,float z,C color){
        quad(at(x,y),D*w,N*h,z+layer,0,[&](float,float,C){return color*power;});
    };
    auto sq=[](float t){return t*t;};
    auto part=[](float x){return x-floorf(x);};
    auto lit=[&](V p,float radius,float h,C c){
        V a{radius*5.f,0},b=a.rotate();
        quad(p-(a+b)*.5f,a,b,h+layer,0,[&](float u,float v,C old){
            return old+c*(power*expf(-12.5f*(sq(u-.5f)+sq(v-.5f))));
        });
    };
    // Seat-row geometry interpolates between a rounded rectangular inner
    // boundary and a wider oval roof. The stadium sits on a 48-unit plinth.
    auto inside=[](float c,float s){
        return 1.f/sqrtf(sqrtf(powf(c*112/69,4)+powf(s*73/43,4)));
    };
    auto outside=[](float c,float s){
        return 1.f/powf(powf(fabsf(c),2.38f)+powf(fabsf(s),2.38f),1.f/2.38f);
    };
    auto edge=[&](float t,float a,float h){
        float c=cosf(a),s=sinf(a),r=mix(inside(c,s),outside(c,s),t);
        return at(112*c*r,73*s*r,h);
    };
    auto shell=[&](float x,float y){
        return powf(powf(fabsf(x/112),2.38f)+powf(fabsf(y/73),2.38f),1.f/2.38f);
    };
    V move=project(center,32)-center;
    V shift={move.dot(D),move.dot(N)};
    quad(at(-138,-91),D*274,N*182,48+layer,0,[&](float u,float v,C old){
        float x=u*274-138,y=v*182-91;
        float r=hypotf(x/112,y/73);
        float c=x/(112*r+.0001f),s=y/(73*r+.0001f);
        float ri=inside(c,s),ro=outside(c,s);
        float base=shell(x,y)-1.f;
        float top=shell(x-shift.x,y-shift.y)-1.f;
        float ray=part(atan2f(s,c)/tau+1.01f);
        float angle=ray*tau;
        float t=(r-ri)/max(.0001f,(r-ri)-top*ro);
        float sky=.5f+.5f*cosf(angle+2.6f);
        float bits=rand2(int(811+3*x),int(916+3*y));
        if(top>0){
            if(base>.072f){
                float d=shell(x-4,y-4)-1;
                return old*(.41f+.59f*smooth((d-.007f)*8.f));
            }
            // Stone apron and radial approach paths.
            if(base>0){
                float radial=part(ray*48);
                C apron=ink+brick*(.13f+.15f*bits);
                if(radial<.081f)apron+=amber*.36f;
                if(base<.026f)apron+=brick*.52f;
                if(base>.059f&&base<.066f)apron+=amber*.42f;
                if(part(ray*144)<.19f&&base>.04f&&base<.056f)apron+=pearl*.53f;
                return apron*power;
            }
            // Concourses seen through the shadowed lower facade.
            float h=sat(-base/(top-base+.00001f));
            float bay=ray*72,floor=h*3.52f;
            float pane=part(bay*4);
            C wall=glass+brick*(.13f+.28f*sky);
            if(part(floor)<.17f)wall+=amber*(h>.72f?.95f:.26f);
            else if(pane>.21f){
                float row=rand2(int(bay*4),int(floor));
                if(row>.54f)wall+=(row>.90f?pearl:amber)*(.26f+.41f*row);
            }
            if(part(bay)<.14f)wall=brick*(.36f+.74f*sky);
            return wall*power;
        }
        if(r<ri){
            float X=fabsf(x),Y=fabsf(y);
            float grass=fabsf(.82f*x+.26f*y);
            float spill=expf(-sq((X-42.f)/23.f)-sq((Y-30.f)/21.f));
            if(X<55.9f&&Y<36.7f){
                float strip=(int((x+58.f)/5.25f)%2)?.81f:1.03f;
                float wear=1-.22f*expf(-sq((X-48)/5.f)-sq(Y/6.f));
                C turf=C{13,80,60}*(strip*wear*(.77f+.31f*bits+.13f*spill));
                turf+=C{17,29,14}*(.35f+.24f*cosf(grass*.32f)+.24f*cosf(y*.57f));
                if(X>52.5f||Y>34)turf=turf*.55f;
                return turf*power;
            }
            C floor=ink+brick*(.21f+.16f*bits);
            if(Y>38&&X<32&&part((x+35)/4.3f)<.83f)floor+=brick*.54f;
            return floor*power;
        }
        // Radial aisles, reserved seating and narrow walkways.
        float sec=ray*36,aisle=fabsf(part(sec)-.5f)*2;
        int block=int(sec);
        if(t<.032f)return (part(ray*108)<.8f?(block%4==0?cold:amber)*.69f:ink)*power;
        if(t>.323f&&t<.402f){
            if(t<.342f||t>.381f)return amber*(power*.78f);
            return (part(ray*220)>.30f?pearl*(.12f+.36f*rand2(int(ray*220),516)):glass)*power;
        }
        if(t<.735f){
            float nr=(t<.33f?(t-.032f)*21.f:7+(t-.402f)*24.f);
            int row=int(nr);
            float col=ray*(432+row*14)+.11f*(row%2);
            float seed=rand2(int(col),row*131);
            float grade=.73f+.27f*sky+.24f*bits;
            C seat=block%4==0?C{35,23,26}:C{91,8,7};
            if(part(nr)<.22f)seat=ink;
            else if(part(col)<.8f){
                C jersey=seed>.948f?cream:seed>.888f?cold:seed>.58f?amber:
                         seed>.28f?C{194,21,7}:C{38,9,10};
                if(block==6||block==7||block==8||block==25||block==26)jersey=seed>.34f?chalk:brick;
                seat+=jersey*(.26f+.48f*seed);
                if(seed>.997f)seat+=cream*1.97f;
            }
            if(aisle>.9f)seat=part(nr*1.8f)<.38f?brick:ink;
            if(aisle>.84f&&aisle<.904f)seat+=amber*.81f;
            if(nr>9&&nr<11.1f&&aisle<.28f)seat=ink;
            if(t>.61f)grade*=.45f;
            return seat*(power*grade);
        }
        // Two intersecting sets of diagonal ribs over a felt-red canopy.
        float outer=(t-.735f)/.265f;
        float slot=part(ray*72);
        float thin=part(outer*5);
        float panel=rand2(int(ray*72),int(outer*3));
        float reflection=powf(.5f+.5f*cosf(4.3f*angle+slot*.27f),6.f);
        C cover=C{88,9,6}*(.45f+.32f*panel+.25f*bits+.45f*sky);
        cover+=C{64,27,17}*(reflection*(.25f+.55f*slot));
        if(thin<.2f)cover=cover*.41f;
        if(slot<.11f)cover=ink;
        if(part(slot+outer)<.059f||part(slot-outer)<.059f)cover+=amber*.61f;
        if(outer<.086f)cover=pearl*.77f;
        if(outer>.893f)cover=brick;
        if(outer>.957f)cover=amber*.92f;
        return cover*power;
    });
    // The pitch follows a 105 by 68 metre layout including both penalty
    // areas, D marks, all four corners, center circle and netted goals.
    auto arc=[&](float x,float y,float radius,float a,float b,float size,C c){
        int n=max(7,int(radius*(b-a)*1.25f));
        V p=at(x+radius*cosf(a),y+radius*sinf(a));
        for(int i=1;i<=n;i++){
            float u=a+(b-a)*i/n;
            V q=at(x+radius*cosf(u),y+radius*sinf(u));
            bar(p,q+(q-p)*.14f,size,51,c);p=q;
        }
    };
    rule(0,-34,0,34,.46f,51, chalk);
    arc(0,0,9.15f,0,tau,.48f,chalk);
    dot(center,.85f,51,chalk);
    for(int sign:{-1,1}){
        float goal=sign*52.5f;
        rule(goal,-34,goal,34,.48f,51,chalk);
        rule(-52.5f,sign*34,52.5f,sign*34,.47f,51,chalk);
        for(int side:{-1,1}){
            rule(goal,side*20.16f,sign*36.f,side*20.16f,.47f,51,chalk);
            rule(goal,side*9.16f,sign*47.f,side*9.16f,.42f,51,chalk);
            V corner=at(goal,side*34.f);
            float mid=atan2f(-side,-sign);
            arc(goal,side*34.f,1.32f,mid-.785f,mid+.785f,.36f,chalk);
            bar(corner,corner+V{-.48f,-.72f},.39f,52,pearl);
            dot(corner+V{-.48f,-.72f},.72f,52,amber);
        }
        rule(sign*36,-20.16f,sign*36,20.16f,.46f,51,chalk);
        rule(sign*47,-9.16f,sign*47,9.16f,.45f,51,chalk);
        dot(at(sign*41.5f,0),.76f,51,chalk);
        float mid=sign<0?0:tau*.5f;
        arc(sign*41.5f,0,9.15f,mid-.922f,mid+.922f,.44f,chalk);
        for(int i=0;i<=7;i++)
            rule(goal,i-3.5f,goal+3*sign,i-3.5f,.27f,52,chalk*.83f);
        for(int k=0;k<3;k++)
            rule(goal+sign*k,-3.7f,goal+sign*k,3.7f,.39f,52,chalk);
        rule(goal+3*sign,-3.7f,goal+3*sign,3.7f,.57f,52,cream);
        for(int side:{-1,1}){
            rule(goal,side*3.7f,goal+3*sign,side*3.7f,.72f,52,cream);
            rule(sign*4,side*39,sign*22,side*39,.98f,52,glass);
            for(int seat=0;seat<10;seat++)
                dot(at(sign*(4.46f+seat*1.73f),side*39.f),.91f,52,seat%4?amber:chalk);
        }
    }
    // The home side attacks the right goal. A pair of runners close in on
    // the ball. Each body has a separate cast shadow, jersey, head and boots.
    const float home[11][2]={{-48,1},{-24,-16},{-31,4},{-24,21},{-12,-4},
         {-6,-26},{4,12},{13,-9},{25,-21},{28,8},{20,24}};
    const float away[11][2]={{48,-2},{33,15},{36,-6},{26,-18},{16,4},
         {8,-14},{10,24},{-4,8},{-18,-23},{-15,15},{-24,3}};
    auto player=[&](float x,float y,C shirt,int k){
        V p=at(x,y);
        float a=k*.952f;
        V drive=D*cosf(a)+N*sinf(a),front=drive.rotate();
        bar(p,p+V{1.48f,1.15f},1.17f,52,glass*.71f);
        for(int s:{-1,1}){
            V ankle=p+drive*(s*.81f);
            bar(p,ankle,.44f,53,ink);
            dot(ankle,.49f,53,chalk);
            bar(p,p+front*(s*1.03f),.54f,53,shirt*.63f);
        }
        bar(p-drive*.47f,p+drive*.47f,1.27f,53.1f,shirt);
        dot(p+drive*.46f+V{-.13f,-.14f},.58f,53.2f,C{65,28,12});
    };
    for(int i=0;i<11;i++){
        player(home[i][0],home[i][1],i?C{558,28,4}:C{420,284,11},i);
        player(away[i][0],away[i][1],i?cream:cold,23+i);
    }
    player(2,-4,C{29,19,9},13);
    dot(at(23.89f,-20.23f),1.07f,54,cream*1.42f);
    // Electronic score display with a seven-segment 2:1 readout.
    box(-10,-61,20,7,56,ink);
    rule(-10,-61,10,-61,.47f,56.1f,amber);
    rule(-10,-54,10,-54,.49f,56.1f,pearl*.71f);
    box(-8.81f,-59.43f,2.49f,3.79f,56.25f,C{412,21,4});
    box(6.32f,-59.43f,2.49f,3.79f,56.25f,cold);
    for(int j=0;j<3;j++)rule(-4.51f,-59.69f+2.13f*j,-1.68f,-59.69f+2.13f*j,.55f,56.48f,cream);
    rule(-1.68f,-59.7f,-1.68f,-57.55f,.57f,56.5f,cream);
    rule(-4.51f,-57.55f,-4.51f,-55.38f,.57f,56.5f,cream);
    rule(3.45f,-59.71f,3.45f,-55.32f,.67f,56.5f,cream);
    for(float y:{-58.52f,-56.52f})dot(at(.25f,y),.84f,56.6f,amber);
    // Roof trusses, cantilevered lamps and four floodlight pylons.
    for(int i=0;i<72;i++){
        float a=tau*i/72,b=tau*(i+1)/72;
        V e=edge(.74f,a,24),f=edge(1,a,32),q=edge(.74f,b,24);
        if(e.y<4125&&fabsf(e.x-681.f)<10)continue;
        bar(e,f,.86f,57,ink);bar(e+N*.44f,f+N*.44f,.41f,57.1f,amber);
        bar(e,q,.66f,57.3f,pearl*.65f);
        if(i%2==0){
            V peak=edge(.949f,a,48);
            bar(e,peak,.40f,57.61f,amber*.66f);
            bar(peak,edge(.74f,b,24),.4f,57.61f,cold*.32f);
            dot(e,1.15f,57.9f,i%4?pearl:cream*1.5f);
        }
    }
    for(int i=0;i<4;i++){
        float a=(i==0?.81f:i==1?2.29f:i==2?3.96f:5.43f);
        V base=edge(.992f,a,24),top=edge(.992f,a,89);
        V t=D*(-sinf(a))+N*cosf(a);
        bar(base,top,2.08f,59,ink);bar(base,top,.69f,59.1f,pearl);
        bar(top-t*5.01f,top+t*5.01f,3.54f,62,glass);
        for(int j=-3;j<=3;j++)for(float h:{-.73f,.73f})
            dot(top+t*(j*1.25f)+t.rotate()*h,1.01f,63,cream*(1.24f+.57f*rnd(i*37+j+129)));
        lit(top,4.6f,64,cream*.143f);
        lit(top,1.1f,65,cream*.28f);
    }
}

