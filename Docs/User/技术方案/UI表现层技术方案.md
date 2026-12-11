# UI 表现层（HUD & Screens）技术方案

> 本文档基于 [01-架构总览.md](file:///d:/Datas/UnrealProject/Mini/Docs/System/01-架构总览.md)、[02-运行时子系统.md](file:///d:/Datas/UnrealProject/Mini/Docs/System/02-运行时子系统.md)、[03-核心时序与数据分层.md](file:///d:/Datas/UnrealProject/Mini/Docs/System/03-核心时序与数据分层.md)、[04-编辑器工具架构.md](file:///d:/Datas/UnrealProject/Mini/Docs/System/04-编辑器工具架构.md) 与 [策划案.md](file:///d:/Datas/UnrealProject/Mini/Docs/User/策划案.md) 编写，并衔接 [时间日程子系统技术方案.md](file:///d:/Datas/UnrealProject/Mini/Docs/User/技术方案/时间日程子系统技术方案.md)、[任务子系统技术方案.md](file:///d:/Datas/UnrealProject/Mini/Docs/User/技术方案/任务子系统技术方案.md)、[世界表现与调度系统技术方案.md](file:///d:/Datas/UnrealProject/Mini/Docs/User/技术方案/世界表现与调度系统技术方案.md)、[交互与对话系统技术方案.md](file:///d:/Datas/UnrealProject/Mini/Docs/User/技术方案/交互与对话系统技术方案.md) 与 [流程控制与转场编排系统技术方案.md](file:///d:/Datas/UnrealProject/Mini/Docs/User/技术方案/流程控制与转场编排系统技术方案.md)，定义《四日灯火祭》**UI 表现层（HUD & Screens）**的待完善内容、完整技术实现方案与 UMG 视觉排版规范。

---

## 一、设计目标、现状盘点与核心架构动机

### 1.1 现状与待完善内容盘点

当前 UI 表现层已基于 `UMiniFlowWidget`、`UMiniDialogueWidget`、`UMiniDialogueOptionWidget` 与 `AMiniFlowPlayerController` 打通基础交互与结算闭环，但对照架构文档与策划体验目标，仍存在以下明确缺口与痛点：

| 模块 | 当前状态 | 待完善内容（缺口与痛点） | 优先级 |
| :--- | :--- | :--- | :--- |
| **1. NPC 头顶铭牌** | **缺失**（仅在 [MiniInteractableComponent.h](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Public/Gameplay/MiniInteractableComponent.h) 预留 `GetDisplayName()` / `GetTargetTag()`） | 1. 缺少铭牌 Widget 基类与挂载组件，NPC 无法在头顶显示名称、当前状态短标签（如 `打铁` / `摆摊` / `避雨`）及角色区分色<br>2. 缺少与 NPC 在场状态（`bIsPresent`）、对话状态、转场/结局状态的自动显隐联动及可见距离裁剪 | **P0** |
| **2. 黑屏转场遮罩** | [MiniFlowPlayerController.cpp](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Private/Gameplay/MiniFlowPlayerController.cpp#L165-L188) 使用 `PlayerCameraManager->StartCameraFade` | 1. **层级缺陷**：`CameraFade` 绘制在 3D 场景与 UMG 之间，**无法遮住 Screen 空间的 NPC 铭牌及其他 UMG 控件**，只能手动开关 `ClockText` 显隐<br>2. 无法让结局结算页自然叠加在全黑遮罩之上 | **P0** |
| **3. 交互提示** | [MiniFlowWidget.cpp](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Private/Gameplay/MiniFlowWidget.cpp#L30-L33) 直接对 `PromptText` 执行 `SetText` | 1. 提示文本为空时未隐藏外层容器，在 UMG 中加底框/胶囊样式后会残留空框<br>2. 每 `0.12s` 轮询无条件刷新，缺少文本变更去重与显隐动效钩子 | **P0** |
| **4. 轻量对话框与选项** | [MiniDialogueWidget.cpp](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Private/Gameplay/MiniDialogueWidget.cpp) / [MiniDialogueOptionWidget.cpp](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Private/Gameplay/MiniDialogueOptionWidget.cpp) 已接通正文与按钮 | 1. `SetupOption` 仅传纯文本 `DisplayText`，丢失 `ActionType` 与 `CostHours`，**UI 无法对“耗时推进 / 接取任务 / 参加祭典 / 普通关闭”做视觉区分**<br>2. 控制器支持按 `1–4` 选选项与 `Esc` 关闭，但按钮未显示快捷键序号，对话框缺少底部按键提示<br>3. `UButton` 默认 `IsFocusable = true`，点击后容易抢占键盘焦点导致 `1–4` / `Esc` 快捷键失灵 | **P0** |
| **5. 常驻 HUD（时钟与任务提示）** | 单一 `ClockText` 拼接 `"第 1 天   6:00   晴"` | 1. 小时未补零（`6:00` → `06:00`），未展示时段名（清晨 / 午后 / 夜晚）<br>2. 缺少结构化只读视图与蓝图刷新事件，难以驱动天气图标与时段配色<br>3. 缺少极简已接取待办面板与接取/完成轻量 Toast 反馈 | **P1** |
| **6. 结局结算页** | [MiniFlowWidget.cpp](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Private/Gameplay/MiniFlowWidget.cpp#L35-L42) 展示标题、描述、关键筹备数与重开按钮 | 1. `FMiniEndingResult` 未标注 `BlueprintType`，蓝图无法按 3 档结局（`Ending.DimGlow` / `WarmTownNight` / `RadiantFestival`）切换主题色与氛围表现<br>2. 缺少按键提示文案（`按 Enter 或点击按钮重新开始`）与弹出动效钩子 | **P1** |
| **7. 健壮性与模块依赖** | 绑定控件多处直接解引用；[Mini.Build.cs](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Mini.Build.cs) 将 `UMG` 放在 `PrivateDependencyModuleNames` | 1. 补充控件防御性空指针判断<br>2. 将 `UMG` 移至 `PublicDependencyModuleNames`（`Public/Gameplay/` 公开头文件已继承 `UUserWidget`，新增 `UWidgetComponent` 同样需要）<br>3. 代码落地后同步更新 `Docs/System/` 架构文档 | **P1** |

### 1.2 核心约束与“为什么要这么设计”

1. **纯表现与交互转发定位**：UI 层严禁持有核心游戏状态或直接修改业务数据，所有时间、任务、天气、结局与 NPC 状态均通过只读视图结构体或事件订阅从子系统投影获得。
2. **100% 向后兼容既有 `BindWidget` 与自动化测试**：保留 `WBP_MiniFlow`、`WBP_MiniDialogue`、`WBP_MiniDialogueOption` 既有全部必选 `BindWidget` 名称与类型，所有新增增强控件全部采用 `BindWidgetOptional`，确保 [MiniDemoMapFlowTest.cpp](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Private/Tests/MiniDemoMapFlowTest.cpp) 与未升级的旧蓝图零报错运行。
3. **单向事件驱动与转场窗口同步**：时间/世界表现更新仅响应 `UMiniWorldDirectorSubsystem::OnWorldPresentationRefreshed`，任务待办更新响应 `UMiniQuestSubsystem::OnQuestStateChanged`，保持与黑屏转场窗口一致的刷新节奏。

| 设计决策 | 为什么要这么设计 | 若不这么做的风险 |
| :--- | :--- | :--- |
| **1. 采用 UMG `FadeOverlay` 替代 `CameraFade`，保留未绑定时自动回退** | `PlayerCameraManager::StartCameraFade` 绘制在 3D 场景与 UMG 之间，无法遮挡 Screen 空间铭牌与其他 UMG。将 `FadeOverlay` 置于 `WBP_MiniFlow` 第 3 层（对话框之上、结局页之下），可一次性遮蔽全屏所有表现元素，并在旧蓝图未放置 `FadeOverlay` 时自动回退保证兼容。 | 黑屏转场时 NPC 头顶铭牌、HUD 或对话残影穿透黑屏，破坏转场沉浸感。 |
| **2. NPC 铭牌采用 `EWidgetSpace::Screen` + `AddToPlayerScreen(10)` 分层** | `Screen` 空间铭牌文字锐利、不受场景光照/雾/后处理干扰且天然面向镜头；配合 `AMiniFlowPlayerController` 将 `FlowWidget` 置于 `ZOrder = 10`，天然保证主界面、黑屏遮罩与结局页永远压在世界铭牌之上。 | 若用 `World` 空间铭牌，受雾效与曝光影响严重且远近缩放难以控制；若不区分 ZOrder，铭牌会压住对话框或黑屏遮罩。 |
| **3. 铭牌采用 `0.15s` 轻量定时器裁剪距离，不开启每帧 Tick** | 仅 3 名核心 NPC，用 `0.15s` 定时器检查与玩家距离并联动 `bIsPresent`、对话锁与转场状态，开销极低且逻辑集中。 | 每帧 Tick 遍历计算增加不必要开销，且易与蓝图 Tick 产生执行顺序问题。 |
| **4. 任务完成 Toast 在黑屏期暂存，待 `Finished` 淡入后再弹出** | 耗时任务是在 `BlackHold` 全黑窗口内调用 `CompleteQuest` 的，此时屏幕全黑，立即弹出 Toast 会被 `FadeOverlay` 完全盖住。控制器暂存待展示的完成通知，待 `FadeIn` 结束后弹出 `2.5s` Toast，反馈清晰可见。 | 玩家完成关键筹备后黑屏结束看不到任何完成提示，感知不到状态推进。 |
| **5. 按钮强制 `SetIsFocusable(false)` 配合 `GameAndUI` 模式** | 对话框支持鼠标点击与键盘 `1–4` / `Esc` 混用。`UButton` 默认可聚焦，点击后容易截获键盘输入导致快捷键失灵。 | 玩家用鼠标点过一次或悬停后按 `Esc` / `1–4` 无响应。 |

---

## 二、整体架构与单向数据流

### 2.1 数据流与事件订阅拓扑

```mermaid
flowchart TB
    subgraph Core["核心与调度子系统（只读数据源 / 事件发布）"]
        TimeSys["UMiniTimeSubsystem\n(天数 / 小时 / 时段 / 天气)"]
        QuestSys["UMiniQuestSubsystem\n(OnQuestStateChanged / 任务定义)"]
        WorldDir["UMiniWorldDirectorSubsystem\n(OnWorldPresentationRefreshed)"]
        InterSys["UMiniInteractionSubsystem\n(OnDialogueOpened / Updated / Closed)"]
        FlowSys["UMiniGameFlowSubsystem\n(OnTransitionPhaseChanged / OnEndingPresented / OnFlowStateChanged)"]
    end

    subgraph Controller["玩家控制器转发层"]
        PC["AMiniFlowPlayerController\n(输入路由 / 提示去重 / 视图组装 / Toast 调度)"]
    end

    subgraph UI["UI 表现层 (HUD & Screens)"]
        FlowW["UMiniFlowWidget (WBP_MiniFlow · ZOrder=10)\n- 常驻 HUD (FMiniHudTimeView & FMiniHudQuestView)\n- 任务 Toast (QuestToastPanel)\n- 交互提示胶囊 (PromptContainer)\n- 轻量对话框 (UMiniDialogueWidget)\n- UMG 黑屏遮罩 (FadeOverlay)\n- 结局结算页 (EndingPanel)"]
        DlgW["UMiniDialogueWidget (WBP_MiniDialogue)\n- 说话人 / 正文 / 操作提示"]
        OptW["UMiniDialogueOptionWidget (WBP_MiniDialogueOption)\n- 快捷键 [1-4] / 动作类型 / 耗时徽标"]
        NameplateC["UMiniNpcNameplateComponent\n(UWidgetComponent · Screen Space)"]
        NameplateW["UMiniNpcNameplateWidget (WBP_MiniNpcNameplate)\n- 角色名 / 日程状态短标签 / 区分色条"]
    end

    WorldDir -->|"快照刷新"| PC
    QuestSys -->|"任务状态变更"| PC
    InterSys -->|"对白事件"| PC
    FlowSys -->|"转场 / 结局事件"| PC
    TimeSys -.->|"只读查询"| PC
    PC -->|"视图数据下发"| FlowW
    FlowW --> DlgW
    DlgW --> OptW
    OptW -->|"点击索引"| DlgW
    DlgW -->|"选项转发"| FlowW
    FlowW -->|"SelectDialogueOption / RestartFromEnding"| PC

    WorldDir -->|"快照刷新"| NameplateC
    FlowSys -->|"转场/结局隐藏"| NameplateC
    InterSys -->|"对话显隐联动"| NameplateC
    NameplateC --> NameplateW
```

### 2.2 `WBP_MiniFlow` 内部层级（Z-Order）规划

`AMiniFlowPlayerController` 通过 `FlowWidget->AddToPlayerScreen(10)` 挂载主界面，其内部从底到顶分为 5 层：

1. **Layer 0（ZOrder = 0 · 常驻 HUD）**：左上角时钟/时段/天气卡片（`HudPanel`）、紧邻其下的极简待办面板（`QuestTrackerPanel`）及顶部居中轻量提示（`QuestToastPanel`）。
2. **Layer 1（ZOrder = 10 · 交互提示）**：屏幕中下方交互提示胶囊（`PromptContainer` → `PromptText`）。
3. **Layer 2（ZOrder = 20 · 轻量对话框）**：屏幕下方居中对白面板（`DialogueWidget`）。
4. **Layer 3（ZOrder = 30 · UMG 黑屏转场遮罩）**：全屏纯黑遮罩（`FadeOverlay`），完整覆盖 Layer 0~2 与世界空间/Screen 空间的 NPC 铭牌。
5. **Layer 4（ZOrder = 40 · 结局结算页）**：居中结局卡片（`EndingPanel`），位于 `FadeOverlay` 之上，确保结局在全黑背景下清晰显示。

---

## 三、模块与文件规划

延续项目 `Source/Mini/Public|Private/Data/`、`Gameplay/`、`Tests/` 对称结构，完整文件规划如下：

| 层级 | 文件 | 变更 | 职责说明 |
| :--- | :--- | :---: | :--- |
| **模块构建** | [Mini.Build.cs](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Mini.Build.cs) | 修改 | 将 `"UMG"` 从 `PrivateDependencyModuleNames` 移至 `PublicDependencyModuleNames` |
| **数据与视图** | [MiniInteractionTypes.h](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Public/Data/Interaction/MiniInteractionTypes.h) | 修改 | 为 `EMiniDialogueOptionAction` 与 `FMiniDialogueResolvedOption` 暴露 `BlueprintType` / `BlueprintReadOnly` |
| **数据与视图** | [MiniFlowTypes.h](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Public/Data/Flow/MiniFlowTypes.h) | 修改 | 为 `FMiniEndingResult` 暴露 `BlueprintType` / `BlueprintReadOnly` |
| **数据与视图** | `Source/Mini/Public/Gameplay/MiniHudTypes.h` | 新增 | 定义纯表现只读结构体：`FMiniHudTimeView`、`FMiniHudQuestEntry`、`FMiniHudQuestView`、`FMiniHudQuestToast` |
| **NPC 铭牌** | `Source/Mini/Public/Gameplay/MiniNpcNameplateWidget.h` / `.cpp` | 新增 | NPC 头顶铭牌 UMG 基类（`NameText`、`StatusText`、`BP_OnNameplateUpdated`） |
| **NPC 铭牌** | `Source/Mini/Public/Gameplay/MiniNpcNameplateComponent.h` / `.cpp` | 新增 | `UWidgetComponent`（Screen Space），联动在场状态、日程 `StatusLabel`、对话/转场隐藏与距离裁剪 |
| **主流程 UI** | [MiniFlowWidget.h](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Public/Gameplay/MiniFlowWidget.h) / [MiniFlowWidget.cpp](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Private/Gameplay/MiniFlowWidget.cpp) | 修改 | 扩展 `BindWidgetOptional`（拆分时间、待办、Toast、提示容器、UMG `FadeOverlay`、结局提示）、转场透明度插值与蓝图钩子 |
| **对话 UI** | [MiniDialogueWidget.h](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Public/Gameplay/MiniDialogueWidget.h) / [MiniDialogueWidget.cpp](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Private/Gameplay/MiniDialogueWidget.cpp) | 修改 | 透传 `FMiniDialogueResolvedOption`、增加 `SpeakerPanel` / `ControlHintText` 及打开/更新/关闭蓝图钩子 |
| **对话 UI** | [MiniDialogueOptionWidget.h](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Public/Gameplay/MiniDialogueOptionWidget.h) / [MiniDialogueOptionWidget.cpp](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Private/Gameplay/MiniDialogueOptionWidget.cpp) | 修改 | 结构化 `SetupOption`、`ShortcutText`（1–4）、`CostBadgeContainer`/`CostBadgeText`、`SetIsFocusable(false)` 与动作着色钩子 |
| **控制器** | [MiniFlowPlayerController.h](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Public/Gameplay/MiniFlowPlayerController.h) / [MiniFlowPlayerController.cpp](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Private/Gameplay/MiniFlowPlayerController.cpp) | 修改 | `AddToPlayerScreen(10)`、提示去重、订阅任务变更驱动待办与 Toast、转场遮罩路由、组装 `FMiniHudTimeView` |
| **测试与文档** | `Source/Mini/Private/Tests/MiniUiPresentationTest.cpp` | 新增 | 覆盖 HUD 补零/待办/Toast、提示容器显隐、UMG 黑屏遮罩四阶段、选项徽标与 NPC 铭牌联动 |
| **测试与文档** | [02-运行时子系统.md](file:///d:/Datas/UnrealProject/Mini/Docs/System/02-运行时子系统.md) / [04-编辑器工具架构.md](file:///d:/Datas/UnrealProject/Mini/Docs/System/04-编辑器工具架构.md) | 修改 | 代码落地后同步更新 UI 层架构说明与 UMG 控件绑定清单 |

---

## 四、数据结构与蓝图接口清单

### 4.1 既有结构体的蓝图只读暴露

1. **[MiniInteractionTypes.h](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Public/Data/Interaction/MiniInteractionTypes.h)**：
   - `EMiniDialogueOptionAction` 增加 `UENUM(BlueprintType)`；
   - `FMiniDialogueResolvedOption` 增加 `USTRUCT(BlueprintType)`，字段 `OptionIndex`、`DisplayText`、`ActionType`、`TargetQuestTag`、`NextEntryId`、`CostHours` 标注 `UPROPERTY(BlueprintReadOnly, Category = "Dialogue")`。
2. **[MiniFlowTypes.h](file:///d:/Datas/UnrealProject/Mini/Source/Mini/Public/Data/Flow/MiniFlowTypes.h)**：
   - `FMiniEndingResult` 增加 `USTRUCT(BlueprintType)`，字段 `EndingTag`、`Title`、`Description`、`CompletedKeyQuestCount`、`TotalKeyQuestCount` 标注 `UPROPERTY(BlueprintReadOnly, Category = "Ending")`。

### 4.2 新增纯表现视图结构体（`Source/Mini/Public/Gameplay/MiniHudTypes.h`）

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Data/Quest/MiniQuestTypes.h"
#include "GameplayTagContainer.h"
#include "MiniHudTypes.generated.h"

USTRUCT(BlueprintType)
struct FMiniHudTimeView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	int32 Day = 1;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	int32 Hour = 6;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FGameplayTag PeriodTag;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FGameplayTag WeatherTag;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FText DayText; // 如 "第 1 天"

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FText TimeText; // 两位补零，如 "06:00"

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FText PeriodText; // 清晨 / 午后 / 夜晚

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FText WeatherText; // 晴 / 雨 / 阴 / 祭典夜

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FText CombinedClockText; // 兼容单文本框，如 "第 1 天  清晨  06:00  晴"
};

USTRUCT(BlueprintType)
struct FMiniHudQuestEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FGameplayTag QuestTag;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	EMiniQuestCategory Category = EMiniQuestCategory::OptionalDaily;
};

USTRUCT(BlueprintType)
struct FMiniHudQuestView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	TArray<FMiniHudQuestEntry> ActiveQuests; // 仅包含当前 Accepted 状态，关键筹备优先排序

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	int32 CompletedKeyQuestCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	int32 TotalKeyQuestCount = 0;
};

USTRUCT(BlueprintType)
struct FMiniHudQuestToast
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FText QuestDisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	EMiniQuestState NewState = EMiniQuestState::Accepted;

	UPROPERTY(BlueprintReadOnly, Category = "HUD")
	FText MessageText; // 如 "已接取：帮老铁修路灯" 或 "已完成：帮老铁修路灯"
};
```

---

## 五、核心类与交互时序详细设计

### 5.1 NPC 头顶铭牌系统（`UMiniNpcNameplateWidget` & `UMiniNpcNameplateComponent`）

1. **`UMiniNpcNameplateWidget`（继承 `UUserWidget`）**：
   - 绑定控件：
     - `NameText`（`UTextBlock*`，`BindWidget`）：显示角色名称；
     - `StatusText`（`UTextBlock*`，`BindWidgetOptional`）：显示当前日程状态短标签（如 `打铁`、`摆摊`、`避雨`、`赏灯`）；当 `InStatusLabel.IsEmpty()` 时自动设为 `Collapsed`，否则设为 `HitTestInvisible`。
   - 公共方法：`void UpdateNameplate(const FText& InDisplayName, const FText& InStatusLabel, const FLinearColor& InAccentColor);`
   - 蓝图事件：`UFUNCTION(BlueprintImplementableEvent, Category = "Nameplate") void BP_OnNameplateUpdated(const FText& DisplayName, const FText& StatusLabel, const FLinearColor& AccentColor);`（用于驱动顶部角色区分色条颜色或名字微光）。

2. **`UMiniNpcNameplateComponent`（继承 `UWidgetComponent`，`BlueprintSpawnableComponent`）**：
   - 默认构造参数：`SetWidgetSpace(EWidgetSpace::Screen)`、`SetDrawAtDesiredSize(true)`、`SetPivot(FVector2D(0.5f, 1.0f))`、`SetCollisionEnabled(ECollisionEnabled::NoCollision)`。
   - 可配置属性（`EditAnywhere, Category = "Nameplate"`）：
     - `FLinearColor AccentColor = FLinearColor(0.95f, 0.78f, 0.42f, 1.0f);`（在 NPC 蓝图实例上按角色设置区分色）；
     - `float MaxVisibleDistance = 1200.0f;`（超出距离自动隐藏，避免远处文字堆叠）；
     - `bool bHideDuringDialogue = true;`（打开对话时自动隐藏）。
   - 事件订阅与生命周期：
     - `BeginPlay`：初始化 Widget 实例，订阅 `UMiniWorldDirectorSubsystem::OnWorldPresentationRefreshed`、`UMiniGameFlowSubsystem::OnFlowStateChanged`、`UMiniInteractionSubsystem::OnDialogueOpened` 与 `OnDialogueClosed`；启动 `0.15s` 循环定时器做玩家距离裁剪，并立即刷新一次；
     - `EndPlay`：清除定时器并完整解绑所有子系统委托。
   - 数据读取与显隐仲裁：
     - 名称优先取同 Actor 上 `UMiniInteractableComponent::GetDisplayName()`，未挂载时回退至 `UMiniWorldDirectorSubsystem` 配置中的 `DisplayName`；
     - 在场状态与状态短标签读取同 Actor 上 `UMiniNpcScheduleComponent::GetCurrentResolvedState()` 的 `bIsPresent` 与 `StatusLabel`；
     - 显隐条件：`bIsPresent && Flow->GetCurrentState() == EMiniFlowState::FreePlay && !(bHideDuringDialogue && Interaction->IsDialogueActive()) && DistToPlayer <= MaxVisibleDistance`。

### 5.2 主流程 HUD、任务提示与 UMG 黑屏遮罩（`UMiniFlowWidget`）

1. **控件绑定清单**：
   - **必选（`BindWidget`，100% 保持原签名）**：`ClockText`、`PromptText`、`EndingPanel`、`EndingTitleText`、`EndingDescriptionText`、`EndingCountText`、`RestartButton`、`DialogueWidget`。
   - **可选（`BindWidgetOptional`）**：
     - 常驻时间 HUD：`HudPanel`、`DayText`、`TimeText`、`PeriodText`、`WeatherText`；
     - 常驻待办与 Toast：`QuestTrackerPanel`、`QuestTrackerText`、`QuestToastPanel`、`QuestToastText`；
     - 交互提示容器：`PromptContainer`；
     - UMG 黑屏遮罩：`FadeOverlay`；
     - 结局按键提示：`EndingHintText`。
2. **UMG 黑屏转场驱动**：
   - `bool HandleTransitionPhase(const FMiniTransitionPhaseEvent& Event);`
     - 若 `FadeOverlay == nullptr`，返回 `false`（控制器自动回退到 `PlayerCameraManager`）；
     - 若存在 `FadeOverlay`，按 `Event.Phase` 控制目标透明度与插值状态，在 `NativeTick` 中仅于 `bIsFading == true` 时更新 `FadeOverlay->SetRenderOpacity(Alpha)`：
       - `FadeOut`：`0.0 → 1.0`，`ESlateVisibility::Visible`（阻挡鼠标误触）；
       - `BlackHold`：固定 `1.0`，`ESlateVisibility::Visible`；
       - `FadeIn`：`1.0 → 0.0`，`ESlateVisibility::HitTestInvisible`；
       - `Finished`：置 `0.0` 并设为 `Collapsed`，停止 Tick 插值。
3. **常驻待办与 Toast 展示**：
   - `void SetHudQuestView(const FMiniHudQuestView& View);`：无活跃待办（`ActiveQuests.IsEmpty()`）时将 `QuestTrackerPanel` 设为 `Collapsed`；有待办时按 `"· [关键] {Name}"` / `"· {Name}"` 格式化至 `QuestTrackerText` 并设为 `HitTestInvisible`，触发 `BP_OnHudQuestUpdated(View)`。
   - `void ShowQuestToast(const FMiniHudQuestToast& Toast, float DurationSeconds = 2.5f);` 与 `void HideQuestToast();`：更新 `QuestToastText` 并显示 `QuestToastPanel`，使用世界定时器在 `DurationSeconds` 后自动隐藏；触发 `BP_OnQuestToastShown` / `BP_OnQuestToastHidden`。
4. **蓝图扩展钩子**：
   - `BP_OnHudTimeUpdated(const FMiniHudTimeView& View)`
   - `BP_OnHudQuestUpdated(const FMiniHudQuestView& View)`
   - `BP_OnQuestToastShown(const FMiniHudQuestToast& Toast)` / `BP_OnQuestToastHidden()`
   - `BP_OnPromptVisibilityChanged(bool bHasPrompt)`
   - `BP_OnEndingPresented(const FMiniEndingResult& Result)` / `BP_OnEndingHidden()`

### 5.3 轻量对话框与选项控件（`UMiniDialogueWidget` & `UMiniDialogueOptionWidget`）

1. **`UMiniDialogueOptionWidget`**：
   - 新增结构化初始化：`void SetupOption(const FMiniDialogueResolvedOption& Option);`（保留旧版 `SetupOption(int32, const FText&)` 兼容）；
   - 新增 `BindWidgetOptional`：
     - `ShortcutText`（`UTextBlock*`）：`Option.OptionIndex` 在 `0..3` 时显示 `1`~`4`，否则 `Collapsed`；
     - `CostBadgeContainer`（`UWidget*`）与 `CostBadgeText`（`UTextBlock*`）：当 `Option.CostHours > 0` 时显示独立徽标（如 `"耗时 2 小时"`），否则 `Collapsed`；
   - 在 `NativeConstruct` 中调用 `OptionButton->SetIsFocusable(false)`，防止鼠标点击后抢占键盘焦点；
   - 新增 `BP_OnOptionConfigured(const FMiniDialogueResolvedOption& Option)` 供蓝图按 `ActionType` 设置按钮语义色调（关闭 / 跳转 / 接取任务 / 耗时推进 / 休息 / 参加祭典）。
2. **`UMiniDialogueWidget`**：
   - 新增 `BindWidgetOptional`：`SpeakerPanel`（说话人为空时 `Collapsed`）、`ControlHintText`（按选项数量动态显示 `"点击选项或按 1-N 选择 · Esc 关闭"`）；
   - 区分初次打开与切页更新，提供 `BP_OnDialogueOpened(const FText& SpeakerName)`、`BP_OnDialogueUpdated()`、`BP_OnDialogueClosed()`。

### 5.4 玩家控制器适配（`AMiniFlowPlayerController`）

1. **挂载层级**：`FlowWidget->AddToPlayerScreen(10);`
2. **提示更新去重**：缓存 `LastPromptText`，仅当 `FindBestInteractable` 返回的提示文本变化时调用 `FlowWidget->SetInteractionPrompt(Prompt)`。
3. **任务变更监听与 Toast 调度**：
   - `BeginPlay` 订阅 `UMiniQuestSubsystem::OnQuestStateChanged`，并立即构建一次 `FMiniHudQuestView` 同步待办区；`EndPlay` 解绑；
   - 当任务状态变为 `Accepted` 且当前非转场/重开时：立即刷新待办区并弹出 `已接取：{任务名}` Toast；
   - 当任务状态变为 `Completed` 时：若正处于黑屏转场期间（`Flow->IsBusy()`），将完成 Toast 暂存至 `PendingCompletionToasts`，待 `HandleTransition` 收到 `EMiniTransitionPhase::Finished` 后再弹出，避免被全黑遮罩挡住；
   - 当发生 `Expired`、`Reset` 或 `DebugOverride` 批量刷新时：静默更新待办区，清除挂起 Toast；进入转场或结局页时立即调用 `FlowWidget->HideQuestToast()`。
4. **转场与时间格式化**：
   - `HandleTransition` 优先调用 `FlowWidget->HandleTransitionPhase(Event)`，仅返回 `false` 时回退 `PlayerCameraManager->StartCameraFade` 与 `SetClockVisible`；
   - `HandleWorldRefreshed` 组装 `FMiniHudTimeView`（小时补零 `%02d:00`、映射时段与天气文案）并下发 `FlowWidget->SetHudTimeView(TimeView)`。

---

## 六、界面视觉风格与排版设计规范（基准分辨率 `1920 × 1080`）

### 6.1 色彩体系与字号规范

贴合《四日灯火祭》温暖木质灯火小镇氛围，兼顾清晨晴天、雨天阴暗、夜晚、祭典夜 4 种光照背景下的高对比可读性：

| 用途 | 建议色值（Hex） | 透明度 | 说明 |
| :--- | :--- | :--- | :--- |
| **主底板（HUD / 对话框 / 结局卡）** | `#1C1612`（深暖棕黑） | `82% ~ 88%` | 暖调深底，亮天与黑夜下文字都清晰 |
| **边框 / 分隔线** | `#C89B54`（柔和古铜金） | `45% ~ 70%` | 细描边 `1.5px`，营造灯火质感 |
| **主正文文字** | `#F7EFE2`（暖羊皮纸白） | `100%` | 柔和不刺眼 |
| **次级 / 辅助提示文字** | `#BFA98E`（暖灰米） | `85%` | 时段、操作提示、NPC 状态 |
| **主题强调 / 关键筹备 / 接取任务** | `#F2B950`（灯火琥珀金） | `100%` | 说话人名、`[关键]` 标签、选中描边 |
| **耗时推进警示（执行 / 休息）** | `#E87A3E`（暖橘橙） | `100%` | 耗时徽标（如 `耗时 2 小时`） |
| **祭典夜 / 结局触发** | `#F06449`（祭典朱红金） | `100%` | 祭典夜天气与“参加灯火祭”选项 |
| **雨天天气点缀** | `#7FAEDB`（雨幕蓝） | `100%` | 下雨时段天气文字/图标 |
| **NPC 铭牌区分色** | 老铁 `#E68A3E`（锻炉橙）<br>小铃 `#F2C14E`（花摊暖黄）<br>阿墨 `#72B5D8`（月夜青蓝） | `100%` | 铭牌顶部色条与名字微光区分 |

**字号层级**：结局主标题 `40pt` · 说话人 / HUD 主时间 `22pt` · 对白正文 / 选项 `18pt` · 交互提示 / 待办 `16pt` · NPC 铭牌名 `15pt` · 辅助快捷键 / NPC 状态 `13pt`（建议所有浮动文字加 `1px` 黑色微阴影增强抗背景干扰能力）。

### 6.2 整屏空间布局总览（中央 60% 视野保持无遮挡）

```text
┌─────────────────────────────────────────────────────────────────────────┐
│ ┌─────────────────────────┐          ┌────────────────────────┐         │
│ │ 第 1 天 · 清晨          │          │  已接取：帮老铁修路灯  │ (Toast) │
│ │ 06:00            ☀ 晴   │          └────────────────────────┘         │
│ └─────────────────────────┘                                             │
│ ┌─────────────────────────┐                                             │
│ │ 当前待办                │              ┌──────────┐                   │
│ │ · [关键] 帮老铁修路灯   │              │ ━━━老铁━━━│ (NPC 头顶铭牌)   │
│ └─────────────────────────┘              │   打铁   │                   │
│                                          └──────────┘                   │
│                                                                         │
│                            （3D 小镇主视野）                             │
│                                                                         │
│                                                                         │
│                        ┌──────────────────────┐                         │
│                        │  [E] 与老铁交谈      │  (交互提示胶囊)          │
│                        └──────────────────────┘                         │
│           ┌────────────────────────────────────────────────┐            │
│           │ ┌────────┐                                     │            │
│           │ │  老铁  │                                     │            │
│           │ └────────┴───────────────────────────────────┐ │            │
│           │ │ 门口那盏路灯昨夜坏了，你要是有空帮我修一下？│ │ (对话框)   │
│           │ │ ┌────────────────────────────────────────┐ │ │            │
│           │ │ │ [1] 接取：帮老铁修路灯                 │ │ │            │
│           │ │ └────────────────────────────────────────┘ │ │            │
│           │ │ ┌────────────────────────────────────────┐ │ │            │
│           │ │ │ [2] 离开                               │ │ │            │
│           │ │ └────────────────────────────────────────┘ │ │            │
│           │ │                 [1-2] 选择 · [Esc] 关闭    │ │            │
│           │ └────────────────────────────────────────────┘ │            │
│           └────────────────────────────────────────────────┘            │
└─────────────────────────────────────────────────────────────────────────┘
```

### 6.3 各 WBP 控件层级树与排版参数

#### (1) `WBP_MiniFlow`（基类 `UMiniFlowWidget`，`AddToPlayerScreen(10)`）
根节点为 `CanvasPanel`，按 **Z-Order 从低到高** 分为 5 层：

- **Layer 0（ZOrder = 0）· 常驻 HUD 与任务提示**
  - `HudPanel`（`VerticalBox`，锚点左上，边距 `Left 32, Top 28`，宽 `Auto` / 最小 `260px`）
    - 时钟卡片（`Border`，圆角 `8px`，内边距 `16, 12`）：
      - 上行：`DayText`（`第 1 天`）+ `PeriodText`（`清晨`）
      - 下行：`TimeText`（`06:00`）+ `WeatherText`（右对齐，按天气着色）
      - *保留 `ClockText`（可置于隐藏/折叠槽位或作为兼容单行文本），确保既有绑定与测试 100% 通过*
    - `QuestTrackerPanel`（`Border`，距时钟卡 `Spacing 10px`，内边距 `14, 10`，无待办时自动 `Collapsed`）：
      - 顶部极细琥珀金标题 `当前待办`（`13pt`）
      - `QuestTrackerText`（`15pt`，自动换行，展示当前已接取条目）
  - `QuestToastPanel`（`Border`，锚点顶部居中 `Anchor (0.5, 0)`，`PosY = 32`，内边距 `22, 10`，圆角 `18px`，默认 `Collapsed`）
    - `QuestToastText`（`16pt`，暖琥珀金强调）
- **Layer 1（ZOrder = 10）· 交互提示胶囊**
  - `PromptContainer`（`Border`，锚点底部居中 `Anchor (0.5, 1.0)`，`Alignment (0.5, 1.0)`，`PosY = -120`，圆角 `20px`，内边距 `24, 10`，无目标时自动 `Collapsed`）
    - `PromptText`（`16pt`，暖白居中）
- **Layer 2（ZOrder = 20）· 轻量对话框**
  - `DialogueWidget`（`WBP_MiniDialogue`，锚点底部居中 `Anchor (0.5, 1.0)`，`Alignment (0.5, 1.0)`，`PosY = -44`，宽 `920px`，高 `Auto`）
- **Layer 3（ZOrder = 30）· UMG 黑屏转场遮罩**
  - `FadeOverlay`（`Image`，全屏拉伸 `Anchor (0, 0) ~ (1, 1)`，纯黑 `#000000`，默认 `Collapsed` / `Opacity = 0`）
- **Layer 4（ZOrder = 40）· 结局结算页**
  - `EndingPanel`（`Overlay` / `Border`，全屏居中容器，位于 `FadeOverlay` 之上，默认 `Collapsed`）
    - 中央卡片（宽 `680px`，内边距 `48, 40`，深暖棕底 + 古铜金细框）：
      - 顶部装饰小标（`四日灯火祭 · 终章`）
      - `EndingTitleText`（`40pt`，居中，按 3 档结局着色：微光灰蓝 / 温馨暖黄 / 璀璨金红）
      - `EndingCountText`（`16pt`，徽章胶囊样式：`关键筹备  3 / 3`）
      - `EndingDescriptionText`（`18pt`，行距 `1.5`，居中自动换行）
      - `RestartButton`（宽 `220px × 48px`，暖金描边按钮，文字 `重新开始`）
      - `EndingHintText`（`13pt`，底部次级文字：`按 Enter 或点击按钮重新开始`）

#### (2) `WBP_MiniDialogue`（基类 `UMiniDialogueWidget`）
- 整体宽 `920px`，垂直结构（`VerticalBox`）：
  - `SpeakerPanel`（`Border`，左对齐凸出铭牌，内边距 `20, 6`，底色微深 + 左侧 `4px` 琥珀金竖条）：
    - `SpeakerNameText`（`20pt`，粗体琥珀金）
  - 正文与选项主框（`Border`，内边距 `28, 22`，圆角 `8px`）：
    - `BodyText`（`18pt`，暖白，自动换行，最小高度 `72px`，行距 `1.4`）
    - 细分隔线（`1px`，古铜金 `30%` 透明）
    - `OptionsBox`（`VerticalBox`，子项间距 `8px`）
    - `ControlHintText`（`13pt`，右对齐，暖灰米：`点击选项或按 1-N 选择 · Esc 关闭`）

#### (3) `WBP_MiniDialogueOption`（基类 `UMiniDialogueOptionWidget`）
- `OptionButton`（高 `44px`，`IsFocusable = false`，默认深棕半透、Hover 暖金底微亮 + 边框高亮）：
  - 内部 `HorizontalBox`（内边距 `14, 8`）：
    - 左侧：`ShortcutText`（宽 `26px` 圆角小方框，显示 `1`~`4`，`14pt`）
    - 中间（Fill）：`OptionLabelText`（`17pt`，左对齐；接取任务可着色琥珀金，祭典着色朱红金）
    - 右侧：`CostBadgeContainer`（圆角胶囊底，暖橘橙底/字，`CostHours > 0` 时显示）→ `CostBadgeText`（`14pt`，如 `耗时 2 小时`）

#### (4) `WBP_MiniNpcNameplate`（新增，基类 `UMiniNpcNameplateWidget`）
- 紧凑居中胶囊（`Border`，内边距 `12, 5`，圆角 `6px`，深棕 `75%` 半透明，挂载在 NPC 头顶上方约 `Z + 110cm`）：
  - `VerticalBox`（居中对齐）：
    - 顶部角色色条（`Image`，高 `3px`，由 `BP_OnNameplateUpdated` 绑定 `AccentColor`）
    - `NameText`（`15pt`，粗体暖白）
    - `StatusText`（`12pt`，暖灰米，如 `打铁` / `摆摊` / `避雨`；为空时自动 `Collapsed`）

### 6.4 UMG 绑定控件汇总表

| 蓝图资产 | C++ 基类 | 必选绑定（`BindWidget`） | 可选增强绑定（`BindWidgetOptional`） |
| :--- | :--- | :--- | :--- |
| `WBP_MiniFlow` | `UMiniFlowWidget` | `ClockText`、`PromptText`、`EndingPanel`、`EndingTitleText`、`EndingDescriptionText`、`EndingCountText`、`RestartButton`、`DialogueWidget` | `HudPanel`、`DayText`、`TimeText`、`PeriodText`、`WeatherText`、`QuestTrackerPanel`、`QuestTrackerText`、`QuestToastPanel`、`QuestToastText`、`PromptContainer`、`FadeOverlay`、`EndingHintText` |
| `WBP_MiniDialogue` | `UMiniDialogueWidget` | `SpeakerNameText`、`BodyText`、`OptionsBox` | `SpeakerPanel`、`ControlHintText` |
| `WBP_MiniDialogueOption` | `UMiniDialogueOptionWidget` | `OptionButton`、`OptionLabelText` | `ShortcutText`、`CostBadgeContainer`、`CostBadgeText` |
| `WBP_MiniNpcNameplate` | `UMiniNpcNameplateWidget` | `NameText` | `StatusText` |

---

## 七、验证与验收计划

### 7.1 编译与自动化测试

1. **编译验证**：构建 `MiniEditor Win64 Development`，确认 `Mini` 与 `MiniEditor` 模块零错误编译通过。
2. **回归测试**：运行既有自动化测试并全部通过：
   - `Mini.GameFlow.DemoMapPIE`（验证 `WBP_MiniFlow` 绑定完整性、公告牌/床交互、结局页与重开闭环）
   - `Mini.GameFlow.*`、`Mini.Interaction.*`、`Mini.World.*`
3. **新增 UI 表现层自动化测试**（`Source/Mini/Private/Tests/MiniUiPresentationTest.cpp`）：
   - 验证 `FMiniHudTimeView` 时间补零（如 `06:00`）、时段与天气文案映射；
   - 验证 `FMiniHudQuestView` 待办排序（关键筹备优先）与 `QuestTrackerPanel` 无待办隐藏逻辑；
   - 验证 `QuestToastPanel` 在接取时立即弹出、在全黑期间完成时延后至 `Finished` 弹出；
   - 验证 `UMiniFlowWidget` 的 `PromptContainer` 空文本自动隐藏 / 非空显示逻辑；
   - 验证 `UMiniFlowWidget` 的 `FadeOverlay` 在 `FadeOut → BlackHold → FadeIn → Finished` 阶段下的透明度与可见性状态；
   - 验证 `UMiniDialogueOptionWidget` 接收 `FMiniDialogueResolvedOption` 后快捷键 `1–4` 与耗时徽标的正确显隐；
   - 验证 `UMiniNpcNameplateComponent` 随 NPC `bIsPresent` 变化、进入对话与进入转场/结局时的自动显隐。

### 7.2 编辑器 PIE 手动验收清单

1. **常驻 HUD 与任务提示**：PIE 进入 `DemoMap`，确认左上角显示 `第 1 天 · 清晨 · 06:00 · 晴`；在 NPC 处接取任务后确认待办区出现对应条目并弹出 `已接取` Toast；执行耗时任务待黑屏淡入完成后弹出 `已完成` Toast 并更新待办区。
2. **NPC 头顶铭牌**：确认在场 NPC 头顶显示名字、当前状态短标签与角色区分色条，缺席 NPC、进入对话、转场中与超出 `1200cm` 距离时自动隐藏。
3. **交互提示**：走近与远离公告牌/床/任务物件，确认提示胶囊（底框+文字）在远离时完全消失、无残留空框。
4. **轻量对话框**：打开对话后确认按钮显示 `[1]`~`[4]` 序号与耗时徽标，鼠标点击或悬停后再按 `Esc` 或 `1–4` 依然响应正常。
5. **黑屏遮罩与一键重开**：触发耗时操作或结局，确认 UMG `FadeOverlay` 压住 HUD、提示与 NPC 头顶铭牌且结局页清晰浮现于黑屏之上；点击“重新开始”或按 `Enter` 后所有 UI 干净复位至 Day 1 清晨 `06:00`。
