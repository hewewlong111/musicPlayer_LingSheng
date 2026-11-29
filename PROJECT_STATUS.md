# 项目状态

最后核对：2026-11-28（Asia/Shanghai）  
本次任务：新增酷狗歌词搜索与下载，播放后显示完整 LRC 歌词；同步文档。  
信息来源：当前磁盘源码、2026-11-28 编译输出、外部 HTTP 复现和本机 Qt 构建输出。**本次已用 Qt 6.11.1 MinGW 64-bit Kit 编译成功；`/v1/search` 与 `/download?fmt=lrc` 外部 HTTP 实测返回 `status:200`，`content` 可 Base64 解码出 LRC。应用内歌词显示、空歌词/失败 UI 路径未实测。上一轮 `/v5/url` 播放端到端证据仍有效。**

### Visual Studio 实时 Qt 日志（2026-11-28）

logger.cpp 的 Qt 消息处理器复用已格式化的日志行，在 Windows MSVC 构建且附加调试器时额外使用 OutputDebugStringW 发送 Unicode 文本。原有 stderr 和按日文件日志继续输出。Visual Studio 中使用 F5 启动后，在「输出 → 调试」查看 Qt 日志。Qt Creator 的 MinGW 构建仍使用「应用程序输出」。

编译与链接本次实测通过，覆盖 Visual Studio 2026 MSVC v143 Debug/x64 和 Qt Creator 6.11.1 MinGW 64 位 Debug。本次实测 Windows 调试器捕获到实际 Logger 发送的中文 qInfo 消息，同一消息也写入日志文件。Visual Studio 输出面板未直接操作。 业务播放和网络流程未做运行验证。

### Visual Studio 2026 本机环境（2026-11-28）

已安装 Qt VS Tools 3.5.0，并注册 Qt 6.11.1 MSVC 2022 64 位套件及 Qt Multimedia。原有 Qt Creator / MinGW 构建入口继续可用。本次没有业务源码或 .pro 变更。

MSVC 构建入口为 build/VS2026-Qt6111-MSVC/musicPlayer_LingSheng.vcxproj。该文件由现有 .pro 生成，生成目录由 Git 忽略。Visual Studio 使用 x64、v143，调试配置指向对应 Qt DLL 和插件目录，程序工作目录为该配置的输出目录。

编译和链接本次实测通过，使用 qmake、Visual Studio 2026 MSBuild 和 MSVC 14.44.35207，生成 debug/musicPlayer_LingSheng.exe。构建报告一条 layoutWidget 重名警告以及三条未使用参数警告。应用界面、音频和网络交互本次未运行验证。

## 1. 项目目标和功能范围

`musicPlayer_LingSheng` 是 Qt Widgets 桌面网络音乐播放器，代码中的接口面向酷狗歌曲搜索与播放信息获取。界面和槽函数体现的功能范围包括：搜索歌曲、展示结果、双击播放、保存及读取播放历史、歌词显示、播放/暂停、上一首/下一首、循环、进度/音量调节、无边框窗口与拖动，以及换肤、关于入口。

这些是目标和现有入口，并非全部已完成；本项目当前处于功能接线和历史记录逻辑开发阶段。没有看到本地文件导入或保存音频文件的实现，`downloadPlayer()` 当前意图是获取播放 URL 并在线播放。

## 2. 实际技术栈与构建情况

| 项目 | 实际证据 / 状态 |
| --- | --- |
| 语言 | `.pro` 声明 `CONFIG += c++17`。 |
| Qt | Qt 6；已有 Makefile 标注 Qt 6.11.1 / qmake 3.1，本机 Qt Creator Kit 为 Desktop Qt 6.11.1 MinGW 64-bit。 |
| 构建系统 | **qmake**，配置文件 `musicPlayer_LingSheng.pro`。当前目录未发现 CMakeLists.txt、CMake Presets 或其他 CMake 项目配置；本次不迁移。 |
| 模块 | 显式添加 `widgets network multimedia sql`，另使用其基础依赖 Core/Gui；JSON 使用 Qt 自带类型。 |
| UI / 资源 | Qt Designer `.ui`、Qt Resource System `.qrc`、QPainter 背景绘制。 |
| 数据 | QSQLITE，`mp3listDatabase.db` 为相对路径，取决于程序工作目录。 |
| 网络 / 播放 | QNetworkAccessManager、QNetworkReply、Qt JSON；QMediaPlayer + QAudioOutput。 |
| 日志 | 自定义 Qt 消息处理器，stderr + 可执行目录下按日文件日志。 |
| 本机编译器 | `.qmake.stash` 记录 MinGW GCC 13.1.0；不是跨平台验收结论。 |
| 测试 / 版本管理 | 未发现测试工程或 CI。初次检查提示非 Git 仓库；交付检查时已出现 `.git`，但尚无提交，所有项目文件未跟踪，暂无可用的版本比较基线。 |

