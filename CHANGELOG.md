# 开发修改记录

按任务记录，最新任务置顶；同一天可有多条。时间按 Asia/Shanghai。这里不补写无法核实的历史开发记录；功能现状见 [PROJECT_STATUS.md](PROJECT_STATUS.md)，执行规范见 [AGENTS.md](AGENTS.md)。

## 2026-11-28 — 在 Visual Studio 显示实时 Qt 日志

- logger.cpp 的 messageHandler() 在 Windows MSVC 调试器已附加时将同一格式化 Qt 日志行发送到 OutputDebugStringW，保留 stderr 和文件输出。无业务函数修改。
- Debug 构建本次实测通过，覆盖 Visual Studio 2026 MSVC v143 x64 和 Qt 6.11.1 MinGW 64 位。本次实测 Windows 调试器捕获到实际 Logger 发送的中文 qInfo 消息，同一消息也写入日志文件。Visual Studio 输出面板未直接操作。
- 使用 F5 启动后在 Visual Studio「输出 → 调试」查看。播放器界面、播放和网络流程未做运行验证。

## 2026-11-28 — 配置 Qt 与 Visual Studio 2026

- 配置 Qt VS Tools 3.5.0 和 Qt 6.11.1 MSVC 2022 64 位套件，包含项目所需 Qt Multimedia。
- 由原有 musicPlayer_LingSheng.pro 生成独立的 Visual Studio 工程，输出到 build/VS2026-Qt6111-MSVC。调试环境指定对应的 Qt DLL、插件和工作目录。无业务函数修改。
- 构建本次实测通过：Debug / x64，MSVC 14.44.35207（v143），MSBuild 成功生成可执行文件。有一条 UI 控件重名和三条未使用参数警告。应用界面、播放和网络交互未运行验证。
- PROJECT_STATUS.md 已记录新环境和本次验证。原有 qmake 项目和 Qt Creator 构建产物继续保留。

## 2026-11-28 — 酷狗歌词搜索与完整 LRC 显示

### 本次开发目标

- 目标：给当前播放链路补上歌词数据来源，播放歌曲后把歌词显示到已有的 `textBrowser_Lyric`。
- 范围：只新增歌词搜索、下载、解析和调用；保持 qmake / C++17 / Qt 6 Widgets 架构，不改播放地址链路、数据库、UI 控件和播放控制。

### 修改文件及主要类 / 函数

| 文件 | 修改内容 | 类 / 函数影响 |
| --- | --- | --- |
| `widget.h` | 新增 `kugouLyricSearchApi`、`kugouLyricDownloadApi`；新增 `downloadLyric()`、两个歌词请求构造函数和 `lyricJsonAnalysis()` 声明；修正播放 JSON 解析函数注释。 | `Widget`。 |
| `widget.cpp` | 新增 `buildSignedLyricQuery()` 匿名命名空间助手；实现歌词搜索/下载 URL 构造、响应解析、Base64 解码和 `lyricShow()` 发射；`downloadPlayer()` 在播放后顺序调用歌词下载。 | `Widget::buildLyricSearchRequest`（新增）、`Widget::buildLyricDownloadRequest`（新增）、`Widget::lyricJsonAnalysis`（新增）、`Widget::downloadLyric`（新增）、`Widget::downloadPlayer`。 |
| `PROJECT_STATUS.md` / `CHANGELOG.md` | 更新核对日期、功能状态、E14、下一步和新增实现说明。 | 无业务函数修改。 |

### 重要设计决定和讨论结论

- 歌词不走 `/v5/url`，改用酷狗歌词服务：`/v1/search` 获取候选 `id` / `accesskey`，再用 `/download?fmt=lrc` 获取歌词内容。
- `fmt=lrc` 让下载接口返回普通 LRC 文本的 Base64 编码，避免实现 KRC 的 XOR + zlib 解码。
- 歌词请求复用播放接口的 Android `signature` 算法和已注册 `dfid` / `mid`；请求串继续手写，空值仍保留 `=`，特殊字符仍用 `QUrl::toPercentEncoding`。
- 歌词请求放在播放地址请求完成之后，保证 `finish(QByteArray)` 的等待者一次只对应一个请求；当前没有给信号加请求 ID，因此不并发歌词和播放地址请求。
- 当前只显示完整 LRC，不按播放进度逐行滚动；逐行滚动是独立增强。

