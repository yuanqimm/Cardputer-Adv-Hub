# Cardputer Adv Hub

M5Stack Cardputer-Adv 的 SSH 终端、USB/BLE 双模键盘、红外遥控和 SD 文件管理中心。开发环境为 VS Code + PlatformIO + Arduino，保留后续 ESP-IDF + Arduino Component 的迁移路线。当前是逐步完善的固件，不把编译通过视作所有硬件功能已经实测。界面采用 Flipper 风格的琥珀色背景、墨色文字和反白选中行。开机进入伊埃斯桌面，按 Enter 打开应用菜单。

## 编译和烧录

```powershell
platformio run
platformio run --target upload --upload-port COM12
platformio device list
platformio device monitor --port COM17 --baud 115200
```

端口以 `platformio device list` 的实际结果为准。正常运行使用 TinyUSB HID + CDC + MSC；最近实测下载端口 COM12、运行端口 COM17（早期为 COM8）。若自动下载握手失败，可按住 G0/BOOT 重新插入 USB 后松开进入下载模式。烧录后若仍停在下载模式，请松开 G0 正常重启。仅看到 ROM CDC/JTAG 或 `waiting for download` 不代表应用崩溃，也不能据此认定 G0 一直被按住。依赖版本固定在 `platformio.ini`。

## 日常操作

| 页面 | 操作 |
|---|---|
| 启动器 | 桌面 Enter 或右方向打开菜单；上下选择，Enter 或右方向进入；菜单左方向、Backspace 或 Esc 回桌面。Settings 固定最后 |
| 全部页面 | **Fn+Q 返回首页**；文本未保存时先确认；离开 SSH 会断开 SSH 会话但保留 Wi-Fi，离开媒体会停止播放；顶部三格图标表示 Wi-Fi 已连接，叉号表示未连接 |
| Keyboard | Fn+M 切换 USB / Bluetooth / 双发，Fn+D 查看诊断，Fn+R 清除全部 BLE 配对 |
| SSH | C 扫描附近 Wi-Fi，W/S 或 Fn 方向键选择，Enter 连接；陌生加密网络会进入密码输入框；Wi-Fi 成功后停留在网络信息页，显示 SSID、IP、网关、子网掩码、DNS 和信号强度；按 Enter 或 I 进入 SSH 主机/IP、用户名、密码输入；H 打开已保存配置；D 使用 SD 配置；E 重新输入当前 Wi-Fi 密码；首次遇到主机时校验指纹后按 T 信任并保存 |
| SD Storage | W/S、K/J 或 Fn 方向键选择，Enter 打开，Backspace/Esc 返回上级，M 操作菜单，R 刷新；根目录 Backspace 返回应用菜单 |
| Recorder | 主页进入录音页；Enter 开始/继续，P 或空格暂停，V 试听，S 保存 WAV；显示录音时间和实时频谱，文件保存到 `/recordings/recNNN.wav` |
| 文件操作 | M 菜单选择新建文件夹/文本、重命名、复制、剪切、粘贴、删除或属性；Ctrl+C/Ctrl+X 复制/剪切，进入目标文件夹后 V 粘贴；删除需 Y 确认 |
| 文本 | Enter 查看，E 编辑，Fn 方向键移动光标，Ctrl+S 保存；Esc 退出编辑，修改未保存时 Y 放弃/N 继续 |
| 音频/视频 | 从文件列表 Enter 打开；P/空格暂停或继续，音频 +/- 音量；Backspace 返回文件列表，播放到尾停止 |
| 红外 | O 从 SD 选择 Flipper `.ir` 遥控器，1–9 发射当前页的按键，左右翻页。在 JSON 遥控器界面用 B/N 切换设备、R 重载配置 |
| 设置（主页最后一项） | W/S 选择，+/- 或 Fn 左右方向键调整；亮度、音量、视频帧率自动保存 |
| USB SD sharing | Settings 第四项，Enter 打开页面，再 Enter 开启；默认 OFF；电脑安全弹出后自动关闭，Fn+Q 返回主页保留当前状态 |