本机生成文件记录的工具路径：`C:/Qt/6.11.1/mingw_64/bin/qmake.exe`、`C:/Qt/Tools/mingw1310_64/bin/mingw32-make.exe`，**本次已实际执行**：把 `C:\Qt\6.11.1\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin` 加入 PATH 后，在主构建目录和临时干净目录 `mpverify` 分别用 `mingw32-make.exe -f Makefile.Debug -j4` 编译链接成功；主构建目录 `debug/musicPlayer_LingSheng.exe` 本次已成功重新链接（旧占用进程已退出）。默认 `make`（Release）因 PATH 未含编译器会报 `cc1plus: No such file`。换机器需要重新选择本机 Kit，不能直接沿用绝对路径。

下一次业务修改的构建入口：Qt Creator 打开 `.pro` → 选择上述 Qt 6 Kit 或已确认可用的对应 Kit → 运行 qmake → 构建 → 记录编译输出后再运行验证。当前 Debug 目录是 `build/Desktop_Qt_6_11_1_MinGW_64_bit_Debug/`。

## 3. 目录与职责

```text
musicPlayer_LingSheng/
├── AGENTS.md                    协作及持续维护规范（本次新增）
├── PROJECT_STATUS.md            最新状态与接手入口（本文件）
├── CHANGELOG.md                 按任务维护的修改历史（本次新增）
├── musicPlayer_LingSheng.pro    qmake：源码、模块、UI、资源清单
├── main.cpp                    应用入口
├── widget.h / widget.cpp       主窗口及现有主要业务逻辑
├── widget.ui                   搜索、历史、歌词及播放控制界面
├── logger.h / logger.cpp       Qt 日志初始化及消息处理
├── image.qrc                   资源注册
├── Images/                     背景与按钮图片（9 个资源）
├── .qtcreator/                 本机 .pro.user 配置
└── build/
    └── Desktop_Qt_6_11_1_MinGW_64_bit_Debug/
        ├── Makefile* / .qmake.stash / ui_widget.h / .qtc_clangd/
        └── debug/              exe、对象文件、生成源码、SQLite 数据库、logs/
```

首次分析前未发现项目 Markdown 说明文档。本次已阅读 `.pro`、全部手写 C++ 头/源文件、`widget.ui`、`image.qrc`；核对 IDE/Makefile/编译器缓存和历史日志，不将生成文件视为需要维护的业务源码。

| 类 / 入口 | 主要职责和函数 |
| --- | --- |
| `main()` | 创建 QApplication，调用 `Logger::init()`，创建并显示 Widget，进入事件循环。 |
| `Logger` / `messageHandler()` | `Logger::init()` 配置消息格式、日志目录和处理器；全局处理函数用互斥锁保护控制台与按日文件输出。 |
| `Widget`：初始化和窗口 | 构造函数设置 UI、固定尺寸、无边框、数据库建表/历史读取、播放器及信号槽；`paintEvent()` 绘背景，鼠标事件处理拖动，关闭槽关闭窗口。 |
| `Widget`：搜索 / 网络 | `on_pushButton_search_clicked()` 清空旧搜索并请求；`httpAccess()` 发 GET，`netReply()` 读响应并发 `finish`，`hashJsonAnalysis()` 解析结果、写表并填列表。 |
| `Widget`：历史 / 播放 | 搜索列表双击已连接 `playSearchMusic()`：按选中行查搜索表、尝试写历史并调用 `downloadPlayer()`；历史双击连接至空函数 `playHistoryMusic()`。`downloadPlayer()` 获取播放信息后设置媒体源、音频输出并播放。 |
| `Widget`：歌词 / 控制 | `musicJsonAnalysis()` 现在解析 `/v5/url` 响应：要求 `status == 1`，从 `url` / `backupUrl` 数组取第一个非空地址；新接口不返回歌词，`downloadPlayer()` 在每次播放前发空 `lyricShow()` 清除旧歌词；`lyricTextShow()` 显示整段歌词；`updateDuration()` 更新进度滑块。播放控制、音量和拖动进度槽目前为空。 |
| `Widget`：授权与错误处理 | `buildPlayUrlRequest()` 用内置 MD5（`QCryptographicHash`）按 Kugou Android `/v5/url` 规则生成 `key` 与 `signature`，使用硬编码的已注册 `dfid`/`mid`；`httpAccess()` 带可选 `x-router` 头；`downloadPlayer()` 增加 15s 超时；`handlePlayerError()`（连接 `errorOccurred`）记录媒体错误并提示；`netReply()` 在网络/HTTP 错误时发空 `finish()` 唤醒等待。 |