### 编译、运行与测试结果

- 环境 / Kit / 配置：Desktop Qt 6.11.1 MinGW 64-bit，Debug；在 `build/Desktop_Qt_6_11_1_MinGW_64_bit_Debug` 执行 `mingw32-make.exe -f Makefile.Debug -j4`。
- 编译：**本次实测通过**。`widget.cpp`、`moc_widget.cpp` 和 exe 重新生成成功；只有 3 条既有未使用参数警告，无新增错误。
- 外部歌词接口：**本次实测通过（HTTP，非应用内 GUI）**。`/v1/search` 返回 `status:200`、`errcode:200` 和候选 `id` / `accesskey`；`/download?fmt=lrc` 返回 `status:200`、`error_code:0`，`content` 经 Base64 解码得到可读 LRC。
- 应用内 GUI：**未执行**。本轮没有把外部 HTTP 成功等同于应用内歌词显示成功；歌词显示、无歌词、下载失败和超时路径需要在 Qt Creator 中手测。
- 未修改 qmake 清单：没有新增源文件或资源文件。

### 遗留问题与交接

- E14：`textBrowser_Lyric` 的实际显示、空歌词提示、下载失败与 15s 超时路径尚未 GUI 验证。
- 歌词请求复用 `dfid` / `mid`，授权过期时歌词也会失败；播放与歌词的授权风险相同（E12）。
- 下一步：应用内搜索并播放一首有歌词的歌，确认完整 LRC 显示；再测无歌词歌曲与失败提示；如果需要逐行滚动，再解析 LRC 时间戳并接入 `updateDuration()`。
- `PROJECT_STATUS.md` 已同步：核对日期、功能状态、E14、第 8/10/11 节。

## 2026-11-19 — 设备授权方案与签名播放地址（播放成功）

### 本次开发目标

- 目标：在上一轮“播放失败可诊断”的基础上，真正让受限歌曲能播放；验证授权方案并落到 Qt/C++ 代码中。
- 范围：只改播放地址来源与相关请求/解析逻辑；保持 qmake/C++17/Qt 6 Widgets 架构，不顺手重构历史、播放控制等其他待办。

### 修改文件及主要类 / 函数

| 文件 | 修改内容 | 类 / 函数影响 |
| --- | --- | --- |
| `widget.h` | 移除废弃的 `kugouDownloadApi`；新增 `kugouPlayApi`、`kugouPlayDfid`、`kugouPlayMid`；新增 `buildPlayUrlRequest()` 声明；`httpAccess()` 增加可选 `routerHeader` 参数。 | `Widget`。 |
| `widget.cpp` | 新增 `md5Hex()` 助手；实现签名 URL 构造；`downloadPlayer()` 改调 `/v5/url`、带 `x-router`、加 15s 超时、播放前清空歌词；`httpAccess()` 设置 Android UA 和路由头；`musicJsonAnalysis()` 改解析 `/v5/url` 的 `status` / `url` / `backupUrl`。 | `Widget::buildPlayUrlRequest`（新增）、`Widget::downloadPlayer`、`Widget::httpAccess`、`Widget::musicJsonAnalysis`。 |
| `PROJECT_STATUS.md` / `CHANGELOG.md` | 同步状态、E04/E10/E11 更新、新增 E12/E13、9.6 节与第 8/10 节。 | 无业务函数修改。 |

### 重要设计决定和讨论结论

