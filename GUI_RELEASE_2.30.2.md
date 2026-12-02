# DLT Viewer 2.30.2 Custom：列头筛选

这是基于本地 2.30.1 TCP Server 分支构建的 **2.30.2 custom**，不是 COVESA 官方 2.30.2 发布。此仓库包含完整 Viewer / QDlt / 插件原生源码及本地 AI CLI；原版程序、日志、FIBEX 和历史报告不得被覆盖。

## 列头绘制修正版 headerfix1

2026-12-02 修复列头漏斗区域的灰色矩形、背景边缘不连续以及原生裁剪导致漏斗不显示的问题。整列背景统一按主题绘制，漏斗直接绘制在该背景上，标题保留空间并使用省略号。新增 Windows/Fusion 主题、浅色/暗色/模型背景和 100%/150%/200% 渲染测试。版本仍为 2.30.2 custom，内部修订标识为 `column-filters-headerfix1`。

请使用完整修正版便携目录，不要与上一包混用 EXE/DLL。旧包独立保留，修正版在新的发布目录生成。

## 开始使用

解压便携 ZIP 到新目录，运行目录中的 DLT Viewer 可执行程序。不要只复制一个 EXE：QDlt、插件和 Qt/MinGW DLL 必须一起保留。

1. 打开日志，找到 **SessionId** 列。
2. 点击列名右侧的小漏斗，或右键列头。
3. 只看一个 SessionId：在下方 **Exact value** 输入十进制值（例如 4099），点击 **Only this exact value**。
4. 选择多个值：点击 **Deselect all**，勾选所需值，再点击 **Apply**。
5. 用搜索框定位值后，可点击 **Select visible only**，再点击 **Apply**。搜索框本身只搜索候选值，不直接修改日志视图。
6. 蓝色漏斗表示该列有筛选。**Clear column** 清除当前列，**Clear all columns** 清除所有列头筛选。

同一列多个值为 OR；不同列为 AND。列头筛选也与原有正/负筛选规则共同生效。全部取消勾选会显示零行；取消弹窗不改变现有筛选。

筛选使用原始行号索引，所以复制、搜索和导出沿用原有行号映射。列头筛选有效时，手工标记不能强行插入不匹配的行。清除列头筛选不清除原有普通规则或索引范围；如仍看不到全部数据，请检查原有筛选。

## 范围和限制

- 各列都有漏斗，包括 SessionId、ECU/APID/CTID、类型、时间和 Payload。
- ID 使用实际数值/原始 ID，不按自定义名称或说明标签匹配。SessionId 是精确十进制匹配，不是载荷文本搜索。
- 精确值区分大小写、不使用正则；Payload 使用完整解码文本规范化值，不使用界面截短的文本。时间使用程序的规范值，候选列表为准。
- 超过 10,000 个不同值时，候选列表会明确提示不完整。可以输入精确值，或清除该列；不会声称已枚举全部值。
- 列头筛选是本次程序会话状态，不写入项目或普通筛选文件；切换日志时会继续保留，需主动清除。退出程序后不会恢复。
- 枚举与重建索引可能需要等待；枚举可以取消，索引/导出期间禁止修改列头筛选。
- 保留源码中的 TCP Client/TCP Server、UDP、串口和原有插件。离线测试不代表真实 ECU 硬件联通性通过。
- 便携包可能沿用同一用户已有的 Viewer 设置。首次启动前应检查自动连接设置；构建/打包脚本只执行离线 Qt 测试，不启动真实连接。

## 历史离线证据与本轮验证边界

已有来源构建采用 Qt 5.15.2 / MinGW 8.1 x64 / Release，Windows 资源版本为 2.30.2.0。

来源已有离线测试覆盖漏斗点击、真实弹窗控件、搜索/勾选/精确输入/取消/清除、SessionId uint32 边界、多列组合、缓存标识、标记隔离和实际后台索引器反复筛选；headerfix1 的绘制回归覆盖上述主题、背景和缩放组合，并已有离屏与 Windows 平台验证。

来源历史记录还包含用户授权真实 DLT 的离线分组/原始行号验证。真实日志、FIBEX、绝对输入路径和历史报告不随源码或便携包分发；这不是目标仓库本轮重测结果，也不是 ECU 业务或硬件验收结论。迁移后必须重新执行构建、测试、打包及解压验证，以本轮退出码和新输出为准。