## 4. 功能实现与验证分开记录

### 本次实际验证

- 静态检查确认：qmake / C++17 模块配置、UI XML 可解析、`.qrc` 的 9 个资源路径均存在、源文件中的实现及调用关系。
- 文档交付检查通过：三份文件为有效 UTF-8、代码围栏配对、本地文档链接目标存在；17 个业务源码/配置/资源文件的修改前后 SHA-256 一致。
- **本次编译（实测通过）**：Qt 6.11.1 MinGW 64-bit Kit，Debug，`make -f Makefile.Debug -j4`；`widget.cpp`/`widget.h` 的错误处理改动编译链接成功。仅有 4 条既有警告（`paintEvent`、两个滑块未使用参数、历史插入 SQL 的 `NULL` 参与算术），均非本次新增。独立干净目录 `mpverify` 用同一 `.pro` 重新 qmake+构建亦成功，验证当前源码可编译。
- **接口方案验证（实测确认）**：之前把 `dfid` 当查询参数传入导致验证挑战；正确方式是先设备注册得到 `dfid`（作为 cookie/请求参数），再调用带 MD5 签名的 `gateway.kugou.com/v5/url`。用独立 Qt 程序验证签名与 QUrl 编码细节（`module=` 必须保留，`ppage_id` 逗号必须转义），获得 `status:1` 与 2 条 MP3 URL。无需 AES/RSA：`dfid` 在开发时注册一次后嵌入，Qt 侧只用 `QCryptographicHash::Md5`。详见 9.6。
- **应用内 GUI 手测（本次实测通过）**：用 UIAutomation 启动独立构建 exe、输入“周杰伦 晴天”并搜索、双击第二条结果（周杰伦《晴天 (Live)》，album_id=939265）。日志显示 `downloadPlayer` 请求 `/v5/url`、`status:1`、提取出真实 MP3 URL；进度滑块在约 50 秒后到达 50339/261146，无 `handlePlayerError`、无媒体错误弹窗。实际声音输出未做录音级验证，但媒体管线确实在推进。这是 2026-11-19 的历史证据，不是本轮歌词功能证据。
- **歌词接口验证（本次实测通过，外部 HTTP）**：`/v1/search` 使用 `hash`、签名和已有 `dfid`/`mid` 返回 `status:200`、`errcode:200` 与候选 `id`/`accesskey`；`/download?fmt=lrc` 返回 `status:200`、`error_code:0`，`content` 经 Base64 解码得到可读 LRC 文本。该结果不等价于当前 exe 内显示验证。
- **本次编译（实测通过）**：Qt 6.11.1 MinGW 64-bit Kit，Debug，在现有构建目录执行 `mingw32-make.exe -f Makefile.Debug -j4`，`widget.cpp` / `moc_widget.cpp` / exe 重新生成成功；只有 3 条既有未使用参数警告，无新错误。
- 下表实现状态以最新证据为准；歌词显示状态按“接口验证 + 编译通过，GUI 未测”记录。

| 功能 | 源码实际状态 | 验证边界 |
| --- | --- | --- |
| 主窗口、背景、固定大小、无边框、关闭与拖动 | 有实现；拖动标志存在初始化问题，见 E07。 | 未运行验证。 |
| 日志 | 有安装、格式化、互斥、stderr 和按日文件写入实现。 | 历史日志有输出；当前版本及不可写目录未实测。 |
| SQLite 建表 / 启动读取历史 | 构造函数中有实现。 | 已有 db 文件；本次未检查记录内容或执行 SQL。 |
| 搜索请求 / 解析 / 列表展示 | 有调用链；网络错误和字段映射存在问题。 | **本次 GUI 实测搜索“周杰伦 晴天”得到 20 条结果并显示**（文字在控制台乱码属终端编码，应用内正常）。 |
| 搜索双击 / 历史写入 | 搜索双击到 `playSearchMusic()` 的连接已接通；查重表选错，UI 历史列表的即时更新逻辑存在但依赖插入分支。 | 历史去重及显示未验收，见 E01/E02。双击播放本身已实测。 |
| 播放与歌词 | 播放继续使用签名 `/v5/url`；歌词新增 `/v1/search` + `/download?fmt=lrc` 两步请求，`lyricJsonAnalysis()` Base64 解码后通过 `lyricShow()` 显示完整 LRC；播放前仍先清空旧歌词。 | 播放链路为 2026-11-19 实测通过；歌词接口为 2026-11-28 外部 HTTP 实测通过且源码编译通过。应用内歌词显示、空歌词/失败提示未 GUI 实测；逐行滚动仍未实现。 |
| 进度显示 | `positionChanged` 连接到 `updateDuration()`，更新范围与滑块值。 | **本次实测进度滑块推进到 50339/261146**；时间标签未在该函数更新，拖动交互未完成。 |

