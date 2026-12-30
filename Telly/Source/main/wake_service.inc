// Included only in the ESP audio implementation. The recognition worker is
// the single owner of the extractor and both personal reference patterns.
// Requests and responses carry a generation, so leaving a page or muting the
// microphone invalidates stale samples and completions.
using port::Lesson;
using port::Answer;
struct WakeWorker {
    telly::Extractor analysis{};
    telly::Profile saved{},draft{};
    telly::Pattern candidate{};
    telly::Gain gain{};
    nvs_handle_t prefs=0;
    int trained=0;
    unsigned current=0;
    std::atomic<bool> enrolled{false};
    std::atomic<unsigned> task{unsigned(Lesson::Reset)},result{0};
    std::atomic<int> strength{1},meter{0};
    static Lesson mode(unsigned ticket){return Lesson(ticket&255u);}
    void open(){
        if(nvs_open("telly_wake",NVS_READWRITE,&prefs)!=ESP_OK)return;
        size_t n=sizeof(saved);
        if(nvs_get_blob(prefs,"pair",&saved,&n)!=ESP_OK || n!=sizeof(saved)||!saved.valid())saved={};
        enrolled=saved.valid();
    }
    void clearStream(){
        candidate={};gain={};analysis.reset();meter=0;
    }
    void clearDraft(){draft={};trained=0;}
    bool persist(){
        if(!prefs||trained!=2||!draft.valid())return false;
        if(nvs_set_blob(prefs,"pair",&draft,sizeof(draft))!=ESP_OK||nvs_commit(prefs)!=ESP_OK)return false;
        telly::Profile check{};
        size_t n=sizeof(check);
        if(nvs_get_blob(prefs,"pair",&check,&n)!=ESP_OK||n!=sizeof(check)||
           std::memcmp(&draft,&check,n)!=0)return false;
        saved=check;enrolled=true;clearDraft();return true;
    }
    bool erase(){
        if(!prefs)return false;
        auto rc=nvs_erase_key(prefs,"pair");
        if((rc!=ESP_OK&&rc!=ESP_ERR_NVS_NOT_FOUND)||nvs_commit(prefs)!=ESP_OK)return false;
        size_t n=0;if(nvs_get_blob(prefs,"pair",nullptr,&n)!=ESP_ERR_NVS_NOT_FOUND)return false;
        clearDraft();saved={};enrolled=false;return true;
    }
    // Called only from the screen task.
    void control(port::World &w){
        auto &h=w.hw;h.learned=enrolled;h.learnAvailable=prefs!=0;
        h.signal=port::clamp(meter.load(),0,100);
        strength=w.sensitivity;
        unsigned old=task.load();
        auto finished=result.load();
        if((finished>>8)==old && w.lesson==mode(old) && w.lesson!=Lesson::None){
            w.finishLesson(Answer(finished&255u));
        }
        const auto desired=w.page==Page::Teach&&w.voice?w.lesson:Lesson::Reset;
        const auto next=desired==Lesson::None&&w.takes==0?Lesson::Clear:desired;
        if(mode(old)==next)return;
        live=false;once=false;requestOnce=false;invalidateVoice();
        task=((old+256)&0x00ffff00u)|unsigned(next);
    }
    // Called only from the recognition worker.
    void reply(Answer a){
        if(task==current)result=(current<<8)|unsigned(a);
    }
    void sync(){
        const auto token=task.load();
        if(token==current)return;
        clearRecognition();clearStream();current=token;
        const Lesson action=mode(token);
        if(action==Lesson::Reset||action==Lesson::First||action==Lesson::Clear)clearDraft();
        if(action==Lesson::Save)reply(persist()?Answer::Good:Answer::Failed);
        if(action==Lesson::Forget)reply(erase()?Answer::Good:Answer::Failed);
    }
    bool running()const{return mode(current)==Lesson::Reset;}
    Command process(Input &block,bool shortcut){
        const Lesson action=mode(current);
        const bool personal=action!=Lesson::Reset;
        if(task!=current|| (personal&&(!port::recording(action)||(result.load()>>8)==current)))return Command::Invalid;
        int level=0;
        for(int16_t s:block.samples)level=port::max(level,s<0?-int(s):int(s));
        meter=port::max(meter.load()-4,port::min(100,level/49));
        const bool extracting=personal||saved.valid();
        bool activated=false;
        int sensitivity=strength.load();
        if(extracting&&!awaitingCommand()&&analysis.push(block.samples,candidate)){
            if(action==Lesson::First){
                draft.take[0]=candidate;trained=1;reply(Answer::Good);return Command::Invalid;
            }
            if(action==Lesson::Second){
                if(trained!=1||telly::distance(draft.take[0],candidate)>405)reply(Answer::Different);
                else{draft.take[1]=candidate;draft.magic=telly::Profile::code;trained=2;reply(Answer::Good);}
                return Command::Invalid;
            }
            const auto &p=action==Lesson::Check&&trained==2?draft:saved;
            activated=telly::match(p,candidate,sensitivity);
            if(action==Lesson::Check){
                reply(activated?Answer::Personal:Answer::Different);return Command::Invalid;
            }
        }
        if(action==Lesson::First||action==Lesson::Second)return Command::Invalid;
        // A trial of a freshly learned pattern must pass on its own. Do not
        // let the built-in word or the previous profile mask a poor match.
        if(action==Lesson::Check && trained==2)return Command::Invalid;
        gain.apply(block.samples,frames,sensitivity);
        configureWake(sensitivity);
        const auto command=recognize(block.samples,frames,shortcut||activated);
        if(action==Lesson::Check){
            if(awaitingCommand()){reply(Answer::Default);clearRecognition();}
            return Command::Invalid;
        }
        if(command!=Command::Invalid)analysis.reset();
        return command;
    }
};
WakeWorker *wake=nullptr;