键盘映射：Fn+`;` 上、Fn+`.` 下、Fn+`,` 左、Fn+`/` 右、Fn+反引号 Escape、Fn+Backspace Delete。Opt 映射 Win/Command。USB 支持保持按键直至实际松开，主机负责长按重复；SSH 与菜单支持本地重复。

**只有 Keyboard 页面会向外部 USB/BLE 主机发送按键。** 进入页面时会等待进入键松开，退出时发送释放报告。普通 `q`、`c`、`x`、Backspace 在 Keyboard 和已连接的 SSH 终端中是输入内容，不再被页面快捷键抢占。其余非输入页面仍兼容 Q/Backspace 返回。

## SD 卡

使用 FAT32。将 `sd-card` 下的目录复制到卡根目录，并修改 Wi-Fi/SSH 配置中的占位内容：

```text
/music/hub-demo.wav    两秒、较低幅度的测试音频
/video/               JPEG 图片或原始 MJPEG 文件
/config/wifi.json
/config/ssh.json
/config/ir.json
```

启动时会创建缺失的示例目录，但不会自动写入账号或遥控配置。**SD Storage 从根目录开始浏览，支持进入多级文件夹，并从任意目录打开文件**，不要求媒体必须放在 `/music`、`/video`。

文件夹优先、文件名排序；每批最多保留 64 项以控制内存，超过时选择 `[More files...]` 或按 Fn+右进入下一批，Fn+左返回上一批。普通上下键翻动屏幕内列表。路径最多 240 字节、单个名称最多 120 字节，过长或不兼容 FAT/Windows 的名称不支持；保留 `.hub-tmp`、`.hub-bak` 作为临时/恢复文件。若异常断电留下这些文件，请通过电脑检查恢复，固件不会覆盖它们。

支持新建文件夹和文本、重命名、复制文件、移动文件或文件夹、查看属性，以及删除文件或**空文件夹**；不递归删除或复制文件夹，不覆盖同名目标。复制以分段方式进行，显示进度，可按 Backspace/Esc 取消；退出页面也会取消未完成复制。文本支持 TXT/JSON/INI/CFG/CSV/MD/LOG，最大 4 KiB；支持输入 ASCII、换行、光标编辑，非 ASCII 显示为 `?`，未编辑的 UTF-8 原始字节保留，支持 CRLF。保存先写临时文件，再备份和替换原文件，失败时尝试恢复；这不等于 FAT 断电事务保证。

音频支持 MP3/WAV，显示文件名、播放状态、已输出采样的时长、音量和**文件读取进度**；读取百分比不等于精确的音频时间百分比。P 暂停后可继续同一曲目，播放到尾停止，返回列表选择其他文件。打开播放器前释放目录列表并关闭前一个播放器，以给没有 PSRAM 的设备保留内存。其他格式可以复制/移动/删除，但不提供解码预览。

录音页面使用 Cardputer 内置麦克风，以 16 kHz、16-bit、单声道 PCM 流式写入 SD 卡。录音中的临时文件使用 `.tmp` 后缀，保存完成后才改名为 `.wav`；录音中按 P 暂停、V 试听，试听结束后可按 Enter 继续录音。录音和扬声器试听不能同时运行，页面会自动切换麦克风/扬声器资源。USB SD sharing 开启时录音会被拒绝，避免与电脑同时写入 FAT。

文件管理流程参考 Bruce 文件浏览器，SD 接口参考 M5Stack 官方示例，参考范围及许可证见 [SD Storage 参考与设计](docs/sd-storage-reference.md)。

### USB 读取/写入 SD 卡

USB SD 共享每次开机默认关闭。进入 **Settings → USB SD sharing**（W/S 选择，Enter 打开），在共享页面按 **Enter** 才允许电脑读取/写入 SD 卡。需要已插入 FAT32 SD 卡；未识别到卡时会提示不可用。USB 存储接口一直保留，但关闭状态对电脑报告“无介质”，不能读取卡中的文件。

