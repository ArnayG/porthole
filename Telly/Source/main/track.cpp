#include "track.hpp"
#include <strings.h>

namespace port { namespace titles {
namespace {
bool space(char c){return static_cast<unsigned char>(c)<=32;}
bool starts(const char *p,const char *end,const char *key){
    size_t n=std::strlen(key);
    return size_t(end-p)>=n && !strncasecmp(p,key,n);
}
bool same(const char *p,size_t n,const char *key){
    return n==std::strlen(key)&&!strncasecmp(p,key,n);
}
// Decode UTF-8, also allowing the single-byte Latin-1 and Windows-1252
// punctuation found on older stations. Never read past a metadata field.
unsigned rune(const char *&p,const char *end){
    unsigned c=uint8_t(*p++);
    if(c>=194&&c<=244){
        int n=c<224?1:c<240?2:3;
        unsigned value=c&(63>>n);
        bool valid=end-p>=n;
        for(int i=0;valid&&i<n;++i){
            unsigned v=uint8_t(p[i]);
            valid=(v&192)==128;value=value*64+(v&63);
        }
        if(valid&&(n!=2||value>=2048)&&(n!=3||value>=65536)&&
           value<=0x10ffff&&!(value>=0xd800&&value<=0xdfff)){
            p+=n;return value;
        }
    }
    return c;
}
unsigned entity(const char *&p,const char *end){
    const char *q=p;
    while(q<end&&*q!=';'&&q-p<10)++q;
    if(q==end||*q!=';')return '&';
    unsigned c=0;
    if(same(p,q-p,"amp"))c='&';
    else if(same(p,q-p,"quot"))c='"';
    else if(same(p,q-p,"apos"))c=39;
    else if(same(p,q-p,"nbsp"))c=32;
    else if(same(p,q-p,"ndash")||same(p,q-p,"mdash"))c=0x2013;
    else if(q>p+1&&*p=='#'){
        const char *d=p+1;unsigned radix=10;
        if(*d=='x'||*d=='X'){++d;radix=16;}
        while(d<q){
            char k=*d++;
            unsigned digit=k>='0'&&k<='9'?k-'0':k>='A'&&k<='F'?k-'A'+10:k>='a'&&k<='f'?k-'a'+10:99;
            if(digit>=radix||c>0x10ffff/radix)return '&';
            c=c*radix+digit;
        }
    }
    if(!c||c>0x10ffff)return '&';
    p=q+1;return c;
}
char display(unsigned u){
    if((u>=33&&u<=126)||(u>=192&&u<256))return char(u);
    if(u==145||u==146||u==0x2018||u==0x2019||u==0x2bc)return 39;
    if(u==147||u==148||u==0x201c||u==0x201d)return '"';
    if(u==150||u==151||(u>=0x2010&&u<=0x2015)||u==0x2212)return '-';
    if(u==0x2022||u==183||u==0x2026)return '.';
    if(u==0x141||u==0x142)return u==0x141?'L':'l';
    if(u==0x160||u==0x161)return u==0x160?'S':'s';
    if(u==0x17d||u==0x17e)return u==0x17d?'Z':'z';
    if((u>=0x300&&u<0x370)||u==0xfeff||u==0x200b)return 0;
    if(u>=0x100&&!(u>=0x2000&&u<0x2070))return '?';
    return ' ';
}
void clean(char *dst,size_t capacity,const char *p,const char *end){
    size_t used=0;
    while(p<end&&used+1<capacity){
        if(*p=='\\'&&p+1<end&&(p[1]==39||p[1]=='"'||p[1]=='\\'))++p;
        unsigned u=rune(p,end);
        if(u=='&')u=entity(p,end);
        char c=display(u);
        if(!c||(c==' '&&(!used||dst[used-1]==' ')))continue;
        dst[used++]=c;
    }
    while(used&&dst[used-1]==' ')--used;
    dst[used]=0;
}
void copy(char *dst,size_t capacity,const char *p){
    while(*p==' ')++p;
    size_t count=std::strlen(p);
    if(count>=capacity){
        std::memcpy(dst,p,capacity-4);std::memcpy(dst+capacity-4,"...",4);
    }else{
        while(count&&p[count-1]==' ')--count;
        std::memcpy(dst,p,count);dst[count]=0;
    }
}
bool useful(const char *s){
    if(!s[0]||s[0]=='{'||s[0]=='['||s[0]=='<'||!strcasecmp(s,"unknown")||
       !strcasecmp(s,"null")||!strcasecmp(s,"undefined")||!strcasecmp(s,"n/a")||
       !strcasecmp(s,"unknown artist")||!strcasecmp(s,"unknown title")||
       !strncasecmp(s,"text=",5)||std::strstr(s,"://"))return false;
    for(;*s;++s)if((*s>='A'&&*s<='Z')||(*s>='a'&&*s<='z')||
                   (*s>='0'&&*s<='9')||uint8_t(*s)>=192)return true;
    return false;
}
void pair(const char *song,const char *who,Track &out){
    out={};
    if(!useful(song))return;
    copy(out.title,sizeof(out.title),song);
    if(useful(who)&&strcasecmp(song,who))copy(out.artist,sizeof(out.artist),who);
}
}
void fields(const char *title,const char *artist,Track &out){
    if(!title)title="";
    if(!artist)artist="";
    char a[192],b[160];
    clean(a,sizeof a,title,title+std::strlen(title));
    clean(b,sizeof b,artist,artist+std::strlen(artist));
    pair(a,b,out);
}
bool parseBlock(const char *s,size_t n,Track &out){
    if(!s||!n||n>4080)return false;
    const char *end=s+n;
    if(auto zero=std::memchr(s,0,n))end=static_cast<const char*>(zero);
    char song[384]{},artist[160]{};
    bool found=false;
    const char *p=s;
    while(p<end){
        while(p<end&&(space(*p)||*p==';'))++p;
        const char *key=p;
        while(p<end&&*p!='='&&*p!=';'&&!space(*p))++p;
        size_t k=p-key;
        while(p<end&&space(*p))++p;
        if(p==end)break;
        if(*p!='='){while(p<end&&*p!=';')++p;continue;}
        ++p;while(p<end&&space(*p))++p;
        char quote=p<end&&(*p==39||*p=='"')?*p++:0;
        const char *first=p;
        while(p<end){
            if(quote&&*p=='\\'&&p+1<end){p+=2;continue;}
            if(!quote&&*p==';')break;
            // Unescaped apostrophes such as O'Neil are commonplace.
            if(quote&&*p==quote){
                const char *q=p+1;while(q<end&&space(*q))++q;
                if(q==end||*q==';')break;
            }
            ++p;
        }
        if(quote&&p==end)break;
        if(same(key,k,"StreamTitle")||same(key,k,"Title")){
            clean(song,sizeof song,first,p);found=true;
        }else if(same(key,k,"StreamArtist")||same(key,k,"Artist")){
            clean(artist,sizeof artist,first,p);
        }
        if(p<end)++p;
    }
    if(!found)return false;
    // Keep hyphens within names and subtitles, and preserve unsplit show
    // names as one line. A station-supplied artist takes precedence.
    const char *name=song;
    if(starts(name,name+std::strlen(name),"Now playing: "))name+=13;
    if(!artist[0]){
        auto *sep=std::strstr(name," - ");
        if(sep&&sep!=name&&sep[3]){
            const size_t count=size_t(sep-name);
            if(count<sizeof artist){
                std::memcpy(artist,name,count);artist[count]=0;
                name=sep+3;
            }
        }
    }
    pair(name,artist,out);
    return true;
}
}}