- 上一轮“`dfid` 当查询参数导致 20028”的判断被推翻：`dfid` 必须是设备注册得到的有效值，并作为 cookie/参数传入。用 `/register/dev` 注册的 `dfid` 调用 `/song/url`，之前返回 `30020` 的歌曲得到 `status:1` 与真实 MP3 URL；随机 `dfid` 仍被拒（`20028`）。
- 设备注册本身需要 AES+RSA，但只需开发期做一次。取播放地址的 `/v5/url` 只用 MD5 签名，Qt 内置 `QCryptographicHash::Md5` 即可实现，无需在程序里引入加密库。
- 签名细节经独立 Qt 程序逐项比对确认：`clienttime` 用当前秒级时间戳（旧时间戳会 `err signature`）；查询串必须手写保留 `module=`（`QUrlQuery` 会省略等号导致签名失败）；`ppage_id` 逗号必须 `%2C` 转义；需要 `x-router: trackercdn.kugou.com` 头和 Android UA（否则 HTTP 502）。
- `/v5/url` 不返回歌词，因此 `downloadPlayer()` 每次播放前发空 `lyricShow()` 清除旧歌词；歌词数据来源成为独立待办（E12）。
- 嵌入的 `dfid`/`mid` 是开发期注册的凭据，约 30 分钟内跨多首歌稳定可用；若日后失效需重新注册并更新常量，已在 UI 提示中注明“设备授权可能已过期”（E12）。

### 编译、运行与测试结果

- 环境 / Kit / 配置：Desktop Qt 6.11.1 MinGW 64-bit，Debug；PATH 加入 `C:\Qt\6.11.1\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin` 后使用 `mingw32-make.exe -f Makefile.Debug -j4`。
- 编译：**本次实测通过**。主构建目录和干净目录 `mpverify` 均成功；只有 4 条既有警告，无新增。主 exe 已重新链接成功（旧占用进程已退出）。
- 接口/解码验证：独立 Node 与 Qt 程序调用 `/v5/url` 均得 `status:1` 和 2 条 MP3 URL；音频链接 `HEAD` 返回 `audio/mpeg`、约 5.1 MB。
- **应用内 GUI 端到端（本次实测通过）**：UIAutomation 启动独立构建 exe → 搜索“周杰伦 晴天”得到 20 条 → 双击第 2 条 → 日志出现 `album_id: "939265"`、`status:1`、`musicJson: http://fsandroid.kugou.com/...mp3`；约 50 秒后进度滑块 `50339/261146`，无 `handlePlayerError`。
- 补充接口实测：空 `AlbumID` 的歌曲 `album_id=0` 时部分 hash 可播、部分返回 `status:2`（如 `A0ECDCDF...` 需真实 `19299214`），搜索响应无可用替代字段，记为 E13。
- 未执行：声卡录音级出声验证、超时/取消路径、错误 `dfid` 的 UI 提示路径。测试服务与测试进程已停止。

### 遗留问题与交接

- 播放根因已解决并实测；剩余独立待办：嵌入 `dfid` 的长期有效性（E12）、空 `AlbumID` 覆盖率（E13）、歌词数据来源（E12）、搜索超时与请求关联、历史去重/显示、历史双击、播放控制。
- 下一步：确认真实出声、多歌曲/空 `AlbumID` 稳定性；如 `dfid` 失效则重新注册更新常量，或评估在 Qt 内实现设备注册（AES+RSA，成本高）。
- `PROJECT_STATUS.md` 已同步：核对日期、功能状态、E04/E10/E11、新增 E12/E13、9.6 节与第 8/10 节。

## 2026-11-19 — 播放失败显式处理与替换接口验证

### 本次开发目标

- 目标：让播放失败可诊断——检查业务错误与空播放地址、接入媒体错误；并验证是否存在可直接替换的稳定播放地址接口。
- 范围：仅改播放错误处理相关逻辑，不更换播放接口、不迁移构建系统、不顺手重构历史记录/超时等独立问题。

### 修改文件及主要类 / 函数