开启前会停止音乐/视频播放并关闭文件，暂停设备端 SD 扫描以及 SSH/红外配置读取；电脑可以复制、新建、修改和删除文件。Fn+Q 回到主页会保留当前共享状态。完成后在电脑上“安全弹出/弹出”，设备会自动关闭共享并重新挂载 SD、刷新目录；也可以先在电脑弹出，再在共享页面按 Enter、Y 手动关闭（N 取消）。重新共享需要再次按 Enter。共享开关不写入配置，重启后仍为关闭。请勿在电脑写入时拔卡或强行关闭共享。

### 视频格式与转换

支持查看 JPEG、PNG、BMP 图片和播放无音轨的原始 MJPEG。画面会保持比例缩放到视频区域并居中；解码失败时页面会显示对应格式错误。JPEG 需要基线编码，Progressive JPEG、MP4/H.264、普通 AVI、GIF **不能直接播放**，请先转换为基线 JPEG/MJPEG。在电脑安装 ffmpeg 后转换：

```powershell
python tools/convert_video.py input.mp4 output.mjpeg --fps 12
```

转换为 240×96、12 fps，复制到 SD 上任意文件夹（例如 `/video`），在 SD Storage 中打开；设置页选择相同帧率。实际帧率受 SD 卡和解码耗时影响。单帧压缩数据上限 40 KiB，超限显示错误，不无限分配内存。转换脚本拒绝覆盖已有输出文件。普通 JPEG 使用原生 JPEG 解码器显示，过大图片会受显示区域裁剪。

## SSH

`/config/wifi.json`：

```json
{"ssid":"YOUR_WIFI_SSID","password":"YOUR_WIFI_PASSWORD"}
```

`/config/ssh.json`：

```json
{"host":"192.168.1.10","port":22,"user":"YOUR_SSH_USER","password":"YOUR_SSH_PASSWORD"}
```

进入 SSH 页面后按 C 会异步扫描附近 Wi-Fi，列表保留最多 64 个不同 SSID，显示 SSID、信号强度和加密标记，并按当前选中项滚动；扫描不会阻塞界面。选择网络后按 Enter 连接。开放网络可以直接使用，历史中已有密码的网络会自动取用；陌生的加密网络会在屏幕上输入密码，按 Enter 开始连接，Backspace 删除，Fn+Q 取消。密码输入符合 WPA-PSK 的 8–63 个字符或 64 位十六进制格式。

Wi-Fi 连接成功后会停在网络信息页，显示 SSID、IP 地址、网关、子网掩码、DNS 和 RSSI。按 **Enter** 或 **I** 进入 SSH 登录输入：先输入主机名/IP，Enter 后输入用户名，再输入 SSH 密码，最后按 Enter 开始非阻塞握手。重启后 Wi-Fi 自动恢复也只显示网络信息，不会自动打开上次 SSH 终端。主机端口默认 22；需要修改时仍可使用 `ssh.json` 的 `port` 字段。认证成功后才保存这条完整配置。

连接分阶段执行：Wi-Fi、握手、主机指纹、认证、PTY、shell。扫描和连接中按 Backspace 取消当前操作，Fn+Q 返回桌面。Wi-Fi 密码输入时按 Esc 返回原页面，从扫描列表进入时保留光标。首次连接显示服务器 SHA-256 公钥指纹（64 个十六进制字符），请与服务器端实际公钥核对后按 T；信任记录保存至 NVS。SSH 认证成功后，Wi-Fi SSID/密码、主机、端口、用户名、SSH 密码和指纹会保存为最多 6 条历史配置。按 H 打开历史列表，选择后按 Enter 连接已保存的 Wi-Fi，在网络信息页再次按 Enter 确认 SSH 登录信息；已保存的主机指纹不匹配时停止认证，不发送密码。

