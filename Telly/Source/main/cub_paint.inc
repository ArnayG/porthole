    // Components are drawn in local coordinates. Sine/cosine are evaluated
    // once per joint and fixed point increments advance each scanline.
    struct Joint {
        float x,y,ang=0,sx=1,sy=1;
        Joint part(float dx,float dy,float angle=0,float xscale=1,float yscale=1)const{
            const float a=ang*.01745329252f,c=cosf(a),s=sinf(a);
            return {x+c*dx*sx-s*dy*sy,y+s*dx*sx+c*dy*sy,ang+angle,sx*xscale,sy*yscale};
        }
    };
    void layer(Image which,Joint q,int alpha=255,int cut=height){
        if(alpha<1||fabsf(q.sx)<.04f||fabsf(q.sy)<.04f)return;
        const auto &im=atlas::images[which];
        const auto *src=reinterpret_cast<const Color*>(art+im.rgb);
        const auto *m=im.mask?art+im.mask:nullptr;
        const float rad=q.ang*.01745329252f,c=cosf(rad),s=sinf(rad);
        const float hw=fabsf(q.sx)*im.width*.5f,hh=fabsf(q.sy)*im.height*.5f;
        const float kx=fabsf(c)*hw+fabsf(s)*hh,ky=fabsf(s)*hw+fabsf(c)*hh;
        const int x0=max(0,int(q.x-kx-1)),x1=min(width,int(q.x+kx+2));
        const int y0=max(0,int(q.y-ky-1)),y1=min(cut,int(q.y+ky+2));
        if(x1<=x0||y1<=y0)return;
        const int ax=motion::round(4096*c/q.sx),ay=motion::round(4096*s/q.sx);
        const int bx=motion::round(-4096*s/q.sy),by=motion::round(4096*c/q.sy);
        const float xx=x0+.5f-q.x,yy=y0+.5f-q.y;
        int baseU=motion::round(im.width*2048.f+ax*xx+ay*yy);
        int baseV=motion::round(im.height*2048.f+bx*xx+by*yy);
        const unsigned uEnd=im.width<<12,vEnd=im.height<<12;
        for(int j=y0;j<y1;++j,baseU+=ay,baseV+=by){
            int u=baseU,v=baseV;
            Color *row=out+j*width+x0;
            for(int i=x0;i<x1;++i,u+=ax,v+=bx,++row){
                if(unsigned(u)>=uEnd||unsigned(v)>=vEnd)continue;
                const unsigned n=(u>>12)+(v>>12)*im.width;
                unsigned cover=m?m[n]:255;
                if(!cover)continue;
                if(alpha<255)cover=(cover*(alpha+1))>>8;
                *row=cover==255?src[n]:blend(*row,src[n],cover);
            }
        }
    }
    void shade(int x,int y,int rx,int ry,Color col,int opacity){
        if(rx<=0||ry<=0)return;
        for(int j=-ry;j<=ry;++j){
            int edge=motion::round(rx*sqrtf(1-float(j*j)/(ry*ry)));
            for(int i=-edge;i<=edge;++i)dot(i+x,y+j,col,opacity);
        }
    }
    void pop(Joint j,int t,Image flurry,int count,int spread){
        using namespace motion;
        if(t<0||t>1460)return;
        for(int i=0;i<count;i++){
            float z=(t-(i*73)%285)/1150.f;
            if(z<0||z>=1)continue;
            const float r=spread*float(6+(i*29%6))*.1f;
            const float a=(i*2.4f)-.8f,fall=flurry==Image::mote?145:60;
            const float dist=.22f+.95f*z;
            float dx=cosf(a)*r*dist,dy=sinf(a)*r*dist*.72f-z*61+z*z*fall;
            const float size=(.34f+(i%4)*.09f)*(1-z*.54f);
            layer(flurry,j.part(dx,dy,(i%2?1:-1)*z*144,size,size),round(255*(1-ease(z,.7f,1))));
        }
    }
    void cub(Story scene,int age,int x,int y,float scale=1,bool home=false,bool headOnly=false){
        using namespace motion;
        using E=Eyes;using L=Mouth;
        auto &pal=w.pal;
        Pose p;
        p.animate(scene,age,w.now,pal);
        const bool librarian=w.page==Page::Nook;
        const bool hotCup=librarian&&scene==Story::Cocoa;
        float mugX=4,mugScale=1;
        if(hotCup){
            const float pick=pulse(age,210,1280,5230,6250);
            mugX=lerp(109,3,pick);
            p.fy=lerp(116,80-19*pulse(age,1960,2780,3540,4280),pick)-27*sinf(pick*3.14159265f);
            mugScale=lerp(.84f,1,pick);
            p.steam=1;
            float reach=pulse(age,0,410,5820,6570);
            p.lift(1,reach,mugX+29,p.fy+3,-21,.81f);
            if(age<5750)p.lift(-1,pick,-30,p.fy+3,23,.81f);
        }
        if(librarian && scene==Story::Rest){
            const int page=int((w.now-w.pageAt)%17400);
            float read=ease(page,620,1580)*(1-ease(page,16000,17350));
            p.gaze=read*(-6+12*ease(float(page%2860),270,2530));
            p.look=read*8;p.roll+=5*read*swing(page,7200);
            p.y+=2+6*read;p.ears+=3*read;
            if(page>230&&page<1170){p.eyes=E::Happy;p.lips=L::Smile;}
            if(page>10800&&page<13300)p.eyes=E::Sleepy;
        }
        if(scene==Story::Speak && w.hw.speech>=0){
            float level=w.hw.speech*.01f;
            p.lips=level<.09f?L::Smile:level<.36f?L::O:L::Laugh;
            p.talk=.34f+.84f*level;
            if(w.page==Page::Night)p.eyes=E::Sleepy;
            p.y-=level*2;p.brows-=level*2;
        }
        if(home&&scene!=Story::Speak&&pal.holding()&&w.now>=pal.heldAt){
            int64_t held=w.now-pal.heldAt;
            const float k=ease(float(held),0,155);
            const float track=bound((pal.px-x)/95.f,-1,1);
            const float height=bound((pal.py-y)/85.f,-1,1);
            p.gaze+=track*4*k;p.look+=height*5*k;
            p.x+=12*track*k;p.y+=6*height*k;p.roll+=8*track*k;
            if(pal.trail>28||held>460){
                p=Pose{};
                p.breath=swing(w.now,2480);
                p.roll=track*14;p.x=12*track;p.y=5+height*10+3*p.breath;
                p.eyes=pal.trail>56||held>600?E::Happy:E::Open;
                p.gaze=track*5;p.look=height*4;p.ears=7*swing(w.now,370);
                if(pal.trail>56||held>600){
                    p.hearts=int(held%1700);p.lips=L::Smile;
                }
                if(held>1300&&pal.trail<56)p.settle(ease(float(held),1300,2200));
                if(pal.py>122)p.lift(track>0?1:-1,.87f,track*86,16+height*79,20*track,1.15f,true);
            }
        }
        const Joint base{float(x),float(y),0,scale,scale};
        const Joint torso=base.part(p.x*.42f,84+p.y*.34f,p.roll*.19f,1-.018f*p.breath,1-.025f*p.breath);
        const Joint face=base.part(p.x,p.y,p.roll,p.sx,p.sy);
        const int clip=home?219:height;
        if(!headOnly){
            layer(Image::torso,torso,255,clip);
            layer(Image::tassel,torso.part(-31,10,4+7*swing(w.now,3400,210)),255,clip);
            layer(Image::collar,torso.part(0,-24+p.y*.13f,p.roll*.26f),255,clip);
        }
        const float jitter=3.1f*swing(w.now,2970,212);
        for(int s:{-1,1}){
            layer(Image::ear,face.part(65*s,-48+jitter*.35f+s*.19f*p.ears,(9+p.ears)*s,-s,1));
        }
        layer(Image::head,face);
        const Joint pin=face.part(63,-40+jitter*.4f,8+jitter,.84f,.84f);
        layer(Image::pin,pin);
        if(home){
            pal.pinX=round(pin.x);pal.pinY=round(pin.y);
            const float z=.73f*pulse(int(w.now%4160),330,640,750,1090);
            if(z>.05f)layer(Image::spark,pin.part(7,-8,14,z,z));
        }
        for(int s:{-1,1}){
            E e=s==p.wink?E::Happy:p.eyes;
            const auto eye=e==E::Open?Image::eye:e==E::Sleepy?Image::dozy:e==E::Shut?
                Image::closed:e==E::Stars?Image::gleam:e==E::Tight?Image::squint:Image::happy;
            const bool looking=e==E::Open||e==E::Sleepy||e==E::Stars;
            const float gaze=looking?p.gaze:0;
            const float lid=e==E::Sleepy?.87f:1;
            const float squint=looking?p.squash:1;
            layer(Image::brow,face.part(40*s+gaze*.5f,-19+p.brows+2*lid+p.look*.46f,
                s*(-14+p.brows),-s*.98f,1));
            layer(eye,face.part(39*s+gaze,4+(looking?p.look:1),0,looking?1.f:float(-s),lid*squint));
        }
        if(librarian)layer(Image::readers,face.part(0,9,0,.98f,.95f));
        Joint muzzle=face.part(p.gaze*.8f,30+p.snout+p.look*.66f);
        layer(Image::muzzle,muzzle);
        Image mouth=p.lips==L::Laugh?Image::laugh:p.lips==L::Yawn?Image::yawn:p.lips==L::O?Image::oh:
            p.lips==L::Tongue?Image::blep:Image::smile;
        if(mouth==Image::smile)layer(mouth,muzzle.part(0,3));
        else if(mouth==Image::blep)layer(mouth,muzzle.part(0,9));
        else layer(mouth,muzzle.part(0,mouth==Image::yawn?12:9,0,.93f,p.talk));
        Joint sniffer=muzzle.part(0,-14+p.snout*.65f,0,p.nose,p.nose);
        layer(Image::nose,sniffer);
        if(headOnly)return;
        if(home){pal.noseX=round(sniffer.x);pal.noseY=round(sniffer.y);}
        if(p.cream)layer(Image::milk,muzzle.part(1,1,-3,.91f,p.cream*.84f));
        if(p.cap)layer(Image::smidge,face.part(0,-62,0,1.08f,p.cap));
        if(p.flake)layer(Image::flake,face.part(p.fx,p.fy,p.spin,.8f,.8f),round(p.flake*255));
        if(p.hat)layer(Image::beanie,face.part(p.fx,p.fy,p.spin),round(p.hat*255));
        if(scene==Story::Avalanche){
            if(age<1140){
                float d=bound(age/1140.f);
                layer(Image::mote,base.part(-10+10*d,-189+114*d*d,400*d,2.f,2.f));
            }
            if(p.frost){
                layer(Image::smidge,face.part(0,-63,1,2.77f,2.1f*p.frost));
                layer(Image::smidge,face.part(-31,-51+5*swing(age,690),-6,1.34f,1.17f*p.frost));
            }
        }
        if(p.visitor>.01f){
            layer(Image::chick,base.part(p.fx,p.fy,p.guestTilt),255,clip);
        }
        if(home){
            shade(129,222,94,6,rgb(0x4e2441),128);
        }
        if(p.steam){
            for(int i=0;i<2;++i){
                const float u=float((age+900*i)%1810)/1810.f;
                const float size=.53f+.35f*u;
                if(p.fy>78)layer(Image::puff,base.part(mugX-13+17*i+6*swing(age,1900,i*580),p.fy-25-u*41,0,size,size),round(215*(1-u)));
            }
        }
        p.arms[0].x+=5*p.visitor;
        if(home)w.armTransition.apply(p.arms,scene,w.now);
        // Paws resting on the sill support the cub. Keep the forearms
        // planted through head bobs and speech. Let them follow a reach.
        for(int d:{-1,1}){
            auto &hand=p.arms[d==1];
            const float moveX=hand.x-45*d,moveY=hand.y-107;
            const float reach=ease(moveX*moveX+moveY*moveY,0,18*18);
            const float ax=52*d+p.x*.3f*reach,ay=88+p.y*.28f*reach;
            const float dx=hand.x-ax,dy=hand.y-ay;
            const float dist=sqrtf(dx*dx+dy*dy);
            // A paw can pass right over its shoulder. Foreshorten the
            // arm underneath it instead of toggling a whole layer.
            const float span=(dist+31)/92.f;
            const float thickness=lerp(span,.93f,ease(dist,2,18));
            const float angle=dist>0?atan2f(dx,-dy)*57.2957795f:0;
            layer(Image::arm,base.part(ax+dx*.5f,ay+dy*.5f,angle,thickness,span),255,clip);
        }
        if(p.steam>0)layer(Image::cup,base.part(mugX,p.fy,-3+4*swing(age,2490),mugScale,mugScale),255,clip+9);
        if(p.snowball>.04f)layer(Image::mote,base.part(p.fx,p.fy,age*.21f,p.snowball,p.snowball));
        if(p.catching)layer(Image::glint,base.part(p.fx,p.fy,p.spin,.85f,.85f));
        if(p.plane)layer(Image::kite,face.part(p.fx,p.fy,p.spin),round(255*p.plane));
        for(int d:{-1,1}){
            auto &a=p.arms[d==1];
            auto point=base.part(a.x,a.y,a.rotation,d*a.scale,a.scale);
            if(home){
                const int k=d==1;
                pal.handX[k]=round(point.x);pal.handY[k]=round(point.y);
                if(point.y>189)shade(pal.handX[k],224,24,4,rgb(0x642834),140);
            }
            layer(a.open?Image::beans:Image::paw,point);
        }
        if(p.surprised)layer(Image::dash,face.part(97,-36,5,.88f,.88f));
        if(p.cosy>.69f){
            const int64_t tick=scene==Story::Bed?w.now:age;
            for(int i=0;i<2;i++){
                const float a=float((tick+1100*i)%2390)/2390.f;
                const float size=.37f+.55f*a;
                layer(Image::zzz,base.part(72+23*a,-6-75*a,-18+30*a,size,size),
                      round(255*(1-ease(a,.68f,1))));
            }
            if(p.bubble>.08f)layer(Image::dream,sniffer.part(12+p.bubble*17,-9-p.bubble*23,8,p.bubble,p.bubble),172);
        }
        pop(face,p.burst,Image::mote,11,126);
        pop(face,p.stars,Image::spark,12,144);
        if(p.hearts>=0){
            for(int i=0;i<5;i++){
                const float a=(p.hearts-161*i)/1050.f;
                if(a<0||a>1)continue;
                float s=.54f+.36f*swing(round(a*100),275);
                layer(Image::love,base.part((i%2?1:-1)*(64+6*i+19*a),12-100*a,20*swing(i*250+age,1160),s,s),
                      round(255*(1-ease(a,.65f,1))));
            }
        }
    }