### 仅能作为历史证据的记录

- 上一轮主构建目录 exe 曾被旧进程占用而未能重链接；本轮该进程已退出，主构建目录 `debug/musicPlayer_LingSheng.exe` 已成功重新链接（约 22:57）。旧 `2026-11-19.log` 里 `err_code 30020` / `musicJson: ""` 仍是旧接口失败的历史证据，不是当前版本行为。
- `debug/logs/2026-11-05.log`、`2026-11-07.log`、`2026-11-10.log` 含 Qt Multimedia / FFmpeg 初始化、`Widget::netReply` 的 HTTP 200，以及 `playSearchMusic` 的选中行日志；这只支持对应旧运行曾进入这些路径，不能推导出成功保存历史或播放。

## 5. 正在开发与未实现

- 当前代码修改集中在 `Widget::playSearchMusic()` 的历史记录查重和插入，以及本次新增的播放失败/媒体错误处理；没有应用内测试证据证明这些链路完成。
- 搜索双击和历史双击到播放函数的连接、历史记录成功写入后的列表刷新尚未完成。
- `playHistoryMusic()`、上一首、播放/暂停、下一首、循环槽为空。
- 进度值变化、按下/释放、音量槽为空；时间显示更新和歌词按播放时间同步未实现。歌词已有独立数据来源并会显示完整 LRC，但不会随播放进度逐行切换。
- 换肤和关于槽为空。没有看到音频文件下载保存逻辑。

## 6. 未解决的问题与风险

以下为本次静态检查发现，未进行运行复现；“静态确认”描述可直接从当前源码判断的事实，“待验证”描述尚需实际环境证据的后果或外部行为。