也可在 `ssh.json` 中配置 `host_key_sha256`，值为事先核验的 64 个十六进制字符指纹；该显式指纹优先于已保存的记录。服务器更换主机密钥后需核验并更新该字段。配置文件应由用户自行保管。

历史配置保存在开发板 NVS，不写回 SD 卡；最多保存 6 条，新增配置达到上限时淘汰最早一条。扫描成功连接过的 Wi-Fi 密码也会保存在 NVS，供下次自动连接。密码仍应按个人设备安全要求管理。当前支持密码认证，尚未加入私钥认证与多主机会话管理。终端为 38 列 × 12 行，支持分段 ANSI 转义、光标定位、清屏/清行、滚屏、CR/LF、退格、Tab、Ctrl+C/D 等、Alt 前缀和方向键；UTF-8 非 ASCII 字符显示替代符。

LibSSH-ESP32 上游示例使用 51200 字节任务栈，本项目相应增加 Arduino 主循环栈；没有 PSRAM，启动 SSH 或媒体前会检查可用堆内存。进入 SSH 时会暂时释放 BLE 协议栈，退出 SSH 后自动恢复 BLE 广播，以给加密握手保留内存。

## 蓝牙 N2

设备名保持 **Cardputer Hub N2**。2026-09-20 用户确认小米 14 连接成功，日志确认加密、保存配对和 HID 订阅成功。N2 使用保存在 NVS 中的固定静态随机地址，普通重启不改变地址；本轮保留这一身份与配对配置。

实现基于 NimBLE-Arduino 1.4.3，提供标准键盘报告、LED 输出、Boot/Report 协议和主机订阅检测。Bonding + Secure Connections、NoInputNoOutput Just Works，不提供 MITM 防护。旧的 `lib/ESP32BLEKeyboard` 仅作参考并已排除编译。

BLE 同时连接一个主机；键盘页可独立选择 USB、BLE 或双发模式。多个曾配对主机都打开蓝牙时可能抢先回连，测试时只保留目标主机。Fn+R 会清除**开发板保存的所有 BLE 配对**，之后也应在相应主机删除旧记录重新配对；它不改变 N2 固定地址。

Fn+D 诊断页：Last 是最近的断开码或建链失败码，Auth 是加密失败码，Sub 是 Report=1/Boot=2 订阅位，C/D 是连接/断开计数，F 是建链失败次数，Reset 是 ESP32 重启原因。`0x208` 是链路超时。打开串口后发送 `?` 可读取状态、地址、广播/连接数与可用内存，不记录键盘输入内容。排障历史见 `docs/BLE-N1-validation.md`。

## 红外遥控

将 Flipper 遥控器文件复制到 SD 卡任意目录。在 **IR Remote** 中按 **O** 打开仅列出目录和 `.ir` 的选择器，也可以在 **SD Storage** 直接按 Enter 打开。进入遥控器后，每页最多九键，数字 **1–9** 直接发射，**W/S** 选择，**Enter** 发射，**Fn+左右方向键** 翻页。按 **Backspace** 回到刚才的目录和选中位置。