| 文件 | 修改内容 | 类 / 函数影响 |
| --- | --- | --- |
| `widget.h` | 新增 `handlePlayerError()` 槽声明。 | `Widget`。 |
| `widget.cpp` | 构造函数连接媒体错误信号；重构 `musicJsonAnalysis()` 的 JSON/业务校验；`downloadPlayer()` 空 URL 拦截；`netReply()` 错误路径发空 `finish()`；新增 `handlePlayerError()` 实现。 | `Widget::Widget`、`Widget::musicJsonAnalysis`、`Widget::downloadPlayer`、`Widget::netReply`、`Widget::handlePlayerError`（新增）。 |
| `PROJECT_STATUS.md` / `CHANGELOG.md` | 同步状态、E04/E09/E10/E11、9.5 与变更记录。 | 无业务函数修改。 |

任务开始前 `widget.cpp` 磁盘已有未提交差异（调试输出、`AlbumID` 字段、历史 UI 追加与 `downloadPlayer` 调用等），本轮未改动这些，也未把它们当作已验收代码。

### 重要设计决定和讨论结论

- HTTP 200 不再等同成功：`musicJsonAnalysis()` 同时检查 `err_code != 0` 与 `status == 0`，任一命中即判为业务拒绝，返回空串。
- 无有效播放 URL 时禁止调用 `player->setSource(QUrl(""))` / `play()`，改为日志 + UI 提示，避免把空地址交给媒体层。
- 媒体层错误用 `QMediaPlayer::errorOccurred` 显式记录并提示，日志中裁掉 URL 查询串以防临时令牌外泄。
- 替换接口验证结论：本地跑通 MakcRe/KuGouMusicApi，`/register/dev` 可返回设备指纹，但 `/song/url` 对受限歌曲返回 `errcode 20028` / “本次请求需要验证”，需浏览器指纹生成的 `sid`/`edt` 校验链。**匿名场景没有可直接替换的端点，因此未更换接口**；真正播放需另行实现授权/登录并验证音频可解码。

### 编译、运行与测试结果

- 环境 / Kit / 配置：Desktop Qt 6.11.1 MinGW 64-bit，Debug；`C:\Qt\6.11.1\mingw_64\bin\qmake.exe` + `C:\Qt\Tools\mingw1310_64\bin\mingw32-make.exe`。默认 make（Release）因 PATH 缺编译器报 `cc1plus: No such file`，把 Qt/MinGW bin 加入 PATH 后成功。
- 编译：**本次实测通过**。主构建目录重新 qmake + `make -f Makefile.Debug -j4` 成功；独立干净目录 `mpverify` 用同一 `.pro` 重新构建也成功（exe 2026-11-19 22:04）。仅有 4 条既有警告（`paintEvent`、两个滑块未使用参数、历史 SQL 的 `NULL` 算术），无本轮新增警告。
- 接口测试：本地 KuGouMusicApi 服务实测 `/register/dev` 成功、`/song/url` 返回 `errcode 20028` 验证挑战；属外部服务结果，不等价于应用播放测试。测试服务已停止。
- 运行 / 功能测试：**未执行应用内 GUI 手测，未验证实际出声**。主构建目录的旧 exe 被正在运行的进程 PID 78300 占用，重新链接报 `Permission denied`，未强制结束用户进程；已用独立目录 exe 证明当前源码可编译链接。

### 遗留问题与交接

- 未解决：播放根因（接口拒绝/授权）仍在，受限歌曲仍不能播放；网络超时与请求关联、历史去重/显示、历史双击、播放控制仍是独立待办。
- 下一步：关闭旧应用并在 Qt Creator 重建主 exe，手测受限歌曲提示与免费歌曲出声；若要真正播放需单独实现 KuGou 指纹校验链或登录态并验证音频解码。
- `PROJECT_STATUS.md` 已同步：核对日期、功能状态、E04/E09/E10 更新、新增 E11、第 9.5 节与第 8/10 节下一步/交接。

## 2026-11-19 — 定位歌曲无法播放的直接原因

### 本次开发目标

- 目标：诊断“搜索结果双击后没有声音”的原因，区分业务接口拒绝、空播放地址与 Qt 多媒体/解码问题。
- 范围：只读分析当前源码、既有运行日志及外部 HTTP 响应；不修改业务代码，不迁移构建系统。

### 修改文件及主要类 / 函数

