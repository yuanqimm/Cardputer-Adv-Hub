#include "app/SshApp.h"
#include "core/SshService.h"
#include "core/Ui.h"
#include <algorithm>
#include <cctype>
#include <cstring>

namespace SshApp {
using SshService::Scene;

void leave() { SshService::disconnect(); }

bool onInput(const InputEvent& e) {
    const char key = static_cast<char>(std::tolower(static_cast<unsigned char>(e.key)));
    const bool back = !e.repeat && (key == 'q' || key == 27 || key == '\b' || e.code == 0x29);
    const Scene scene = SshService::scene();
    switch (scene) {
    case Scene::Terminal:
        if (!e.fn || e.code) SshService::sendInput(e);
        return false;
    case Scene::WifiPassword: SshService::editPassword(e); return false;
    case Scene::Login: SshService::editSsh(e); return false;
    case Scene::Trust:
        if (!e.repeat && key == 't') SshService::trustServer();
        else if (back) SshService::cancel();
        return false;
    case Scene::Scanning: case Scene::Connecting:
        if (back) SshService::cancel();
        return false;
    case Scene::Saved: case Scene::Networks:
        if (back) SshService::cancel();
        else if (e.code == 0x52 || key == 'w' || key == 'k') SshService::moveSelection(-1);
        else if (e.code == 0x51 || key == 's' || key == 'j') SshService::moveSelection(1);
        else if (!e.repeat && key == '\n') SshService::selectCurrent();
        else if (!e.repeat && key == 'c') SshService::scanWifi();
        else if (!e.repeat && key == 'h') SshService::showSaved();
        else if (!e.repeat && key == 'd') SshService::connect();
        return false;
    case Scene::WifiInfo: case Scene::Home:
        if (back) return true;
        if (e.repeat) return false;
        if (key == 'c' || (key == '\n' && scene == Scene::Home)) SshService::scanWifi();
        else if (key == '\n' || key == 'i') SshService::beginSshSetup();
        else if (key == 'h') SshService::showSaved();
        else if (key == 'e') SshService::changeWifiPassword();
        else if (key == 'd') SshService::connect();
        return false;
    }
    return false;
}

void draw() {
    const Scene scene = SshService::scene();
    Ui::header("SSH Terminal",Ui::Icon::Terminal);
    if(scene == Scene::Terminal) {
        // PTY is exactly 38 columns: reserve 228 pixels, without ellipsis.
        for(uint8_t row=0;row<12;++row)
            Ui::label(6,22+row*8,228,SshService::terminalRow(row),Ui::text(),Ui::background());
        Ui::footer("Fn+Q:home"); return;
    }
    if(scene == Scene::Trust) {
        Ui::line(25,"Verify server fingerprint",Ui::warning());
        Ui::panel(5,40,230,39);
        char part[33];
        memcpy(part,SshService::fingerprint(),32); part[32]=0;
        Ui::label(10,47,220,part,Ui::text(),Ui::surface());
        memcpy(part,SshService::fingerprint()+32,32); part[32]=0;
        Ui::label(10,63,220,part,Ui::text(),Ui::surface());
        Ui::line(88,SshService::status(),Ui::muted());
        Ui::line(107,"Trust only a known server",Ui::warning());
        Ui::footer("T:trust & save  BS:cancel"); return;
    }
    if(scene == Scene::WifiPassword || scene == Scene::Login) {
        const bool wifi=scene == Scene::WifiPassword;
        Ui::header(wifi?"Wi-Fi password":"SSH Login",Ui::Icon::Terminal);
        Ui::line(26,wifi?SshService::passwordSsid():SshService::status(),Ui::muted());
        Ui::line(46,wifi?"Password":SshService::sshFieldName());
        Ui::card(6,60,228,30);
        Ui::canvas().drawRoundRect(6,60,228,30,3,Ui::accent());
        const char* value=wifi?SshService::passwordDisplay():SshService::sshEditDisplay();
        const size_t length=strlen(value);
        Ui::label(12,71,216,value+(length>36?length-36:0),Ui::text(),Ui::surface());
        Ui::line(102,SshService::status(),Ui::warning());
        Ui::footer(wifi?"Enter:join BS:edit Esc:cancel":"Enter:next BS:edit Esc:cancel"); return;
    }
    if (scene == Scene::Scanning || scene == Scene::Connecting) {
        Ui::line(42,SshService::status(),Ui::info());
        Ui::footer("BS:cancel  Fn+Q:home");
        return;
    }
    if(scene == Scene::Networks) {
        Ui::header("Wi-Fi scan");
        const uint8_t count=SshService::wifiCount(), current=SshService::wifiSelected();
        if(!count) {
            Ui::line(35,SshService::status(),Ui::warning());
            Ui::line(60,"C:scan again  H:saved");
        } else {
            constexpr uint8_t visible=5;
            const uint8_t start=count<=visible?0:std::min<int>(std::max<int>(0,current-2),count-visible);
            char summary[40]; snprintf(summary,sizeof(summary),"Networks  %u/%u",current+1,count);
            Ui::line(23,summary,Ui::muted());
            for(uint8_t row=0;row<visible && start+row<count;++row) {
                const uint8_t i=start+row; const int y=36+row*16;
                const bool active=i==current;
                const uint16_t bg=active?Ui::selected():Ui::surface(), fg=active?Ui::onSelected():Ui::text();
                Ui::card(5,y,227,14,active);
                Ui::label(10,y+3,156,SshService::wifiName(i),fg,bg);
                Ui::label(170,y+3,6,SshService::wifiSecured(i)?"*":"",fg,bg);
                char signal[12]; snprintf(signal,sizeof(signal),"%ld",static_cast<long>(SshService::wifiRssi(i)));
                Ui::label(184,y+3,42,signal,fg,bg);
            }
            Ui::scrollBar(236,36,78,start,visible,count);
        }
        Ui::footer("W/S:select Enter:join C:scan H:saved"); return;
    }
    if(scene == Scene::Saved) {
        Ui::header("Saved connections",Ui::Icon::Terminal);
        const uint8_t count=SshService::savedCount();
        if(!count) {
            Ui::line(34,SshService::status(),Ui::muted());
            Ui::line(58,"C:scan Wi-Fi  D:SD config");
        } else {
            for(uint8_t i=0;i<count && i<6;++i) {
                const int y=24+i*15; const bool active=i==SshService::savedSelected();
                const uint16_t bg=active?Ui::selected():Ui::surface(),fg=active?Ui::onSelected():Ui::text();
                Ui::card(5,y,230,13,active);
                Ui::label(10,y+3,91,SshService::savedSsid(i),fg,bg);
                Ui::label(109,y+3,120,SshService::savedTarget(i),fg,bg);
            }
        }
        Ui::footer("W/S:select Enter:join C:scan"); return;
    }
    if(scene == Scene::WifiInfo) {
        Ui::header("Wi-Fi connected");
        Ui::canvas().fillCircle(11,27,3,Ui::success());
        char summary[40];
        snprintf(summary,sizeof(summary),"CONNECTED    RSSI %ld",static_cast<long>(SshService::wifiSignal()));
        Ui::label(20,23,212,summary,Ui::text(),Ui::background());
        Ui::panel(5,36,230,60);
        const char* labels[]={"SSID","IP","GW","MASK","DNS"};
        const char* values[]={SshService::wifiSsid(),SshService::wifiIp(),SshService::wifiGateway(),
            SshService::wifiSubnet(),SshService::wifiDns()};
        for(int i=0;i<5;++i) {
            Ui::label(11,39+i*11,30,labels[i],Ui::muted(),Ui::surface());
            Ui::label(47,39+i*11,182,values[i],Ui::text(),Ui::surface());
        }
        Ui::line(98,SshService::status(),Ui::muted());
        Ui::card(6,108,228,12,true);
        Ui::label(78,110,150,"OK: SSH login",Ui::onSelected(),Ui::selected());
        Ui::footer("C:scan H:saved E:password Fn+Q:home"); return;
    }
    Ui::line(26,SshService::status(),Ui::warning());
    Ui::card(6,45,228,22,true);
    Ui::label(14,52,212,"OK: Scan Wi-Fi",Ui::onSelected(),Ui::selected());
    Ui::card(6,72,228,20);
    Ui::label(14,78,212,"H: Saved connections",Ui::text(),Ui::surface());
    Ui::line(104,"D:SD config  E:retry password",Ui::muted());
    Ui::footer("Fn+Q:home");
}
}
