# 全局 Debug 编辑器（Global Debug Editor）技术方案

> 本文档基于 [01-架构总览.md](file:///d:/Datas/UnrealProject/Mini/Docs/System/01-架构总览.md)、[02-运行时子系统.md](file:///d:/Datas/UnrealProject/Mini/Docs/System/02-运行时子系统.md)、[03-核心时序与数据分层.md](file:///d:/Datas/UnrealProject/Mini/Docs/System/03-核心时序与数据分层.md)、[04-编辑器工具架构.md](file:///d:/Datas/UnrealProject/Mini/Docs/System/04-编辑器工具架构.md) 与 [策划案.md](file:///d:/Datas/UnrealProject/Mini/Docs/User/策划案.md) 编写，并衔接 [时间日程子系统技术方案.md](file:///d:/Datas/UnrealProject/Mini/Docs/User/技术方案/时间日程子系统技术方案.md)、[任务子系统技术方案.md](file:///d:/Datas/UnrealProject/Mini/Docs/User/技术方案/任务子系统技术方案.md)、[世界表现与调度系统技术方案.md](file:///d:/Datas/UnrealProject/Mini/Docs/User/技术方案/世界表现与调度系统技术方案.md) 与 [流程控制与转场编排系统技术方案.md](file:///d:/Datas/UnrealProject/Mini/Docs/User/技术方案/流程控制与转场编排系统技术方案.md)，定义《四日灯火祭》**全局 Debug 编辑器（验收工具）** 的技术实现方案与页面交互设计。

---

## 一、设计目标、核心约束与为什么要这么设计

### 1.1 设计目标与核心约束

1. **独立编辑器模块与 Nomad Tab 形态**：新增 `MiniEditor`（`Type: Editor`）模块，注册可停靠的 UE 原生 Slate 面板（`SMiniGlobalDebugPanel`），通过菜单 `Tools -> Mini -> Global Debug Editor` 及工具栏快捷按钮打开，保证 Runtime 模块干净且 Shipping 打包零残留。
2. **草稿缓冲（Draft）与一键刷新原子提交**：面板修改日期、时段、小时与任务状态时仅写入本地草稿并标记 Dirty；点击**“一键刷新世界表现”**后才一次性按「时间 → 任务 → 世界刷新」顺序提交，避免中间态闪烁与冗余刷新。
3. **日期与时段跳转（含小时联动）**：支持直接选择 `Day 1 ~ Day 4`、目标时段（`清晨` / `午后` / `夜晚`）及具体小时（`6 ~ 23` 时），其中天数范围与时段列表均从 `UMiniDailyScheduleConfig` 动态读取，不硬编码。
4. **严禁独立覆写天气**：任何日期与时段组合下的天气均严格通过 `UMiniTimeSubsystem::GetWeatherForSlot` 从配置中只读派生。面板仅展示只读派生天气预览，不提供任何写入入口。
5. **全量任务状态开关**：动态列出配置中的全部 6 个事件（区分 `关键筹备` 与 `可选日常`），支持将任意任务切换为 `未接取` / `已接取` / `未完成（已过期）` / `已完成`，并提供快捷预设组合（如 `0/3`、`2/3`、`3/3` 关键筹备）以便快速验收 3 档结局。
6. **最小化 Runtime 改动**：经核对现有接口，`UMiniQuestSubsystem`、`UMiniGameFlowSubsystem` 与 `UMiniWorldDirectorSubsystem` 所需接口均已完备；仅需在 [MiniTimeSubsystem.h](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Public/Subsystem/Time/MiniTimeSubsystem.h) 补充 1 个只读 `GetScheduleConfig()`。
7. **控制层与视图层解耦**：将 PIE 世界绑定、子系统委托订阅、草稿联动、状态门禁与批量提交封装在纯 C++ 类 `FMiniDebugSessionController` 中，`SMiniGlobalDebugPanel` 仅负责渲染与事件转发，使核心逻辑可在无 UI 环境下通过 UE Automation Test 自动化验证。

### 1.2 为什么要这么设计

| 设计决策 | 为什么这么做 | 若不这么做的风险 |
| :--- | :--- | :--- |
| **1. 独立 `MiniEditor` 模块 + 原生 Slate `SDockTab`** | ① 严格隔离编辑器依赖（`UnrealEd` / `ToolMenus` / `WorkspaceMenuStructure`），保证 Runtime 模块 `Mini` 干净且 Shipping 构建零残留；<br>② 可停靠在 Viewport 旁或副屏，验收光照、粒子与 NPC 落位时不遮挡画面，不与 [AMiniFlowPlayerController](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Public/Gameplay/MiniFlowPlayerController.h) 的输入模式/鼠标捕获和 `UMiniGameFlowSubsystem` 输入锁冲突；<br>③ 为后续 [04-编辑器工具架构.md](file:///d:/Datas/UnrealProject/Mini/Docs/System/04-编辑器工具架构.md) 第 2 节“自定义策划配置编辑器”提供模块载体。 | 若做成游戏内 UMG 浮窗，会遮挡场景观察，必须额外处理 `FInputModeGameAndUI`、焦点抢占与 `EndingScreen` 叠加冲突，且编辑器代码会污染 Runtime 模块。 |
| **2. 草稿缓冲（Draft）+ 一键刷新原子提交** | 严格贴合 [01-架构总览.md](file:///d:/Datas/UnrealProject/Mini/Docs/System/01-架构总览.md)“表现更新统一收口”与 [04-编辑器工具架构.md](file:///d:/Datas/UnrealProject/Mini/Docs/System/04-编辑器工具架构.md)“应用当前 Debug 设定的日期时段与任务状态，再调用 `DebugRefreshWorld()` 一次”的规范。用户先配好一整套验收组合（如 `Day 4 夜晚 + 3 关键任务完成`），再触发唯一一次世界刷新。 | 若每改一个控件就立刻写子系统并刷新，会产生大量中间脏状态与冗余 `RefreshWorldPresentation` 调用；若只写子系统却不刷新，会导致 HUD/核心数据与场景表现脱节。 |
| **3. 固定提交顺序：`JumpToTime` → `SetQuestStateDebug` → `DebugRefreshWorld`** | 已核实 [MiniQuestSubsystem.cpp](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Private/Subsystem/Quest/MiniQuestSubsystem.cpp#L275-L282) 中 `HandleTimeChanged` 仅对 `Advance` / `Rest` 触发自动过期结算，`DebugJump` 不会误伤任务状态。先写时间、再逐项覆写任务、最后由 `UMiniGameFlowSubsystem::DebugRefreshWorld()` 统一采集最新上下文并刷新环境、NPC、物件与 HUD，语义完全原子。 | 分散调用或顺序错乱会导致世界求值拿到半套状态，或在转场/结局期间产生不可预期副作用。 |
| **4. 严禁天气覆写，仅做只读派生预览** | 严格遵守 [02-运行时子系统.md](file:///d:/Datas/UnrealProject/Mini/Docs/System/02-运行时子系统.md) 与 [04-编辑器工具架构.md](file:///d:/Datas/UnrealProject/Mini/Docs/System/04-编辑器工具架构.md) 的红线约束：天气永远由“日期 + 时段”从 `UMiniDailyScheduleConfig` 只读派生。面板仅通过 `UMiniTimeSubsystem::GetWeatherForSlot` 实时预览草稿对应的天气，不提供任何写入入口。 | 一旦允许独立改天气，验收时会出现“Day 2 午后却是祭典夜”等非法状态组合，污染验收结论并破坏规则单一真值来源。 |
| **5. 控制层 `FMiniDebugSessionController` 与 UI 层 `SMiniGlobalDebugPanel` 分离** | 将 PIE 世界追踪、子系统委托管理、草稿联动、门禁校验与批量提交全部内聚到纯 C++ 类 `FMiniDebugSessionController`；`SMiniGlobalDebugPanel` 仅做数据展示与事件转发。 | 若把子系统操作直接写死在 Slate Widget 中，不仅代码耦合臃肿，还无法在无 UI 环境下编写 UE Automation Test 进行自动化回归验证。 |
| **6. 最小化 Runtime 改动（仅增 1 个只读 Getter）** | `UMiniQuestSubsystem`、`UMiniGameFlowSubsystem`、`UMiniWorldDirectorSubsystem` 的接口已全部满足需求；仅在 `UMiniTimeSubsystem` 暴露只读 `GetScheduleConfig()`，让面板动态读取 `MinDay` / `MaxDay` / `PeriodDefinitions`，零硬编码。 | 若硬编码 `1~4` 天或 `6/12/18` 时，一旦策划调整配置资产，Debug 面板就会与真实排期脱节；若从 Settings 重复加载，可能与运行时实例不一致。 |
| **7. 基于 `EMiniFlowState` 的操作门禁与防重入** | 依据 [MiniGameFlowSubsystem.cpp](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Private/Subsystem/Flow/MiniGameFlowSubsystem.cpp#L104-L148)：<br>① 转场动画进行中（`FadingOut`/`BlackHoldSettling`/`FadingIn`）禁用全部提交操作；<br>② `EndingScreen` 状态下禁用“一键刷新”与“再次触发结局”，仅允许“一键全局重置”；<br>③ 批量提交期间置 `bIsApplyingDebugBatch = true` 屏蔽自身触发的中间委托回调，提交完成后统一回拉同步。 | 若不做门禁，在 `EndingScreen` 或转场中调用 `JumpToTime` / `SetQuestStateDebug` 后 `DebugRefreshWorld()` 会返回 `false`，导致流程状态机未切换但核心数据已被篡改。 |

---

## 二、模块与文件规划

| 文件路径 | 变更类型 | 职责说明 |
| :--- | :---: | :--- |
| [Mini.uproject](file:///d:/Datas/UnrealProject/Mini/Mini.uproject) | 修改 | 在 `Modules` 中注册 `MiniEditor` 模块（`Type: "Editor"`, `LoadingPhase: "PostEngineInit"`） |
| [MiniEditor.Target.cs](file:///d:/Datas/UnrealProject/Mini/Source/MiniEditor.Target.cs) | 修改 | `ExtraModuleNames.Add("MiniEditor")` |
| [MiniTimeSubsystem.h](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Public/Subsystem/Time/MiniTimeSubsystem.h) | 修改 | 新增只读方法 `GetScheduleConfig()` |
| `Source/MiniEditor/MiniEditor.Build.cs` | 新增 | 编辑器模块构建配置（依赖 `Mini`、`Core`、`CoreUObject`、`Engine`、`GameplayTags`、`InputCore`、`Slate`、`SlateCore`、`UnrealEd`、`ToolMenus`、`WorkspaceMenuStructure`） |
| `Source/MiniEditor/Public/MiniEditorModule.h` / `Private/MiniEditorModule.cpp` | 新增 | `FMiniEditorModule`：注册 Nomad Tab Spawner 与 `UToolMenus` 菜单/工具栏入口 |
| `Source/MiniEditor/Public/Debug/MiniDebugTypes.h` | 新增 | Debug 编辑器专用结构体与日志类别 `LogMiniEditor` |
| `Source/MiniEditor/Public/Debug/MiniDebugSessionController.h` / `Private/Debug/MiniDebugSessionController.cpp` | 新增 | 纯 C++ 会话控制器（PIE 绑定、委托管理、草稿联动、原子提交与门禁） |
| `Source/MiniEditor/Public/Debug/SMiniGlobalDebugPanel.h` / `Private/Debug/SMiniGlobalDebugPanel.cpp` | 新增 | Slate 可停靠全局 Debug 编辑器主面板 |
| `Source/MiniEditor/Private/Tests/MiniGlobalDebugEditorTest.cpp` | 新增 | 基于 UE Automation Framework 的 `FMiniDebugSessionController` 单元测试 |
| [04-编辑器工具架构.md](file:///d:/Datas/UnrealProject/Mini/Docs/System/04-编辑器工具架构.md) | 修改 | 代码落地后同步更新“全局 Debug 编辑器”章节以保持架构文档一致 |

---

## 三、数据结构与变量清单

### 3.1 数据结构定义（`Source/MiniEditor/Public/Debug/MiniDebugTypes.h`）

| 结构体 / 符号 | 变量名 | 类型 | 默认值 | 用途 |
| :--- | :--- | :--- | :--- | :--- |
| **`LogMiniEditor`** | — | `DECLARE_LOG_CATEGORY_EXTERN` | — | `MiniEditor` 模块专用日志类别 |
| **`FMiniDebugQuestItem`**<br>（单条任务展示与草稿项） | `QuestTag` | `FGameplayTag` | 无效 Tag | 任务唯一标识 |
| | `DisplayName` | `FText` | 空 | 任务界面显示名（取自 `FMiniQuestDefinition::DisplayName`） |
| | `Category` | `EMiniQuestCategory` | `OptionalDaily` | 任务分类（关键筹备 / 可选日常） |
| | `GrantedCausalTag` | `FGameplayTag` | 无效 Tag | 完成后生效的因果标记（仅只读展示） |
| | `RuntimeState` | `EMiniQuestState` | `NotAccepted` | 任务子系统当前的真实状态 |
| | `DraftState` | `EMiniQuestState` | `NotAccepted` | Debug 面板草稿中的目标状态 |
| **`FMiniDebugDraftState`**<br>（面板草稿缓冲） | `Day` | `int32` | `1` | 草稿目标天数（按 `MinDay ~ MaxDay` 夹紧） |
| | `Hour` | `int32` | `6` | 草稿目标小时（按首个时段起点 `~ 23` 夹紧） |
| | `PeriodTag` | `FGameplayTag` | 无效 Tag | 按 `Hour` 解析出的草稿目标时段 |
| | `PreviewWeatherTag` | `FGameplayTag` | 无效 Tag | 按 `(Day, PeriodTag)` 只读派生的预期天气 |
| | `Quests` | `TArray<FMiniDebugQuestItem>` | 空 | 按配置顺序排列的全部任务草稿项 |
| | `bHasPendingChanges` | `bool` | `false` | 草稿与运行时状态是否存在未提交差异 |
| **`FMiniDebugRuntimeState`**<br>（运行时只读状态镜像） | `bIsConnected` | `bool` | `false` | 是否已连接有效 PIE / Game 世界及全部 4 个核心子系统 |
| | `CurrentTime` | `FMiniTimeSnapshot` | 默认 | 当前运行时天数、小时、时段与派生天气 |
| | `FlowState` | `EMiniFlowState` | `FreePlay` | 流程编排器当前状态 |
| | `CompletedKeyQuestCount` | `int32` | `0` | 当前已完成的关键筹备任务数 |
| | `TotalKeyQuestCount` | `int32` | `0` | 配置中的关键筹备任务总数 |
| | `ActiveCausalTags` | `FGameplayTagContainer` | 空 | 当前已生效的全部因果标记 |
| | `bHasEndingResult` | `bool` | `false` | 是否已有结局结算结果 |
| | `LastEndingResult` | `FMiniEndingResult` | 默认 | 最近一次结算的结局结果 |
| **`FMiniDebugActionResult`**<br>（操作反馈结果） | `bSuccess` | `bool` | `false` | 上次操作是否执行成功 |
| | `Message` | `FText` | 空 | 展示在面板底部状态栏的反馈文案 |

### 3.2 类成员变量清单

| 类名 | 访问级别 | 变量名 | 类型 | 用途 |
| :--- | :--- | :--- | :--- | :--- |
| **`FMiniEditorModule`** | `public static` | `GlobalDebugTabName` | `const FName` | Nomad Tab 注册名（`"MiniGlobalDebugEditor"`） |
| **`FMiniDebugSessionController`** | `public` | `OnStateUpdated` | `FSimpleMulticastDelegate` | 运行时状态或草稿变更时通知 Slate 面板刷新 |
| | `private` | `BoundWorld` | `TWeakObjectPtr<UWorld>` | 当前绑定的 PIE / Game 世界 |
| | `private` | `TimeSubsystem` | `TWeakObjectPtr<UMiniTimeSubsystem>` | 时间子系统弱引用 |
| | `private` | `QuestSubsystem` | `TWeakObjectPtr<UMiniQuestSubsystem>` | 任务子系统弱引用 |
| | `private` | `FlowSubsystem` | `TWeakObjectPtr<UMiniGameFlowSubsystem>` | 流程子系统弱引用 |
| | `private` | `WorldDirectorSubsystem` | `TWeakObjectPtr<UMiniWorldDirectorSubsystem>` | 世界调度子系统弱引用 |
| | `private` | `RuntimeState` | `FMiniDebugRuntimeState` | 运行时只读状态镜像 |
| | `private` | `DraftState` | `FMiniDebugDraftState` | 当前编辑草稿 |
| | `private` | `LastActionResult` | `FMiniDebugActionResult` | 最近一次操作反馈 |
| | `private` | `bIsApplyingDebugBatch` | `bool` | 批量提交期间的防重入标记 |
| | `private` | `PostPIEStartedHandle` | `FDelegateHandle` | 监听 `FEditorDelegates::PostPIEStarted` |
| | `private` | `EndPIEHandle` | `FDelegateHandle` | 监听 `FEditorDelegates::EndPIE` |
| | `private` | `TimeChangedHandle` | `FDelegateHandle` | 监听 `UMiniTimeSubsystem::OnTimeChanged` |
| | `private` | `QuestChangedHandle` | `FDelegateHandle` | 监听 `UMiniQuestSubsystem::OnQuestStateChanged` |
| | `private` | `FlowStateChangedHandle` | `FDelegateHandle` | 监听 `UMiniGameFlowSubsystem::OnFlowStateChanged` |
| | `private` | `EndingPresentedHandle` | `FDelegateHandle` | 监听 `UMiniGameFlowSubsystem::OnEndingPresented` |
| | `private` | `EndingClosedHandle` | `FDelegateHandle` | 监听 `UMiniGameFlowSubsystem::OnEndingClosed` |
| | `private` | `WorldRefreshedHandle` | `FDelegateHandle` | 监听 `UMiniWorldDirectorSubsystem::OnWorldPresentationRefreshed` |
| **`SMiniGlobalDebugPanel`** | `private` | `Controller` | `TSharedPtr<FMiniDebugSessionController>` | 持有的会话控制器实例 |
| | `private` | `DayButtonBox` | `TSharedPtr<SHorizontalBox>` | 动态承载天数按钮组的容器 |
| | `private` | `PeriodButtonBox` | `TSharedPtr<SHorizontalBox>` | 动态承载时段按钮组的容器 |
| | `private` | `QuestListBox` | `TSharedPtr<SVerticalBox>` | 动态承载任务四态列表行的容器 |
| | `private` | `StateUpdatedHandle` | `FDelegateHandle` | 订阅 `Controller->OnStateUpdated` 的句柄 |

---

## 四、核心方法清单

### 4.1 Runtime 最小扩展（`UMiniTimeSubsystem`）

| 方法签名 | 说明 |
| :--- | :--- |
| `const UMiniDailyScheduleConfig* GetScheduleConfig() const` | 只读返回当前已加载的 `ScheduleConfig`，供 Debug 控制器读取天数范围与时段列表 |

### 4.2 模块入口（`FMiniEditorModule`）

| 方法签名 | 说明 |
| :--- | :--- |
| `virtual void StartupModule() override` | 注册 Nomad Tab Spawner 与 `UToolMenus::RegisterStartupCallback` |
| `virtual void ShutdownModule() override` | 注销 Nomad Tab Spawner 与 `UToolMenus` 扩展 |
| `void RegisterMenus()` | 向 `LevelEditor.MainMenu.Tools` 添加 `Mini -> Global Debug Editor` 菜单项及工具栏快捷按钮 |
| `TSharedRef<SDockTab> SpawnGlobalDebugTab(const FSpawnTabArgs& SpawnTabArgs)` | 创建 `SDockTab` 并装配 `SMiniGlobalDebugPanel` |

### 4.3 会话控制器（`FMiniDebugSessionController`）

| 分类 | 方法签名 | 说明 |
| :--- | :--- | :--- |
| **生命周期与世界绑定** | `void InitializeForEditor()` | 订阅 `FEditorDelegates::PostPIEStarted` / `EndPIE`；若已在 PIE 中则立即绑定 `GEditor->PlayWorld` |
| | `void Shutdown()` | 解除全部编辑器委托与子系统委托，清空弱引用与状态 |
| | `bool BindWorld(UWorld* InWorld)` | 校验并解析 4 个核心子系统，订阅其原生委托，初始化镜像并调用 `SyncDraftFromRuntime()`（供 PIE 与自动化测试复用） |
| | `void UnbindWorld()` | 解除当前世界全部委托，重置 `RuntimeState` 与 `DraftState` 并广播 `OnStateUpdated` |
| **草稿编辑（仅改本地缓冲）** | `void SyncDraftFromRuntime()` | 从当前运行时状态同步草稿，重置 `bHasPendingChanges = false` |
| | `void SetDraftDay(int32 NewDay)` | 按配置 `[MinDay, MaxDay]` 夹紧天数，重新只读派生 `PreviewWeatherTag` 并重算 Dirty |
| | `void SetDraftPeriod(const FGameplayTag& PeriodTag)` | 通过 `GetPeriodStartHour` 解析该时段起始小时，联动更新 `DraftState.Hour`、`PeriodTag` 与只读 `PreviewWeatherTag` |
| | `void SetDraftHour(int32 NewHour)` | 按配置 `[FirstPeriodStartHour, 23]` 夹紧小时，通过 `ResolvePeriodByHour` 联动 `PeriodTag` 与只读 `PreviewWeatherTag` |
| | `void SetDraftQuestState(const FGameplayTag& QuestTag, EMiniQuestState TargetState)` | 修改草稿中指定任务的目标状态并重算 Dirty |
| | `void SetAllDraftQuestsState(EMiniQuestState TargetState)` | 批量预设所有任务草稿状态（如全设为 `NotAccepted`） |
| | `void SetKeyDraftQuestsCompleted(int32 TargetCompletedCount)` | 快捷构造 `0/1/2/3` 档关键筹备完成数（仅改草稿，需点“一键刷新世界表现”生效） |
| **核心流程提交与门禁** | `bool CanApplyAndRefresh(FText* OutReason = nullptr) const` | 校验已连接、配置有效且 `FlowState == FreePlay` |
| | `bool CanTriggerEnding(FText* OutReason = nullptr) const` | 校验已连接、配置有效且 `FlowState == FreePlay` |
| | `bool CanResetGame(FText* OutReason = nullptr) const` | 校验已连接、配置有效且 `FlowState == FreePlay \|\| FlowState == EndingScreen` |
| | `FMiniDebugActionResult ApplyDraftAndRefreshWorld()` | 原子批量提交：`JumpToTime` → 逐项 `SetQuestStateDebug` → `DebugRefreshWorld()`，完成后回拉同步草稿并返回结果 |
| | `FMiniDebugActionResult TriggerEndingDebug()` | 校验门禁后调用 `FlowSubsystem->DebugTriggerEnding(false)` |
| | `FMiniDebugActionResult ResetGameDebug()` | 校验门禁后调用 `FlowSubsystem->RequestResetGame(false)`，成功后自动回拉同步草稿 |
| **只读查询与事件响应** | `const FMiniDebugRuntimeState& GetRuntimeState() const` | 获取运行时状态镜像供 UI 绑定 |
| | `const FMiniDebugDraftState& GetDraftState() const` | 获取当前草稿态供 UI 绑定 |
| | `const FMiniDebugActionResult& GetLastActionResult() const` | 获取最近一次操作结果 |
| | `void GetConfiguredDayRange(int32& OutMinDay, int32& OutMaxDay) const` | 读取配置天数范围（默认 `1 ~ 4`） |
| | `void GetConfiguredPeriods(TArray<FMiniTimePeriodConfig>& OutPeriods) const` | 读取配置时段列表（默认清晨/午后/夜晚） |
| | `void RefreshRuntimeSnapshot(bool bSyncDraftIfClean)` | 从 4 个子系统刷新 `RuntimeState`，并根据是否 Dirty 决定是否同步草稿 |
| | `void RecomputeDirtyFlag()` | 对比 `DraftState` 与 `RuntimeState` 计算 `bHasPendingChanges` |
| | `void HandleRuntimeSubsystemChanged(...)` | 响应各子系统委托（`bIsApplyingDebugBatch` 为 `true` 时跳过中间事件） |

### 4.4 Slate 面板（`SMiniGlobalDebugPanel`）

| 方法签名 | 说明 |
| :--- | :--- |
| `void Construct(const FArguments& InArgs)` | 初始化 `Controller`，构建 `SScrollBox` 四大分区并订阅 `OnStateUpdated` |
| `virtual ~SMiniGlobalDebugPanel() override` | 解除 `OnStateUpdated` 订阅并调用 `Controller->Shutdown()` |
| `TSharedRef<SWidget> BuildRuntimeStatusSection()` | 构建顶部 PIE 连接状态、运行时时间/派生天气/FlowState/因果标记与 Dirty 警示条 |
| `TSharedRef<SWidget> BuildTimeControlSection()` | 构建天数按钮组、时段按钮组、小时 `SSpinBox<int32>` 与只读派生天气牌 |
| `TSharedRef<SWidget> BuildQuestControlSection()` | 构建任务快捷预设行与动态 6 行任务四态切换矩阵 |
| `TSharedRef<SWidget> BuildFlowActionsSection()` | 构建主流程控制按钮组与操作反馈状态栏 |
| `void RebuildDynamicSections()` | 在绑定世界或配置变化时重建天数、时段按钮组与任务列表行 |

---

## 五、核心流程图

### 5.1 PIE 生命周期与世界绑定流

```mermaid
flowchart TD
    A["打开菜单 Tools -> Mini -> Global Debug Editor"] --> B["FMiniEditorModule::SpawnGlobalDebugTab"]
    B --> C["创建 SMiniGlobalDebugPanel 与 FMiniDebugSessionController"]
    C --> D{"当前是否存在活跃 PIE World?"}
    D -- "否" --> E["未连接提示态 (操作控件禁用)"]
    D -- "是" --> F["BindWorld(GEditor->PlayWorld)"]
    E --> G["等待 FEditorDelegates::PostPIEStarted"]
    G --> F
    F --> H["解析 Time / Quest / Flow / WorldDirector 子系统"]
    H --> I["订阅各子系统原生多播委托"]
    I --> J["RefreshRuntimeSnapshot + SyncDraftFromRuntime"]
    J --> K["通知 Slate 面板刷新"]
    K --> L["监听 FEditorDelegates::EndPIE"]
    L --> M["UnbindWorld() 解除委托并回到未连接态"]
```

### 5.2 日期 / 时段 / 小时联动与只读天气派生流

```mermaid
flowchart LR
    U1["修改天数 (Day 1~4)"] --> D1["SetDraftDay(Day)"]
    U2["点击时段 (清晨/午后/夜晚)"] --> D2["SetDraftPeriod(PeriodTag)"]
    U3["调整小时 (6~23)"] --> D3["SetDraftHour(Hour)"]

    D2 --> H1["GetPeriodStartHour -> 同步 Draft.Hour"]
    D3 --> P1["ResolvePeriodByHour -> 同步 Draft.PeriodTag"]

    D1 --> W["TimeSubsystem->GetWeatherForSlot(Draft.Day, Draft.PeriodTag)"]
    H1 --> W
    P1 --> W

    W --> R["更新只读 PreviewWeatherTag (无覆写入口)"]
    R --> DIRTY["RecomputeDirtyFlag() -> 广播 OnStateUpdated"]
```

### 5.3 “一键刷新世界表现”原子提交流程

```mermaid
sequenceDiagram
    actor Dev as 策划 / 开发
    participant UI as SMiniGlobalDebugPanel
    participant Ctrl as FMiniDebugSessionController
    participant Flow as UMiniGameFlowSubsystem
    participant Time as UMiniTimeSubsystem
    participant Quest as UMiniQuestSubsystem
    participant World as UMiniWorldDirectorSubsystem

    Dev->>UI: 调整日期/时段与任务状态 (仅改本地草稿)
    Dev->>UI: 点击 "一键刷新世界表现"
    UI->>Ctrl: ApplyDraftAndRefreshWorld()
    Ctrl->>Flow: CanApplyAndRefresh() 校验 FlowState == FreePlay
    alt 校验失败 (转场中 / 结局页 / 未连接)
        Ctrl-->>UI: 返回失败原因并在状态栏提示
    else 校验通过
        Ctrl->>Ctrl: 置 bIsApplyingDebugBatch = true
        Ctrl->>Time: JumpToTime(Draft.Day, Draft.Hour) [Reason = DebugJump]
        Note right of Time: 自动派生天气并广播 OnTimeChanged<br/>Quest 忽略 DebugJump 不触发过期
        loop 遍历草稿中全部任务
            Ctrl->>Quest: SetQuestStateDebug(QuestTag, DraftState)
        end
        Ctrl->>Flow: DebugRefreshWorld()
        Flow->>World: RefreshWorldPresentation(DebugRefresh)
        World-->>UI: 广播 OnWorldPresentationRefreshed (场景与 HUD 同步更新)
        Ctrl->>Ctrl: 置 bIsApplyingDebugBatch = false
        Ctrl->>Ctrl: RefreshRuntimeSnapshot() + SyncDraftFromRuntime()
        Ctrl-->>UI: 返回成功反馈并清除 Dirty 标记
    end
```

### 5.4 直接触发结局与一键全局重置流程

```mermaid
flowchart TD
    subgraph TriggerEnding["直接触发结局结算"]
        TE1["点击 直接触发结局结算"] --> TE2{"FlowState == FreePlay?"}
        TE2 -- "否" --> TE3["拒绝执行并提示先重置或等待转场"]
        TE2 -- "是" --> TE4["FlowSubsystem->DebugTriggerEnding(false)"]
        TE4 --> TE5["即时结算结局并进入 EndingScreen"]
        TE5 --> TE6["面板自动禁用一键刷新与触发结局，仅保留一键重置"]
    end

    subgraph ResetGame["一键全局重置"]
        RG1["点击 一键全局重置"] --> RG2{"FlowState 为 FreePlay 或 EndingScreen?"}
        RG2 -- "否 (转场中)" --> RG3["拒绝执行并提示等待转场结束"]
        RG2 -- "是" --> RG4["FlowSubsystem->RequestResetGame(false)"]
        RG4 --> RG5["清交互 -> 关结局 -> ResetTime -> ResetQuests -> 回 PlayerStart -> RefreshWorldPresentation(Reset)"]
        RG5 --> RG6["回到 FreePlay 并强制 SyncDraftFromRuntime()"]
    end
```

---

## 六、编辑器页面设计

### 6.1 窗口形态、入口与尺寸规范

- **Tab 注册类型**：`FTabManager::RegisterNomadTabSpawner` 注册为全局独立可停靠 Tab（Tab ID：`MiniGlobalDebugEditor`），支持拖拽停靠至 Level Editor 任意侧边栏、Viewport 旁或独立浮窗。
- **打开入口**：
  - 主菜单：`Tools -> Mini -> Global Debug Editor`
  - 关卡编辑器工具栏：`LevelEditor.LevelEditorToolBar.PlayToolBar` 右侧追加小型调试图标按钮（复用同一打开指令）。
- **尺寸与滚动策略**：
  - 建议默认浮窗尺寸 `440 x 760` px，面板最小宽度约束 `380` px（防止任务四态按钮换行错位）。
  - 根容器使用 `SScrollBox` 纵向滚动，保证低分辨率屏幕或半高停靠时所有操作按钮可达。

### 6.2 页面总体线框图

```text
+-------------------------------------------------------------------+
|  全局 Debug 编辑器 (四日灯火祭)              [● PIE 已连接]       |
+-------------------------------------------------------------------+
|  [运行时状态监控 (只读)]                                          |
|  当前时刻: Day 1  06:00 (清晨)        当前天气: 晴                |
|  流程状态: FreePlay                   关键筹备: 0 / 3             |
|  生效因果: (无)                                                   |
|  [!] 草稿有未应用的修改，点击「一键刷新世界表现」生效             |
+-------------------------------------------------------------------+
|  [日期与时段设置 (草稿)]                                          |
|  目标天数:  [ Day 1 ] [ Day 2 ] [ Day 3 ] [ Day 4 ]               |
|  目标时段:  [ 清晨 (06:00) ] [ 午后 (12:00) ] [ 夜晚 (18:00) ]    |
|  具体小时:  [  12  ^v ] 时   (调整小时自动联动所属时段)           |
|  预期天气:  [ 只读派生: 雨 ]  (由日期+时段自动派生，不可覆写)     |
+-------------------------------------------------------------------+
|  [任务状态开关 (草稿)]                                            |
|  快捷预设:  [ 全未接取 ] [ 关键 0/3 ] [ 关键 2/3 ] [ 关键 3/3 ]   |
|  ---------------------------------------------------------------  |
|  [关键] 修路灯 *                                                  |
|    [ 未接取 ]  [ 已接取 ]  [ 已过期 ]  [● 已完成 ]                |
|  [关键] 抢救灯笼                                                  |
|    [● 未接取 ] [ 已接取 ]  [ 已过期 ]  [ 已完成 ]                 |
|  [关键] 排练节目                                                  |
|    [● 未接取 ] [ 已接取 ]  [ 已过期 ]  [ 已完成 ]                 |
|  [日常] 采购花材                                                  |
|    [● 未接取 ] [ 已接取 ]  [ 已过期 ]  [ 已完成 ]                 |
|  [日常] 搬运木架                                                  |
|    [● 未接取 ] [ 已接取 ]  [ 已过期 ]  [ 已完成 ]                 |
|  [日常] 最后收尾                                                  |
|    [● 未接取 ] [ 已接取 ]  [ 已过期 ]  [ 已完成 ]                 |
+-------------------------------------------------------------------+
|  [流程快捷控制]                                                   |
|  [        一键刷新世界表现        ]  [ 同步运行时 ]               |
|  [      直接触发结局结算      ]  [      一键全局重置      ]       |
|  ---------------------------------------------------------------  |
|  状态: 已刷新世界表现 (Day 2 12:00 / 雨 / 关键筹备 1/3)           |
+-------------------------------------------------------------------+
```

> 注：线框图中 `*` 表示该任务（或时间）草稿值与当前运行时真实值不同；`●` 表示当前选中的互斥状态按钮。

### 6.3 Slate 控件树与布局规范

```text
SScrollBox (根容器，Padding = 10)
├── SBorder (区 1：运行时状态监控卡片，Style = "ToolPanel.GroupBorder")
│   └── SVerticalBox
│       ├── SHorizontalBox (标题 + PIE 连接状态徽章)
│       ├── SUniformGridPanel (2列：当前时刻 / 当前天气 / 流程状态 / 关键筹备进度)
│       ├── STag / STextBlock (当前生效因果 Tag 列表，AutoWrapText = true)
│       └── SBorder (Dirty 警示条，Visibility 绑定 bHasPendingChanges)
├── SBorder (区 2：日期与时段设置，Style = "ToolPanel.GroupBorder")
│   └── SVerticalBox
│       ├── STextBlock ("日期与时段设置")
│       ├── SHorizontalBox -> DayButtonBox (SUniformGridPanel / SHorizontalBox 动态生成 Day 1..N 按钮)
│       ├── SHorizontalBox -> PeriodButtonBox (动态生成时段快捷按钮)
│       ├── SHorizontalBox (标签 + SSpinBox<int32> 小时调节器，MinValue/MaxValue 由配置动态读取)
│       └── SBorder (只读派生天气信息牌：锁图标/只读标签 + 天气名 + 不可覆写说明)
├── SBorder (区 3：任务状态开关，Style = "ToolPanel.GroupBorder")
│   └── SVerticalBox
│       ├── STextBlock ("任务状态开关")
│       ├── SHorizontalBox (快捷预设按钮行：全未接取 / 关键 0/3 / 关键 2/3 / 关键 3/3)
│       └── SVerticalBox -> QuestListBox (动态生成 N 个任务块)
│           └── [每条任务] SBorder
│               └── SVerticalBox
│                   ├── SHorizontalBox ([关键]/[日常] 分类徽章 + 任务名 + * 变更标记)
│                   └── SUniformGridPanel (4列等宽互斥按钮：未接取 / 已接取 / 已过期 / 已完成)
└── SBorder (区 4：流程快捷控制与状态栏，Style = "ToolPanel.GroupBorder")
    └── SVerticalBox
        ├── SHorizontalBox
        │   ├── SButton ("一键刷新世界表现"，FillWidth = 0.7，Primary 样式)
        │   └── SButton ("同步运行时"，FillWidth = 0.3)
        ├── SUniformGridPanel (2列)
        │   ├── SButton ("直接触发结局结算")
        │   └── SButton ("一键全局重置")
        └── SBorder (底部状态栏，STextBlock 绑定 LastActionResult.Message)
```

### 6.4 交互状态与门禁矩阵

| 系统状态 | 连接徽章 | 日期/时段/任务编辑控件 | 一键刷新世界表现 | 同步运行时 | 直接触发结局结算 | 一键全局重置 | 禁用态 Tooltip / 提示说明 |
| :--- | :--- | :--- | :---: | :---: | :---: | :---: | :--- |
| **未连接 PIE** | 灰：`○ 等待 PIE 启动` | 禁用 | 禁用 | 禁用 | 禁用 | 禁用 | “请先启动 PIE 游戏会话” |
| **FreePlay（无草稿变更）** | 绿：`● PIE 已连接` | 启用 | 启用 | 禁用（无差异） | 启用 | 启用 | 刷新仍允许用于手动重刷验证 |
| **FreePlay（有草稿变更）** | 绿：`● PIE 已连接` | 启用（变更项带 `*`） | 启用（高亮） | 启用 | 启用（Tooltip 提示有未应用草稿） | 启用 | 顶部显示琥珀色 Dirty 警示条 |
| **转场进行中**（`FadingOut` / `BlackHoldSettling` / `FadingIn`） | 黄：`● 转场中...` | 禁用 | 禁用 | 禁用 | 禁用 | 禁用 | “黑屏转场进行中，请等待结束” |
| **EndingScreen**（结局结算页） | 蓝：`● 结局结算中` | 禁用 | 禁用 | 禁用 | 禁用 | **启用（高亮）** | “当前处于结局结算页，请先点击「一键全局重置」” |

### 6.5 视觉配色与信息层级约定

遵循 UE 5.4 原生暗色编辑器风格（基于 `FAppStyle::Get()`），不引入外部贴图资源：

| 语义元素 | 建议配色 / 样式策略 | 说明 |
| :--- | :--- | :--- |
| **面板分组底板** | `FAppStyle::GetBrush("ToolPanel.GroupBorder")` | 与 UE Details / World Settings 保持一致的卡片分组感 |
| **PIE 已连接 / 操作成功** | 柔和绿 `(0.25f, 0.78f, 0.42f)` | 连接指示点与状态栏成功提示 |
| **Dirty 警示 / 转场中** | 琥珀黄 `(0.95f, 0.72f, 0.22f)` | 草稿未应用警示条与单行 `*` 差异标记 |
| **操作失败 / 门禁报错** | 柔和红 `(0.90f, 0.30f, 0.30f)` | 状态栏错误提示 |
| **任务分类徽章** | `[关键]` 金色 `(0.95f, 0.75f, 0.30f)`；`[日常]` 浅灰蓝 `(0.62f, 0.70f, 0.80f)` | 一眼区分影响 3 档结局的关键筹备任务 |
| **选中态互斥按钮** | 天数 / 时段 / 任务状态选中按钮使用 `FAppStyle::GetBrush("DetailsView.CategoryTop")` 或高亮 Tint `(0.18f, 0.45f, 0.78f)` | 清晰区分当前草稿选中项与未选中项 |
| **只读派生天气牌** | 深灰底板 + 禁用交互（`IsEnabled(false)` 但保持高对比度文字） | 视觉上明确传达“只读派生、不可覆写”的架构边界 |

---

## 七、验证计划

### 7.1 编译验证

使用 UnrealBuildTool 编译 `MiniEditor Win64 Development` 目标，确保新增的 `MiniEditor` 模块、Runtime 头文件改动及所有依赖无编译/链接错误：
```powershell
& "D:\Program Files\Epic Games\UE_5.4\Engine\Build\BatchFiles\Build.bat" MiniEditor Win64 Development "d:\Datas\UnrealProject\Mini\Mini.uproject" -WaitMutex -FromMsBuild
```

### 7.2 自动化测试（UE Automation Framework）

新增测试套件 `Mini.Editor.GlobalDebugController`（位于 `Source/MiniEditor/Private/Tests/MiniGlobalDebugEditorTest.cpp`），覆盖以下场景：
1. **初始绑定与草稿同步**：绑定测试 `UWorld` 后，`RuntimeState.bIsConnected == true`，草稿时间与 6 个任务状态与运行时一致，`bHasPendingChanges == false`。
2. **日期 / 时段 / 小时联动与只读派生天气**：
   - `SetDraftPeriod(Time.Period.Afternoon)` 自动将 `Draft.Hour` 设为 `12` 并派生对应天气；
   - `SetDraftHour(20)` 自动解析 `Draft.PeriodTag == Time.Period.Night` 并派生夜晚天气；
   - `SetDraftDay(4)` + `SetDraftPeriod(Time.Period.Night)` 派生 `Time.Weather.FestivalNight`；
   - 验证提交前运行时 `UMiniTimeSubsystem` 保持原值不变。
3. **一键刷新原子提交**：修改草稿时间与任务状态后调用 `ApplyDraftAndRefreshWorld()`，校验返回成功、时间与任务已更新、`UMiniWorldDirectorSubsystem` 刷新原因为 `EMiniWorldRefreshReason::DebugRefresh` 且 `bHasPendingChanges` 归零。
4. **3 档结局触发与门禁**：分别预设关键任务完成数为 `0` / `2` / `3`，提交后调用 `TriggerEndingDebug()`，校验命中 `Ending.DimGlow` / `Ending.WarmTownNight` / `Ending.RadiantFestival`；校验 `EndingScreen` 下 `CanApplyAndRefresh() == false` 且 `CanTriggerEnding() == false`，`CanResetGame() == true`。
5. **一键全局重置**：在 `EndingScreen` 调用 `ResetGameDebug()`，校验回到 `FreePlay`、时间恢复 Day 1 6 时、任务全量恢复 `NotAccepted`、角色回到 `PlayerStart` 且草稿自动同步清零。

同时回归运行既有自动化测试（`Mini.GameFlow`、`Mini.WorldStateEvaluator`）确保无回归。

### 7.3 手动验收步骤（UE Editor PIE）

1. 在 UE 5.4 编辑器中打开 `DemoMap`，点击菜单 `Tools -> Mini -> Global Debug Editor` 打开可停靠面板，确认未启动 PIE 时显示“等待 PIE 启动”且所有操作按钮禁用。
2. 启动 PIE，确认面板自动连接并显示当前 Day 1 06:00 清晨状态与 6 个任务。
3. 在面板中选择 `Day 2` + `午后`，确认天气只读预览变为 `雨`，且无天气覆写控件；将 `修路灯` 设为 `已完成`，点击 **一键刷新世界表现**，观察场景光照、路灯物件状态、NPC 落位及左上角 HUD 一次性同步更新。
4. 点击 `关键 3/3` 快捷预设并点击 **一键刷新世界表现**，再点击 **直接触发结局结算**，验证立即进入黑屏并弹出“璀璨的满月灯火祭”结算页。
5. 点击面板 **一键全局重置**，验证即时关闭结算页、恢复 Day 1 清晨、任务全部归零且主角瞬移回 `PlayerStart`。