| 文件 | 修改内容 | 类 / 函数影响 |
| --- | --- | --- |
| `PROJECT_STATUS.md` | 更新核对日期、搜索播放链路现状、E02/E03/E10 及播放失败诊断与下一步。 | 无业务函数修改。 |
| `CHANGELOG.md` | 新增本条诊断记录。 | 无业务函数修改。 |

分析的现有函数：`Widget::on_pushButton_search_clicked()`、`hashJsonAnalysis()`、`playSearchMusic()`、`downloadPlayer()`、`httpAccess()`、`netReply()`、`musicJsonAnalysis()`。

### 重要设计决定和讨论结论

- 已确认的直接原因：`wwwapi.kugou.com/yy/index.php?r=play/getdata` 返回 HTTP 200，但 JSON 是 `status:0`、`err_code:30020`、没有 `play_url`；`musicJsonAnalysis()` 返回空串后，`downloadPlayer()` 把空 URL 交给 `QMediaPlayer`。
- 当前代码使用搜索响应中的 `AlbumID`，不存在此前状态文件所写的 `AlbumName` 字段映射问题；该旧描述已更正。
- 外部公开 issue 与本项目复现一致，记录同一旧接口对受限/付费内容返回 `30020`；但没有官方证据能确定本项目请求的具体拒绝语义，因此不把“版权”“未登录”“设备标识失效”或“接口下线”中的任何一种写成定论。
- 后续应先把业务错误和空 URL 变成显式失败，再单独验证可用的新接口、设备注册或登录流程；不把未经 Qt 6 应用验证的端点当作修复完成。

### 编译、运行与测试结果

- 环境 / Kit / 配置：未重新运行 qmake 或构建；本机既有 Kit 记录为 Desktop Qt 6.11.1 MinGW 64-bit / Debug，不能代表本次编译结果。
- 静态检查确认：当前磁盘 `widget.cpp` 的双击连接、播放请求构造、JSON 解析和空 URL 调用路径；状态文件旧记录与当前源码不一致之处已按磁盘代码更新。
- 编译：**未执行**；本次为诊断和文档同步，没有业务文件需要编译。
- 运行 / 测试：**本次未启动程序，未在当前源码上做播放手测，未执行自动化测试**。2026-11-19 既有日志记录了选中行、播放接口响应和 `musicJson: ""`，属于历史运行证据，不是本次重新编译后的验收。
- 本次外部 HTTP 复现：以日志中的 `hash` / `album_id` 请求当前接口，得到相同 `err_code 30020`；更换 UA、Cookie、Referer、随机 `dfid` / `mid`、`platid` 及歌曲样本仍无 `play_url`，去掉 `dfid` / `mid` 变为 `err_code 20010`。外部服务结果单独记录，不等价于应用播放测试。
- 历史证据：公开 GitHub issue `chthollyphile/folia-major#695` 记录同类响应；仅作外部参考。

### 遗留问题与交接

- 未解决：`netReply()` 仍把 HTTP 200 当业务成功；没有 `status` / `err_code` / `play_url` 校验；空 URL 仍会被设置给播放器；未连接 `QMediaPlayer::errorOccurred`；网络超时、历史去重、历史双击和播放控制仍是独立待办。
- 接手时注意：`git status` 显示 `widget.cpp` 在本次任务开始前已有未提交差异（调试输出、`AlbumID` 字段和播放调用等）；这些不是本次修改，未完成构建验证，后续不要误当成已验收代码。
- 下一步：先建立当前源码编译基线，给播放链路增加显式失败与媒体错误日志，再验证可用播放地址来源；用免费与受限歌曲分别测试成功和拒绝路径。
- `PROJECT_STATUS.md` 已同步：本次任务、E02/E03/E10、功能状态边界、第 9 节诊断证据和第 10 节交接提示。

---

## 2026-11-11 — 建立长期项目上下文管理

### 本次开发目标

读取实际项目结构、构建配置、主要源码及已有资料，建立 Codex / ChatGPT 共享进度的规则、现状快照与任务记录；按用户要求不修改业务代码。