| 编号 | 问题 / 证据 | 影响及后续方向 |
| --- | --- | --- |
| E01（静态确认） | `playSearchMusic()` 查重查询的是 `searchlist`，随后才向 `historysong` 插入。选中有效搜索结果时，它本就存在于搜索表。 | 正常选中路径不会进入历史插入分支；应按历史表检查歌曲标识，并验证首次插入/重复插入。`query.next()==NULL` 也应换为清晰的布尔判断。 |
| E02（静态确认） | 搜索双击已连接 `playSearchMusic()` 并调用 `downloadPlayer()`；历史双击连接的 `playHistoryMusic()` 为空；历史插入后虽有追加 UI 项代码，但查重目标错误导致正常路径不进入插入分支。 | 搜索播放链路已接线但不等于能播放；历史播放、查重和列表即时更新仍未验收。 |
| E03（静态确认，字段名问题已消除） | 当前磁盘 `hashJsonAnalysis()` 读取 `AlbumID` 并存入 `album_id`，与播放接口参数名一致；播放仍失败，原因见 E10。 | 不再把 `AlbumName` 字段映射列为本轮播放失败原因；专辑 ID 是否有效仍取决于接口要求。 |
| E04（部分修复：播放已加超时，搜索仍未解决） | `netReply()` 在网络/HTTP 错误时发空 `finish()`；`downloadPlayer()` 本次加了 15s `QTimer` 超时；搜索 `on_pushButton_search_clicked()` 仍用无超时局部 `QEventLoop`，且请求未关联。 | 播放路径不会无限挂起；搜索仍需超时和请求关联，后续可改为完全异步。超时/取消路径本轮未手测。 |
| E05（静态确认） | 搜索插入、历史查询/插入使用字符串拼接；多数 SQL 错误读取 `db.lastError()`。 | 名称含单引号等会破坏语句，也有注入风险；应参数绑定，并记录具体 query 错误。 |
| E06（静态确认） | `player`、每次请求的新 `manager` 无 parent；`request`、`playerlist` 为裸指针；析构只 delete ui；每次播放创建新 QAudioOutput。 | 存在未释放分配和重复积累风险；在相关功能修复时明确所有权和复用策略。 |
| E07（静态确认） | `mousePress` 未初始化即可能被 `mouseMoveEvent()` 读取；`row` 成员也未初始化，局部同名变量另需注意。 | 先保证被读取状态明确初始化；不扩大成整体重构。 |
| E08（静态确认） | 默认连接检查使用字符串 `sql_default_connection`，创建连接时没有显式传同一名称；db 文件使用相对路径。 | 复用连接意图与实现不一致，工作目录改变也会切换数据库位置；修改前明确连接及数据位置策略。 |
| E09（部分修复 / 待验证） | `musicJsonAnalysis()` 本次已增加 JSON 解析错误、`status`/`err_code`、`data` 结构和 `play_url` 校验；但外部接口和请求标识仍硬编码，搜索参数仍直接拼 URL；`logger.cpp` 包含 `Logger.h` 而磁盘为 `logger.h`。 | 播放 JSON 结构问题已显式处理；接口有效性、中文/特殊字符查询仍需验证，头文件大小写问题在大小写敏感系统仍可能阻断构建，当前未做该平台验证。 |
| E10（已解决，本次实测） | 旧 `play/getdata` 返回 `status:0`/`err_code:30020`、无 `play_url`；本轮已改用签名 `/v5/url`，返回 `status:1` 与真实 MP3 URL（见 9.6）。上一轮的错误处理仍保留。 | 受限歌曲已能获取播放地址并进入播放；不再是应用无法播放的根因。 |
| E11（结论已修正） | 早前把 `dfid` 当查询参数传给 `/song/url`，才得到 `errcode 20028` 验证挑战；正确方式是设备注册得到的 `dfid` 作为 cookie/参数传给签名 `/v5/url`。 | 无需实现浏览器 `sid`/`edt` 指纹校验链：设备注册一次得到 `dfid` 后嵌入，Qt 侧仅用 MD5 签名即可。旧结论“不可直接替换端点”已被本轮实测推翻。 |
| E12（新风险：嵌入的 `dfid` 可能失效） | `kugouPlayDfid` / `kugouPlayMid` 是开发期注册所得并硬编码；自注册起约 30 分钟内跨多首歌、多次调用稳定可用，但长期有效性未知的。 | 若日后出现 `errcode 20028` / `illegal key`，需重新注册设备并更新 `widget.h` 常量；`downloadPlayer()` 提示已改为“设备授权可能已过期”。真要彻底免维护需在 Qt 内实现设备注册（AES+RSA，成本高）。 |
| E13（静态确认 + 接口实测：空 `AlbumID` 可能失败） | 搜索结果部分歌曲 `AlbumID` 为空，`album_id.toInt()` 变成 0。实测同一 `dfid` 下：hash `A925B6F4...` 用 `album_id=0` 仍 `status:1`，但 hash `A0ECDCDF...` 用 `album_id=0` 为 `status:2`、`19299214` 才成功；搜索响应没有额外的 `AlbumAudioID` 字段可用。 | 空专辑 ID 的歌曲可能弹“无可用播放地址”；不是授权问题。若要提高覆盖率需另找按 hash 补全专辑 ID 的接口，属独立任务。 |
| E14（新实现，GUI 未验证） | 歌词功能已接入 `/v1/search` 与 `/download?fmt=lrc`，但本轮只完成源码编译和外部 HTTP 验证；应用内搜索双击后的歌词显示、无候选歌词、下载失败、超时路径尚未手测。歌词请求复用播放接口的 `dfid`/`mid`，因此授权过期时歌词也会失败。 | 不能把歌词显示标记为 GUI 实测通过。下一步应在应用内搜索并播放一首有歌词的歌，确认 `textBrowser_Lyric` 显示 LRC；再测无歌词歌曲与失败提示。逐行滚动显示仍属独立增强。 |

此前会话出现过 `int` / `QString` 赋值不兼容、成员函数漏调用括号的编辑器报错。当前磁盘中的 `singername` 是 QString，相关调用已含 `()`，但诊断行号与当时磁盘不一致，**没有重新编译证据，状态为待核实，不能记为已修复**。下一次应保存全部文件并依据最新构建输出定位；不要沿用旧行号猜测。

## 7. 关键设计决定及原因

