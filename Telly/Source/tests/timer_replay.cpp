// Synthetic phonemes and graph IDs returned on ESP32-S3, never microphone data.
// Evaluate the timer decision layer on the saved observations independently.
#include "timer_graph.hpp"
#include <cstdio>
#include <cassert>
using namespace willow::timer_words;
int main(){
    struct Case{int number,id;const char *raw;int expected;};
    static const Case bank[]={
        {0,0," SfcN MgNcT",420},
        {1,0," Sf c TiMk FeR NiNm SfKcNDZ",90},
        {2,0," gN tk gN c ha",5400},
        {3,0," jcf MgNcT TiMk",420},
        {4,0,"fT c TiM cV c To MgNcTS jaN vkDm SfKcNDcNZ",150},
        {5,0,"f c TiMk",-1},
        {6,120,"",150},
        {7,135,"",45},
        {8,0," jaT jc TWfNTm vRm MgNcT TiMk",1380},
        {9,0," STnRTcD TiMg jc WcN tk cND FgFmN MgNcT",4500},
        {10,0," c TiMk FeR WcN MgNcT",60},
        {11,105,"",15},
        {12,0,"fT gT TfN MgNcT TiMk",600},
        {13,0,"f c TiMk FeR TWfNTm FiV MgNcT",1500},
        {14,100,"",10},
        {15,151,"",3600},
        {16,175,"",90},
        {17,0,"iV MgNcT",300},
        {18,0," hm jc TiM cV Pk haPcN aN tk",1800},
        {19,0," SfD c TiM cV c FeRTm FiVaKcN",45},
        {20,0,"f c vkDm SfKcND TiMk",30},
        {21,0," vRm MgNcTS",180},
        {22,180," c MgNcT gN c ha",90},
        {23,93," WcN MgNcTfRmm SfKcND",90},
        {24,0," jaT c TiMk FeR TWfLV MgNcT",720},
        {25,0," TWfNTm vRm MgNcT",1380},
        {26,0," jc c TiMk FeR SfVcN MgNcTS",420},
        {27,103," vkDm SfKcND",30},
        {28,0," FeR tk",14400},
        {29,0," dT MgNcT",480},
        {30,0," To tk TfN MgNcTS jc NiNaK",7809},
        {31,0," FgKSTmN MgNcTS",960},
        {32,140,"",50},
        {33,0," STnRTcD TiM cVcN tk",3600},
        {36,140," SgKSm SfKcND",60},
        {50,0," SfVcN gN c haF MgNcTS",450},
        {53,0," WfNm FiV tkZ",-2},
        {39,91,"",1},
        {1000,97,"",7},
        {1001,105,"",15},
        {1002,120,"",30},
        {1003,149,"",59},
        {1004,0," WcN MgNcTS",60},
        {1005,0," vRm MgNcTS",180},
        {1006,0," NiN MgNcTS",540},
        {1007,0," TWfNTm WcN MgNcTS",1260},
        {1008,0," vkDm vRm MgNcTS",1980},
        {1009,0," FeRTm FiV MgNcTS",2700},
        {1010,0," FgFTm dT MgNcTS",3480},
        {1011,151,"",3600},
        {1012,0," vRm tkZ",10800},
        {1013,162,"",43200},
        {1014,0," TWfNTm FeR tkZ",86400},
    };
    int correct=0,retry=0,incorrect=0;
    for(const auto &s:bank){
        Result r;r.observe(s.raw,256,s.id);
        int value=r.resolve();
        if(value==s.expected)++correct;
        else if(value<=0){++retry;std::printf("Retry %d\n",s.number);}
        else{++incorrect;std::printf("Mismatch %d, expected %d got %d\n",s.number,s.expected,value);}
    }
    std::printf("Replay from first synthetic chip run. %d correct, %d inconclusive, %d incorrect.\n",correct,retry,incorrect);
    assert(correct>=45 && incorrect<=1);
}