## 构建入口与两种源码布局

- **源码仓库**：原生源码与 CMake 构建入口位于仓库根，原生目录为 commander/doc/filters/noble/parser/plugin/qdlt/scripts/sdk/src。便携二进制包不含原生源码，重新构建须先取得对应源码 ZIP 或源码仓库。
- **对应源码 ZIP**：解压后进入 `dlt-viewer-2.30.2-custom-source`。外层保留构建/打包脚本、CLI 源码、CLI tests/examples、说明文档及 VS Code 任务；完整原生源码固定在 `gui-source/dlt-viewer-2.30.2`，其内部包含原生 CMakeLists、qt.conf、许可及全部 Viewer/QDlt/插件源码和原生测试。不把 CLI tests/examples 复制进原生子树。
- [build-gui-2.30.2.ps1](build-gui-2.30.2.ps1) 和 [package-gui-2.30.2.ps1](package-gui-2.30.2.ps1) 使用相同的 `SourceDirectory` 解析：不指定时，脚本根有 CMakeLists 则使用根目录，否则使用上述嵌套目录；显式相对路径也以脚本目录为基准。
- 构建输出始终为脚本目录下的 `artifacts/gui-build-2.30.2-mingw`，不在原生源码或原版二进制目录内构建。已有 CMake 缓存若来自不同源码目录，应保留旧输出并另行处理缓存后重新配置；打包会核对缓存的源码目录，不接受错配构建。
- 默认工具路径为 `C:/buildtools/cmake/bin/cmake.exe`、`C:/buildtools/Qt/5.15.2/mingw81_64`、`C:/buildtools/Qt/Tools/mingw810_64`；分别可用 `CMake`、`Qt`、`MinGW` 参数覆盖，构建并行度用 `Jobs` 指定。原生 CMake 还需要可发现的 Git；ZIP 不带 Git 历史，版本脚本允许无仓库时使用本地修订后缀。
- VS Code 任务 [Build DLT Viewer 2.30.2 and test column filters](.vscode/tasks.json) 调用外层根构建脚本，兼容两种布局。构建和打包均要求列筛选及列头绘制离屏测试通过，失败即停止，不放宽测试。

## 安全打包与对应源码

打包默认输出到 `artifacts/releases`；修正版或重试应通过 `ReleaseDirectory` 指定新的独立目录，例如 `artifacts/releases-headerfix1` 或新的带时间戳目录。相对路径以脚本目录为基准。脚本拒绝覆盖已有便携 stage、sourceStage、任一 ZIP 或 SHA256 报告。失败的 staging 只作为本地诊断材料保留，不能分发；再次尝试用新目录。

原生源码采用显式目录白名单及基线原生根构建配置/许可文件白名单，不递归复制仓库根。递归遍历排除 .git、cache/.cache、artifacts、build/build-*、CMakeFiles、__pycache__ 等生成目录，并拒绝链接/目录联接；CLI 使用独立的原有顶层 .py/.json/合成夹具白名单。qt.conf 和原生 LICENSE/MPL/发行说明从所选 `SourceDirectory` 取用，而 CLI 源码/文档/脚本来自脚本根。

选中输入及最终 staging 均检查私有/生成数据。仅允许外层 `tests/nonverbose.fibex` 自写合成数据库，以及源码包嵌套 `qdlt/tests/testfile.dlt` 的上游已有 **71 字节**夹具；其余 DLT/FIBEX/JSONL、Python 字节码和采集日志不得混入。发现受禁数据即失败，不能为了发包删除检查或忽略错误。根目录未入白名单的数据以及生成目录不被复制。

通过全部检查后才创建便携 ZIP、完整对应源码 ZIP 及 SHA256 报告，ZIP 包含必要的隐藏配置文件。两包均保留 MPL 和 Qt/MinGW 第三方许可声明及许可文本，见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。只可分发本轮成功生成并完成解压验证的完整包，不提交 artifacts 或历史报告。

另附本地 AI CLI，操作契约见 [AI_AGENT_GUIDE.md](AI_AGENT_GUIDE.md)；GUI 列头选择不自动传给 CLI。不得修改或复用原版 EXE/DLL，不得把解码成功、GUI 测试成功或打包成功解释为 ECU 软件通过。