| 决定 | 性质 / 原因 |
| --- | --- |
| 保持 qmake、C++17、Qt 6 Widgets 和现有 Widget 主结构。 | 本次协作约定；以实际工程为准，避免在建立上下文时引入迁移或大规模重构。 |
| `searchlist` 保存本次搜索项，ID 对应搜索结果索引；新搜索前清空。 | 当前实现。其临时查询职责不同于历史持久记录，不可混用查重。 |
| `historysong` 自增主键，保存 songname、singername、album_id、hash。 | 当前建表设计；当前未设 hash 唯一约束，去重逻辑尚未完成，后续约束/清理策略需要独立决定。 |
| Qt 消息处理器统一收集日志，SQLite 保存歌曲元数据。 | 当前实现；复用已有设施便于局部推进和排错。本次不改变日志或数据库位置。 |
| 后续 SQL 优先参数绑定，网络优先异步与明确结束路径，QObject 明确所有权。 | 新的维护规范，针对当前静态风险提出；尚未实施，不可写成已完成改造。 |
| 文档分为规则、现状、历史三层；测试结论必须有证据。 | 本次确定的长期维护机制，帮助不同 AI 接手并防止进度虚构。 |

## 8. 下一步最合适的任务

播放链路已完成并在 2026-11-19 端到端手测；歌词数据源和完整 LRC 显示已于 2026-11-28 接入并编译通过。下一轮建议：

1. 在应用内搜索并播放一首有歌词的歌，确认 `textBrowser_Lyric` 显示 LRC；再测无歌词歌曲、下载失败和 15s 超时路径（E14）。
2. 用声卡录音或系统音量确认“真实出声”（此前只验证到媒体管线推进，未做录音级验证）；再试几首不同歌曲/不同专辑（含空 `AlbumID`）确认稳定性。
3. 观察嵌入 `dfid` 的长期有效性；若出现 `20028` / `illegal key`，重新注册设备并更新 `widget.h` 常量，或评估在 Qt 内实现设备注册（AES+RSA）。歌词请求复用同一设备标识，同样受影响。
4. 搜索路径的超时与请求关联、历史去重/显示、历史双击、播放控制、歌词逐行滚动仍是独立待办。歌词功能当前只显示完整文本，不随进度滚动。

## 9. 2026-11-19 播放失败诊断

### 9.1 可确定的直接原因

歌曲搜索成功、双击选中行后，`Widget::playSearchMusic()` 读取 `searchlist` 并调用 `Widget::downloadPlayer(album_id, hash)`。后者请求 `kugouDownloadApi`（`wwwapi.kugou.com/yy/index.php?r=play/getdata`），但接口返回的 JSON 没有 `play_url`。诊断时（修复前）`musicJsonAnalysis()` 返回空 `QString`，`downloadPlayer()` 仍执行 `setSource(QUrl(""))` + `play()`，媒体播放器收到空地址，不可能出声。这不是 FFmpeg 或 Qt Multimedia 解码问题。

**本次已修复该行为**：`downloadPlayer()` 在无有效 URL 时提前返回并弹窗提示，不再向媒体层提交空地址；当前根因（接口拒绝）仍未解决，见 9.5。

### 9.2 证据

- 当前磁盘 `widget.cpp`：搜索结果双击连接到 `playSearchMusic()`；`playSearchMusic()` 调用 `downloadPlayer()`；`musicJsonAnalysis()` 只在 `data.play_url` 存在时返回 URL。
- `build/Desktop_Qt_6_11_1_MinGW_64_bit_Debug/debug/logs/2026-11-19.log` 中同一链路的记录：选中行 `2`，`album_id: "19299214"`，`hash "A0ECDCDFB72F44DA6B7EB6FFF293A6F1"`；播放接口响应为 HTTP 200，但 JSON 是 `{"status":0,"err_code":30020,...}`，随后记录 `musicJson: ""`。该日志属于已有运行产物，不是本次重新编译后的运行证据。
- 本次外部 HTTP 复现：用同一 `hash` / `album_id` 请求当前硬编码接口，得到同样的 `err_code 30020`；更换浏览器 UA、`Cookie` / `Referer`、随机 `dfid` / `mid`、`platid=1` 或不同歌曲样本，仍未得到 `play_url`。去掉 `dfid` / `mid` 则变为 `err_code 20010`。
- 公开社区 issue（https://github.com/chthollyphile/folia-major/issues/695）记录了同一旧接口对受限制/付费内容返回 `err_code 30020`、无 `play_url` 的现象，并提到其他客户端改用需要设备注册或登录态的新版接口。该资料只能作为外部参考，不能替代本项目自己的接口验证。