支持 `IR signals file` v1，解析码支持 NEC、Samsung32、SIRC、SIRC15、SIRC20。RAW 按文件中的载波频率和占空比发射，范围为 30–60 kHz，每键最多 1024 段、总时长最多 0.5 秒。单文件最多 256 KiB、128 键。不支持的协议或损坏的按键会在尝试发射时提示，其他按键仍可用。[Flipper 红外文件格式](https://github.com/flipperdevices/flipperzero-firmware/blob/dev/documentation/file_formats/InfraredFileFormats.md)


内置 GPIO44 红外发射，支持 NEC、Samsung、Sony、RC5、LG、JVC、Panasonic、Denon、Sharp 和 RAW 时序码。必须使用与目标设备匹配的协议、地址和命令；示例中的 Demo NEC 并非通用遥控码。Cardputer-Adv 没有内置红外接收器，学习原遥控器需要外接 38 kHz 接收模块；本项目当前提供发射和配置回放，不把开发板本身当作学习器。

`/config/ir.json` 可以是一个设备对象，或最多 8 个设备的数组；每个设备最多 9 个按键：

```json
[
  {
    "name":"My TV",
    "protocol":"NEC",
    "address":"0x00",
    "repeats":0,
    "buttons":[
      {"label":"Power","command":"0x45"},
      {"label":"Volume -","command":"0x46"},
      {"label":"Volume +","command":"0x47"}
    ]
  }
]
```

数字支持十进制整数或 `0x` 字符串。NEC/Samsung/LG 命令可使用 16 位，Sony/RC5 命令为 7 位，RC5 地址为 5 位；JVC、Panasonic、Denon、Sharp 使用 8 位命令。Sony 的 `bits` 可取 12、15、20，对应地址上限 31、255、8191。`repeats` 为 0–3。配置文件最大 16 KiB，无效配置保留原有效配置。兼容旧 `buttons.power / vol_minus / vol_plus` 格式。

对于空调、机顶盒等库中没有合适协议的设备，可使用 IRremote 的原始微秒时序。`frequency` 为 30–60 kHz，`raw` 每项为 100–65535 微秒，单个按键最多 160 项：

```json
{
  "name":"Unknown remote",
  "protocol":"RAW",
  "frequency":38,
  "repeats":1,
  "buttons":[
    {"label":"Power","raw":[9000,4500,560,560,560,1690,560,560]}
  ]
}
```

红外页面使用数字键 1–9 发射按键，`N`/`B` 切换下一个/上一个设备，`R` 重新读取配置。RAW 重复帧之间会等待约 110 ms；原始码总量受 16 KiB 配置上限和设备无 PSRAM 的内存限制。

## 验证与目录

`tests/native/test_core.cpp` 检查 ANSI 分段解析、光标和滚屏边界、MJPEG 帧上限/恢复、键位映射：

```powershell
g++ -std=c++11 -Wall -Wextra -Werror -I include tests/native/test_core.cpp -o test-core.exe
./test-core.exe
```

文件操作测试将实际 `FileManager.cpp` 链接到主机临时文件系统适配器，检查分页、读写、复制取消、失败恢复和 USB 所有权；不会操作真实 SD：

```powershell
g++ -std=c++17 -Wall -Wextra -Werror -I tests/native/storage_stubs -I include src/core/FileManager.cpp tests/native/test_file_manager.cpp -o .diagnostics/test-file-manager.exe
./.diagnostics/test-file-manager.exe
```

显示仍使用 240×135、8 位画面缓冲，完整绘制后提交，内容未变化时不刷新。历史 N2 源码与固件备份位于 `.diagnostics/baseline-n2`，该备份不含蓝牙 NVS 数据。

`src/core` 是硬件与网络服务，`src/media` 是解码/播放，`src/apps` 是页面和输入路由，`sd-card` 是示例资源，`tools` 是电脑辅助脚本。复用的本地 ESP8266Audio 保留原许可证。

当前功能状态、技术约束和接续开发入口见 [开发接续文档](docs/PROJECT-CONTEXT.md)。验证证据和回归清单见 [功能验证记录](docs/features-validation.md)。2026-09-26 用户已确认 USB SD 手动共享功能完成。

## Git 版本管理

项目使用本地 Git 仓库，主分支为 `main`。源码、项目配置、文档、测试、SD 示例资源及本地依赖库纳入版本管理；构建缓存、运行日志、诊断工具和本机固件备份由 `.gitignore` 排除。

```powershell
git status
git log --oneline -5
git diff
```

后续按独立功能提交，并在提交说明中记录验证结果。`sd-card/config` 是受版本管理的占位示例，不应填写真实密码后提交；个人配置可先放在被忽略的根目录 `config/`，再复制到 SD 卡。