### 修改文件及主要类 / 函数

| 文件 | 修改内容 | 类 / 函数影响 |
| --- | --- | --- |
| `AGENTS.md` | 新增协作流程、技术基线、代码/模块/日志/测试规范，以及每次任务结束维护文档的要求和跨 AI 交接方式。 | 无业务函数修改。 |
| `PROJECT_STATUS.md` | 新增实际技术栈、目录和核心职责、实现/验证分层、在开发功能、问题清单、设计决定及下一步。 | 只分析 `Widget`、`Logger`、`main()`、`messageHandler()`，未修改。 |
| `CHANGELOG.md` | 新增本次记录和后续任务模板。 | 无业务函数修改。 |

### 具体分析与重要决定

- 实际是 qmake `.pro` 项目，C++17，显式 Qt Widgets / Network / Multimedia / Sql 模块；没有发现 CMake 配置，不自动创建或迁移。
- 当前本机生成文件记录 Qt 6.11.1、MinGW 64 位、GCC 13.1.0；现有 exe 早于当前 `widget.cpp`，不能代表最新代码构建通过。
- 保留现有架构；对历史查重目标表错误、播放入口未接通、网络错误等待路径、专辑字段映射、SQL 拼接和对象所有权等问题，仅记录，不在本次修复。
- 新文档规定后续每次任务核对并维护现状与变更记录，按证据区分静态检查、本次实测、历史证据和未验证。跨聊天使用需要共享最新文档，不能假定会话自动同步。
- 下一步优先建议修复并验证历史保存及显示，先建立当前源码的编译基线。

### 编译、运行与测试结果

- **静态检查确认**：已读取全部手写 C++ 文件、`.pro`、`.ui`、`.qrc`，核对本机 IDE/构建配置及历史日志；`.ui` XML 可解析，`.qrc` 的 9 个资源路径均存在。
- **历史证据**：2026-11-05/07/10 的日志含网络 HTTP 200、双击槽选中行及多媒体初始化记录；仅证明旧运行进入对应路径，不证明搜索解析、历史保存、歌词或音频播放成功。
- **本次编译：未执行**；**本次运行：未执行**；**自动化及手动功能测试：未执行**。本次为文档任务，不启动业务程序、不访问音乐服务、不操作历史数据库。
- **文档交付检查通过**：已核对三份文档与实际文件、职责、调用链和问题描述一致；三份文件 UTF-8 编码有效、代码围栏配对、本地文档链接目标存在；17 个业务源码、UI、资源及 `.pro` 文件的前后 SHA-256 一致，无业务文件改动。

### 遗留问题

- `PROJECT_STATUS.md` 中 E01–E09 均未在本次修复；此前编辑器的类型/函数调用诊断待保存后重新构建核实。
- 尚无当前源码编译、实际搜索、历史写入、出声播放的本次验证证据；尚无自动化测试工程和 CI。
- 初次检查提示非 Git 仓库，交付检查时已出现无提交的 `.git`，所有项目文件仍未跟踪；本次没有执行 Git 初始化或提交。暂无可用 Git 版本比较基线，此次改动范围通过文件清单与业务文件哈希核对。

---

## 后续任务记录模板（填写时复制到最新记录上方）

```markdown
## YYYY-MM-DD — 具体任务名称

### 本次开发目标
- 目标与范围：

### 修改文件及主要类 / 函数
- 文件、类和函数：
- 具体修改及原因：

### 重要设计决定和讨论结论
- 已采用的决定及原因：
- 尚未实施的建议或待定事项：

### 编译、运行与测试结果
- 环境 / Kit / 配置：
- 静态检查（范围与结果）：
- 编译（命令或操作、结果；未执行则写明原因）：
- 运行 / 测试（步骤、预期、实际结果；未执行项和原因）：
- 历史证据（如有，注明不能证明的内容）：

### 遗留问题与交接
- 未解决问题 / 新增问题：
- 下一步：
- PROJECT_STATUS.md 已同步的状态：
```