### 9.3 判断边界

- **已确认**：业务响应被拒绝、没有播放 URL。修复前空 URL 被交给 `QMediaPlayer`、`netReply()` 把 HTTP 200 当成功；本次已加入业务校验与空 URL 拦截（9.5）。
- **未确认**：`30020` 在本项目的具体语义（版权限制、账号/VIP 要求、旧 `dfid` / `mid` 失效、旧接口下线或以上组合）。外部资料不能作为官方定论；本轮用设备注册解决了当前请求被拒的问题，但不改变该历史结论。
- **本轮已验证**：设备注册 + 签名 `/v5/url` 在本 Qt 6 应用中返回真实 MP3 URL 且媒体管线推进（9.6）。**未验证**：声卡录音级出声、嵌入 `dfid` 的长期有效性、超时/取消路径。

### 9.4 对现有问题清单的影响

E01、E02、E05～E09 仍是独立的待办；E03 中“`AlbumName` 误作 `album_id`”与当前磁盘代码不符，已改为字段读取正确的说明。E04 播放路径已加超时、E10 根因已解决、E11 旧结论已修正、E12 为新风险，均见本节与 9.6。不应把播放失败简单描述成“代码少了一行”或“播放器组件坏了”。

### 9.5 本次改动与验证（2026-11-19 第二轮）

**业务代码改动**（`widget.h` / `widget.cpp`）：

- `musicJsonAnalysis()`：用 `QJsonParseError` 校验解析；校验 `err_code != 0 || status == 0` 为业务拒绝；检查 `data` 为对象；要求 `play_url` 是非空字符串；失败返回空串并写 `qWarning()`。
- `downloadPlayer()`：`music` 为空时写警告、弹窗提示“歌曲可能受限或需要登录”，并 `return`，不再 `setSource(QUrl(""))` / `play()`。
- `netReply()`：网络错误或 HTTP >= 400 时写 `qWarning()` 并发空 `finish()`，唤醒等待的 `QEventLoop`，避免失败时挂起。
- 新增 `Widget::handlePlayerError(QMediaPlayer::Error, const QString&)`，连接 `QMediaPlayer::errorOccurred`；记录错误码与去掉查询串的 URL，并弹窗提示媒体错误。
- 保留任务开始前磁盘已有的调试输出与 `AlbumID` 字段改动（非本轮新增，未纳入本轮判断）。

**验证**：

- 编译：Qt 6.11.1 MinGW 64-bit，Debug，重新 qmake + `make -f Makefile.Debug -j4` 成功；独立干净目录同样构建成功；仅 4 条既有警告，无新增警告。
- 接口验证：本地跑通 MakcRe/KuGouMusicApi，`/register/dev` 返回设备指纹，`/song/url` 对受限歌曲仍要求浏览器指纹校验（`errcode 20028`），**未发现可直接替换的匿名端点，未更换接口**（第二轮结论；`dfid` 传参方式当时有误，已在 9.6 修正）。
- 未执行：应用内 GUI 手测、实际出声、超时/取消路径、自动化播放测试（均属上一轮记录，本轮结果见 9.6）。

### 9.6 本次授权方案实现与端到端验证（2026-11-19 第三轮）

**问题转向**：上一轮把 `dfid` 作为查询参数传给 `/song/url` 才得到 `errcode 20028`。通过 KuGouMusicApi 源码发现 `dfid` 必须作为 cookie/设备标识传入，且 `/song/url` 模块会用注册过的 `dfid` 覆盖随机值。重新用 `/register/dev` 注册设备并把返回的 `dfid` 作为 cookie 传入 `/song/url`，之前在日志里返回 `30020` 的歌曲（hash `A0ECDCDFB72F44DA6B7EB6FFF293A6F1`）竟返回 `status:1` 和两条真实 MP3 URL。随机/伪造 `dfid` 仍被拒（`20028`），说明注册步骤不可省。

**可直接移植到 Qt 的关键结论**：设备注册要 AES+RSA，但只需在开发期做一次；真正取播放地址的 `/v5/url` 只用 MD5 签名，Qt 内置 `QCryptographicHash::Md5` 即可。用独立 Qt 验证程序（临时目录 `qtsign_test`）逐项比对 Node 与 Qt 的签名和 URL：

