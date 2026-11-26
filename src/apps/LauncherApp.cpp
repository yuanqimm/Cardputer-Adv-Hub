#include "app/App.h"
#include "EousIdle.h"
#include "app/SdStorage.h"
#include "app/Recorder.h"
#include "core/Ui.h"
#include "core/Storage.h"
#include "core/AppSettings.h"
#include "core/KeyboardManager.h"
#include "core/UsbKeyboardService.h"
#include "core/BleKeyboardService.h"
#include "core/IrRemote.h"
#include "app/SshApp.h"
#include "core/UsbStorageService.h"
#include "media/MediaPlayer.h"
#include "media/VideoPlayer.h"
#include <cstring>
#include <cctype>
#include <algorithm>

class LauncherApp final : public App {
public:
    const char* title() const override { return "Cardputer Adv Hub"; }
    bool update() override {
        if (!UsbStorageService::hostActive()) confirmUsbStop_=false;
        if (screen_==4) SdStorage::update();
        if (screen_==7) Recorder::update();
        if (screen_ != Desktop) return false;
        const uint32_t now = millis();
        if (!idleStarted_) {
            idleStarted_ = true;
            idleSince_ = now;
        }
        if (now - idleSince_ < EousIdle::cycle[idleStep_].ms) return false;
        idleSince_ = now;
        idleStep_ = (idleStep_ + 1) % (sizeof(EousIdle::cycle) / sizeof(EousIdle::cycle[0]));
        return true;
    }
    void onInput(const InputEvent& e) override {
        if(e.type!=InputType::Key) return;
        // The file editor owns printable keys and confirms unsaved text on exit.
        if(screen_==4) {
            const auto exit = SdStorage::onInput(e);
            if (exit != SdStorage::Exit::None) leaveApp(exit == SdStorage::Exit::Home ? Desktop : (irPicker_ ? 3 : Menu));
            return;
        }
        const char key=static_cast<char>(tolower(static_cast<unsigned char>(e.key)));
        if(screen_==7) {
            const bool leave = (e.fn && key=='q') || key=='\b' || key==27;
            Recorder::onInput(e);
            if (leave && !e.repeat) leaveApp(e.fn && key == 'q' ? Desktop : Menu);
            return;
        }
        if(e.fn && key=='q') { if(!e.repeat) leaveApp(Desktop); return; }
        if(screen_==2) {
            if(e.fn && !e.repeat) {
                if(key=='m') KeyboardManager::cycleMode();
                if(key=='d') diagnostics_=!diagnostics_;
                if(key=='r') BleKeyboardService::resetPairings();
            }
            return;
        }
        if (screen_ == 1) {
            if (SshApp::onInput(e)) leaveApp(Menu);
            return;
        }
        if (screen_ == Desktop) {
            if (!e.repeat && (e.key == '\n' || right(e,key))) enter(Menu);
            return;
        }
        const bool back = key == 'q' || key == '\b' || key == 27;
        if (screen_ == Menu) {
            if (up(e,key)) selected_ = (selected_ + 5) % 6;
            else if (down(e,key)) selected_ = (selected_ + 1) % 6;
            else if ((back || left(e,key)) && !e.repeat) enter(Desktop);
            else if ((e.key == '\n' || right(e,key)) && !e.repeat) {
                const uint8_t pages[] = {1,2,3,4,7,5};
                enter(pages[selected_]);
            }
            return;
        }
        if (back && !e.repeat) {
            if (screen_ == 6 && confirmUsbStop_) confirmUsbStop_ = false;
            else if (screen_ == 6) enter(5);
            else leaveApp(Menu);
            return;
        }
        if(screen_==3 && !e.repeat) {
            if (key == 'o') { enter(4, true); return; }
            const int count = IrRemote::buttonCount();
            if (count && e.key == '\n') IrRemote::sendButton(irButton_);
            else if (count && left(e,key)) irButton_ = (irButton_ + count - 1) % count;
            else if (count && right(e,key)) irButton_ = (irButton_ + 1) % count;
            else if (count && up(e,key) && irButton_ >= 3) irButton_ -= 3;
            else if (count && down(e,key) && irButton_ + 3 < count) irButton_ += 3;
            else if(key>='1' && key<='9' && key-'1'<IrRemote::buttonCount()) { irButton_=key-'1'; IrRemote::sendButton(irButton_); }
            if(key=='n') { IrRemote::nextProfile(); irButton_=0; }
            if(key=='b') { IrRemote::previousProfile(); irButton_=0; }
            if(key=='r') { IrRemote::loadProfile(); irButton_=0; }
        } else if(screen_==5) {
            if(up(e,key)) setting_=(setting_+3)%4;
            else if(down(e,key)) setting_=(setting_+1)%4;
            else if(e.key=='\n' && !e.repeat && setting_==3) { confirmUsbStop_=false; enter(6); }
            else if(e.key=='+' || e.key=='=' || e.code==0x4f) adjust(1);
            else if(e.key=='-' || e.code==0x50) adjust(-1);
        } else if(screen_==6 && !e.repeat) {
            if (confirmUsbStop_) {
                if (key=='y') { UsbStorageService::setEnabled(false); confirmUsbStop_=false; }
                else if (key=='n') confirmUsbStop_=false;
            } else if(e.key=='\n') {
                if (UsbStorageService::hostActive()) confirmUsbStop_=true;
                else UsbStorageService::setEnabled(true);
            }
        }
    }
    void draw() override {
        Ui::clear();
        switch(screen_) {
        case Desktop: drawDesktop(); break;
        case Menu: drawMenu(); break;
        case 1: SshApp::draw(); break;
        case 2: drawKeyboard(); break;
        case 3: drawIr(); break;
        case 4: SdStorage::draw(); break;
        case 5: drawSettings(); break;
        case 6: drawUsbStorage(); break;
        case 7: Recorder::draw(); break;
        }
        Ui::present();
    }
private:
    static constexpr uint8_t Desktop = 0, Menu = 8;
    uint8_t idleStep_ = 0;
    uint32_t idleSince_ = 0;
    bool idleStarted_ = false;
    uint8_t screen_=Desktop,selected_=0,setting_=0,irButton_=0;
    bool irPicker_=false;
    bool diagnostics_=false;
    bool confirmUsbStop_=false;
    static bool up(const InputEvent& e,char key) { return e.code==0x52 || key=='w' || key=='k'; }
    static bool down(const InputEvent& e,char key) { return e.code==0x51 || key=='s' || key=='j'; }
    static bool left(const InputEvent& e,char key) { return e.code==0x50 || key=='a'; }
    static bool right(const InputEvent& e,char key) { return e.code==0x4f || key=='d'; }
    void leaveApp(uint8_t destination) {
        if(screen_==1) SshApp::leave();
        if(screen_==4) SdStorage::end();
        if(screen_==7) Recorder::end();
        enter(destination);
    }
    void enter(uint8_t page, bool irPicker = false) {
        irPicker_ = irPicker;
        screen_=page;
        if (page == Desktop) {
            idleStep_ = 0;
            idleStarted_ = false;
        }
        KeyboardManager::setActive(page==2);
        if(page==4) SdStorage::begin(irPicker);
        if(page==7) Recorder::begin();
    }
    void adjust(int direction) {
        if(setting_==0) AppSettings::setBrightness(AppSettings::brightness()+direction*16);
        if(setting_==1) MediaPlayer::setVolume(constrain(AppSettings::volume()+direction*5,0,100));
        if(setting_==2) AppSettings::setVideoFps(AppSettings::videoFps()+direction);
    }
    void drawDesktop() {
        Ui::header("Cardputer Hub");
        const uint16_t colors[] = {Ui::background(), 0x1082, 0x4208, 0xff59, 0xfb84, 0xc746};
        const auto& rows = EousIdle::rows[EousIdle::cycle[idleStep_].frame];
        for (int y = 0; y < 100; ++y) {
            const uint16_t row = rows[y];
            for (uint16_t pos = EousIdle::offsets[row]; pos < EousIdle::offsets[row + 1]; pos += 3) {
                const uint8_t* run = EousIdle::runs + pos;
                Ui::canvas().fillRect(76 + run[0], 20 + y, run[1], 1, colors[run[2]]);
            }
        }
        Ui::footer("Enter: applications");
    }
    void drawMenu() {
        Ui::header("Applications");
        const char* names[] = {"SSH Terminal","Keyboard","IR Remote","SD Storage","Recorder","Settings"};
        const Ui::Icon marks[] = {Ui::Icon::Terminal,Ui::Icon::Keyboard,Ui::Icon::Infrared,
                                  Ui::Icon::Storage,Ui::Icon::Recorder,Ui::Icon::Settings};
        const int first = std::max(0, static_cast<int>(selected_) - 3);
        for (int row = 0; row < 4; ++row) {
            const int i = first + row, y = 21 + row*24;
            const bool active = i == selected_;
            const auto fg = active ? Ui::onSelected() : Ui::text();
            const auto bg = active ? Ui::selected() : Ui::surface();
            Ui::card(4,y,226,23,active);
            Ui::icon(marks[i],12,y+3,fg);
            Ui::label(40,y+7,175,names[i],fg,bg);
        }
        Ui::scrollBar(235,22,94,first,4,6);
        Ui::footer("Up/Down:select  Enter:OK  BS:back");
    }
    void drawKeyboard() {
        Ui::header("Keyboard",Ui::Icon::Keyboard);
        if(diagnostics_) {
            Ui::line(26,BleKeyboardService::status(),Ui::info());
            Ui::line(46,BleKeyboardService::diagnostic());
            Ui::line(64,BleKeyboardService::counters());
            Ui::line(91,"Fn+R: clear all BLE pairings",Ui::warning());
            Ui::footer("Fn+D:back  Fn+Q:home");
        } else {
            Ui::line(23,"SEND TO",Ui::muted());
            Ui::card(6,35,228,22,true);
            Ui::label(13,42,214,KeyboardManager::modeName(),Ui::onSelected(),Ui::selected());
            Ui::card(6,62,228,38);
            Ui::canvas().fillCircle(13,72,2,UsbKeyboardService::connected()?Ui::success():Ui::muted());
            Ui::label(22,68,205,UsbKeyboardService::connected()?"USB: connected":"USB: not connected",Ui::text(),Ui::surface());
            Ui::canvas().fillCircle(13,89,2,KeyboardManager::bleConnected()?Ui::success():Ui::muted());
            Ui::label(22,85,205,BleKeyboardService::status(),Ui::text(),Ui::surface());
            Ui::line(108,"Pair: Cardputer Hub N2",Ui::muted());
            Ui::footer("Fn+M:mode Fn+D:info Fn+Q:home");
        }
    }
    void drawIr() {
        Ui::header("IR Remote",Ui::Icon::Infrared);
        char device[40];
        snprintf(device,sizeof(device),"%u/%u  %s",IrRemote::profileIndex()+1,IrRemote::profileCount(),IrRemote::profileName());
        Ui::line(23,device);
        char protocol[40];
        if(strcmp(IrRemote::protocolName(),"RAW")==0)
            snprintf(protocol,sizeof(protocol),"RAW  %ukHz",IrRemote::profileFrequency());
        else snprintf(protocol,sizeof(protocol),"%s  Addr:0x%X",IrRemote::protocolName(),IrRemote::profileAddress());
        Ui::line(35,protocol,Ui::muted());
        for(uint8_t i=0;i<IrRemote::buttonCount();++i) {
            const int x=5+(i%3)*78,y=48+(i/3)*19;
            const bool active=i==irButton_;
            Ui::card(x,y,74,16,active);
            char label[24]; snprintf(label,sizeof(label),"%u %s",i+1,IrRemote::buttonLabel(i));
            Ui::label(x+4,y+4,66,label,active?Ui::onSelected():Ui::text(),active?Ui::selected():Ui::surface());
        }
        Ui::line(109,IrRemote::status(),Ui::warning());
        Ui::footer("O:.ir files OK:send B/N:device BS:back");
    }
    void drawSettings() {
        Ui::header("Settings",Ui::Icon::Settings);
        const char* labels[]={"Brightness","Volume","Video FPS","USB SD sharing"};
        char values[4][12];
        snprintf(values[0],sizeof(values[0]),"%u%%",AppSettings::brightness()*100/255);
        snprintf(values[1],sizeof(values[1]),"%u%%",AppSettings::volume());
        snprintf(values[2],sizeof(values[2]),"%u",AppSettings::videoFps());
        snprintf(values[3],sizeof(values[3]),"%s >",UsbStorageService::hostActive()?"ON":"OFF");
        for(int i=0;i<4;++i) {
            const int y=24+i*21; const bool active=i==setting_;
            const uint16_t bg=active?Ui::selected():Ui::surface(),fg=active?Ui::onSelected():Ui::text();
            Ui::card(5,y,230,18,active);
            Ui::label(11,y+5,110,labels[i],fg,bg);
            if(i==0) Ui::progress(126,y+7,58,AppSettings::brightness()*100/255,active?fg:Ui::accent());
            Ui::label(195,y+5,36,values[i],fg,bg);
        }
        char status[40]; snprintf(status,sizeof(status),"SD:%s  RAM:%uK",Storage::available()?"ready":"absent",ESP.getFreeHeap()/1024);
        Ui::line(110,status,Ui::muted());
        Ui::footer(setting_==3?"Enter:USB sharing  Fn+Q:home":"W/S:select +/-:change Fn+Q:home");
    }
    void drawUsbStorage() {
        Ui::header("USB SD sharing",Ui::Icon::Usb);
        if(confirmUsbStop_) {
            Ui::line(30,"Eject SD on computer first",Ui::warning());
            Ui::panel(6,47,228,44);
            Ui::label(13,55,214,"Y: Stop sharing",Ui::text(),Ui::surface());
            Ui::label(13,74,214,"N: Keep sharing",Ui::text(),Ui::surface());
            Ui::line(104,"Wait for PC writes to finish",Ui::muted());
            Ui::footer("Y:stop  N:cancel  Fn+Q:home"); return;
        }
        const bool sharing=UsbStorageService::hostActive();
        Ui::card(76,25,88,29,true);
        Ui::label(sharing?102:96,32,62,sharing?"ON":"OFF",Ui::onSelected(),Ui::selected(),2);
        Ui::line(61,UsbStorageService::status(),sharing?Ui::success():Ui::muted());
        Ui::line(75,sharing?"Computer owns SD":"Device owns SD");
        Ui::line(89,sharing?"Safely eject on PC to finish":"Connect USB to share files",Ui::muted());
        Ui::card(6,103,228,16,true);
        Ui::label(14,107,212,sharing?"Enter: stop sharing":"Enter: share with PC",Ui::onSelected(),Ui::selected());
        Ui::footer("Fn+Q:home (keeps sharing state)");
    }
};
App* createLauncherApp() { return new LauncherApp(); }