- `key = md5(hash + "57ae12eb6890223e355ccfcb74edf70d" + "1005" + mid + "0")`；
- `signature = md5(SIGN_SALT + 按key排序拼接的 "k=v" + SIGN_SALT)`，`SIGN_SALT = OIlwieks28dk2k092lksi2UIkp`；
- `clienttime` 必须是当前秒级时间戳（旧时间戳会得到 `err signature`，本轮曾踩坑）；
- 查询串必须手写并保证空值也带 `=`（`module=`）——`QUrlQuery` 会生成 `module` 导致签名失败；`ppage_id` 的逗号必须转义为 `%2C`（用 `QUrl::toPercentEncoding`）；
- 必须带 `x-router: trackercdn.kugou.com` 头和 Android UA，否则 HTTP 502；
- 最终 Qt 程序测得 `status=1`、`urlCount=2`。

**业务代码改动**（`widget.h` / `widget.cpp`）：

- `widget.h`：移除废弃的 `kugouDownloadApi`，新增 `kugouPlayApi`（`https://gateway.kugou.com/v5/url?`）、`kugouPlayDfid`、`kugouPlayMid`；新增 `buildPlayUrlRequest()` 声明；`httpAccess()` 增加可选 `routerHeader` 参数。
- `widget.cpp`：新增 `md5Hex()` 匿名命名空间助手；实现 `buildPlayUrlRequest()`；`downloadPlayer()` 改调签名 URL 并传 `x-router`，增加 15s `QTimer` 超时，播放前发空 `lyricShow()`；`httpAccess()` 在带路由头时设置 Android UA 与 `x-router`；`musicJsonAnalysis()` 改为解析 `/v5/url`（要求 `status == 1`，从 `url` / `backupUrl` 数组取首个非空地址）。

**验证**：

- 编译：主构建目录与干净目录 `mpverify` 均 `mingw32-make.exe -f Makefile.Debug -j4` 成功；只有 4 条既有警告，无新增。主 exe 已重新链接成功。
- 接口：独立 Node/Qt 程序多次调用 `/v5/url` 得到真实 MP3；`HEAD` 检查返回 `audio/mpeg`、约 5.1 MB。
- **应用内端到端（本次实测通过）**：UIAutomation 启动 exe → 搜索“周杰伦 晴天”（20 条结果）→ 双击第 2 条 → 日志出现 `downloadPlayer ... album_id: "939265"`、`status:1`、`musicJson: http://fsandroid.kugou.com/...mp3`；约 50 秒后进度滑块 `50339/261146`，无 `handlePlayerError`。
- 未执行：声卡录音级出声验证、超时/取消路径、错误 `dfid` 的 UI 提示路径。

## 10. 交接提示

下一位 AI 先读 [AGENTS.md](AGENTS.md)，以本文件了解最新状态，以 [CHANGELOG.md](CHANGELOG.md) 追踪实际任务。当前播放链路已实测成功；歌词已接入独立接口并显示完整 LRC，但只完成外部接口与编译验证，应用内显示仍需手测（E14）。仍需留意嵌入 `dfid` 的长期有效性（E12）、搜索超时、历史、播放控制以及歌词逐行滚动等待办。跨到 ChatGPT 时共享三份最新文档及任务所需代码，不能假定会话自动同步。

## 11. 2026-11-28 歌词显示实现

- `widget.h` 新增 `kugouLyricSearchApi`、`kugouLyricDownloadApi`，以及 `downloadLyric()`、两个歌词 URL 构造函数和 `lyricJsonAnalysis()` 声明。
- `widget.cpp` 匿名命名空间新增 `buildSignedLyricQuery()`，复用与播放接口相同的 Android `signature` 规则；查询串仍手写，保证空参数带 `=` 并对特殊字符做百分号编码。
- `downloadLyric(hash)` 顺序请求 `/v1/search` 和 `/download?fmt=lrc`：搜索结果取第一个候选的 `id` / `accesskey`，下载结果由 `lyricJsonAnalysis()` 检查 `status` / `error_code`、Base64 解码 `content`，再通过已有的 `lyricShow(QString)` → `lyricTextShow(QString)` 显示完整 LRC。
- `downloadPlayer()` 在 `player->play()` 后调用 `downloadLyric(hash)`。两个请求必须顺序执行，因为现有 `finish(QByteArray)` 不携带请求 ID。
- 外部 HTTP 实测（非应用内 GUI）确认：`/v1/search` 返回候选，`/download?fmt=lrc` 的 `content` 可解码出 LRC；`fmt=lrc` 避免引入 KRC 解码逻辑。应用内显示和错误 UI 路径仍为待验证（E14）。

