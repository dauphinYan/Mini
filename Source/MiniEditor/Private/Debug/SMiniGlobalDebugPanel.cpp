#include "Debug/SMiniGlobalDebugPanel.h"

#include "Data/MiniGameplayTags.h"
#include "Data/Time/MiniDailyScheduleConfig.h"
#include "Debug/MiniDebugSessionController.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "MiniGlobalDebugPanel"

namespace
{
	const FLinearColor Connected(0.25f, 0.78f, 0.42f);
	const FLinearColor Amber(0.95f, 0.72f, 0.22f);
	const FLinearColor ActionError(0.90f, 0.30f, 0.30f);
	const FLinearColor Ending(0.40f, 0.65f, 0.95f);

	TSharedRef<SBorder> MakeCard(const TSharedRef<SWidget>& Content)
	{
		return SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.Padding(10.0f)
			[Content];
	}

	TSharedRef<STextBlock> MakeHeading(const FText& Label)
	{
		return SNew(STextBlock)
			.Font(FAppStyle::GetFontStyle("DetailsView.CategoryFontStyle"))
			.Text(Label);
	}

	TSharedRef<SButton> MakeChoice(const FText& Label, TFunction<bool()> IsSelected, FOnClicked OnClick)
	{
		return SNew(SButton)
			.HAlign(HAlign_Center)
			.ButtonColorAndOpacity_Lambda([IsSelected = MoveTemp(IsSelected)]
			{
				return IsSelected() ? FSlateColor(FLinearColor(0.18f, 0.45f, 0.78f)) : FSlateColor(FLinearColor::White);
			})
			.Text(Label)
			.OnClicked(MoveTemp(OnClick));
	}

	FText PeriodText(const FGameplayTag& Tag)
	{
		using namespace MiniGameplayTags;
		if (Tag == Time_Period_Morning) { return LOCTEXT("Morning", "清晨"); }
		if (Tag == Time_Period_Afternoon) { return LOCTEXT("Afternoon", "午后"); }
		if (Tag == Time_Period_Night) { return LOCTEXT("Night", "夜晚"); }
		return Tag.IsValid() ? FText::FromName(Tag.GetTagName()) : LOCTEXT("Unavailable", "—");
	}

	FText WeatherText(const FGameplayTag& Tag)
	{
		using namespace MiniGameplayTags;
		if (Tag == Time_Weather_Sunny) { return LOCTEXT("Sunny", "晴"); }
		if (Tag == Time_Weather_Rainy) { return LOCTEXT("Rainy", "雨"); }
		if (Tag == Time_Weather_Cloudy) { return LOCTEXT("Cloudy", "阴"); }
		if (Tag == Time_Weather_FestivalNight) { return LOCTEXT("FestivalNight", "祭典夜"); }
		return Tag.IsValid() ? FText::FromName(Tag.GetTagName()) : LOCTEXT("Unavailable", "—");
	}

	FText FlowText(EMiniFlowState State)
	{
		switch (State)
		{
		case EMiniFlowState::FreePlay: return LOCTEXT("FreePlay", "自由活动");
		case EMiniFlowState::FadingOut: return LOCTEXT("FadingOut", "淡出");
		case EMiniFlowState::BlackHoldSettling: return LOCTEXT("BlackHold", "全黑结算");
		case EMiniFlowState::FadingIn: return LOCTEXT("FadingIn", "淡入");
		case EMiniFlowState::EndingScreen: return LOCTEXT("EndingScreen", "结局结算页");
		default: return FText::GetEmpty();
		}
	}

	FText TimeText(int32 Day, int32 Hour, const FGameplayTag& Period)
	{
		return FText::Format(LOCTEXT("Time", "Day {0}  {1}  {2}"),
			FText::AsNumber(Day), FText::FromString(FString::Printf(TEXT("%02d:00"), Hour)), PeriodText(Period));
	}
}

void SMiniGlobalDebugPanel::Construct(const FArguments& InArgs)
{
	Controller = MakeShared<FMiniDebugSessionController>();

	ChildSlot
	[
		SNew(SBox)
		.MinDesiredWidth(380.0f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot().Padding(10.0f, 10.0f, 10.0f, 4.0f)
			[BuildRuntimeStatusSection()]
			+ SScrollBox::Slot().Padding(10.0f, 4.0f)
			[BuildTimeControlSection()]
			+ SScrollBox::Slot().Padding(10.0f, 4.0f)
			[BuildQuestControlSection()]
			+ SScrollBox::Slot().Padding(10.0f, 4.0f, 10.0f, 10.0f)
			[BuildFlowActionsSection()]
		]
	];

	Controller->OnStateUpdated.AddSP(this, &SMiniGlobalDebugPanel::RebuildDynamicSections);
	Controller->InitializeForEditor();
}

SMiniGlobalDebugPanel::~SMiniGlobalDebugPanel()
{
	Controller->OnStateUpdated.RemoveAll(this);
	Controller->Shutdown();
}

TSharedRef<SWidget> SMiniGlobalDebugPanel::BuildRuntimeStatusSection()
{
	return MakeCard(SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f)
			[MakeHeading(LOCTEXT("Runtime", "运行时状态"))]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(STextBlock)
				.Text_Lambda([this]
				{
					const FMiniDebugRuntimeState& Runtime = Controller->GetRuntimeState();
					if (!Runtime.bIsConnected) { return LOCTEXT("Waiting", "○ 等待 PIE 启动"); }
					if (Runtime.FlowState == EMiniFlowState::FreePlay) { return LOCTEXT("Connected", "● PIE 已连接"); }
					if (Runtime.FlowState == EMiniFlowState::EndingScreen) { return LOCTEXT("EndingBadge", "● 结局结算中"); }
					return LOCTEXT("Transition", "● 转场中");
				})
				.ColorAndOpacity_Lambda([this]() -> FSlateColor
				{
					const FMiniDebugRuntimeState& Runtime = Controller->GetRuntimeState();
					if (!Runtime.bIsConnected) { return FSlateColor::UseSubduedForeground(); }
					if (Runtime.FlowState == EMiniFlowState::FreePlay) { return Connected; }
					if (Runtime.FlowState == EMiniFlowState::EndingScreen) { return Ending; }
					return Amber;
				})
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f, 0.0f, 4.0f)
		[
			SNew(SUniformGridPanel)
			.SlotPadding(FMargin(0.0f, 2.0f, 8.0f, 2.0f))
			.Visibility_Lambda([this] { return Controller->GetRuntimeState().bIsConnected ? EVisibility::Visible : EVisibility::Collapsed; })
			+ SUniformGridPanel::Slot(0, 0)
			[
				SNew(STextBlock).Text_Lambda([this]
				{
					const FMiniTimeSnapshot& Time = Controller->GetRuntimeState().CurrentTime;
					return TimeText(Time.Day, Time.Hour, Time.PeriodTag);
				})
			]
			+ SUniformGridPanel::Slot(1, 0)
			[
				SNew(STextBlock).Text_Lambda([this]
				{
					return FText::Format(LOCTEXT("CurrentWeather", "天气  {0}"),
						WeatherText(Controller->GetRuntimeState().CurrentTime.WeatherTag));
				})
			]
			+ SUniformGridPanel::Slot(0, 1)
			[
				SNew(STextBlock).Text_Lambda([this] { return FlowText(Controller->GetRuntimeState().FlowState); })
			]
			+ SUniformGridPanel::Slot(1, 1)
			[
				SNew(STextBlock).Text_Lambda([this]
				{
					const FMiniDebugRuntimeState& State = Controller->GetRuntimeState();
					return FText::Format(LOCTEXT("KeyProgress", "关键筹备  {0}/{1}"), State.CompletedKeyQuestCount, State.TotalKeyQuestCount);
				})
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock)
			.AutoWrapText(true)
			.Visibility_Lambda([this] { return Controller->GetRuntimeState().bIsConnected ? EVisibility::Visible : EVisibility::Collapsed; })
			.Text_Lambda([this]
			{
				const FGameplayTagContainer& Tags = Controller->GetRuntimeState().ActiveCausalTags;
				return Tags.IsEmpty() ? LOCTEXT("NoCausalTags", "当前无生效因果")
					: FText::Format(LOCTEXT("CausalTags", "生效因果  {0}"), FText::FromString(Tags.ToStringSimple()));
			})
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 0.0f)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.Visibility_Lambda([this] { return Controller->GetDraftState().bHasPendingChanges ? EVisibility::Visible : EVisibility::Collapsed; })
			.Padding(5.0f)
			[
				SNew(STextBlock)
				.ColorAndOpacity(Amber)
				.AutoWrapText(true)
				.Text(LOCTEXT("Pending", "草稿有未应用的更改。点击「一键刷新世界表现」提交。"))
			]
		]);
}

TSharedRef<SWidget> SMiniGlobalDebugPanel::BuildTimeControlSection()
{
	return MakeCard(SNew(SVerticalBox)
		.ToolTipText_Lambda([this]
		{
			FText Reason;
			Controller->CanApplyAndRefresh(&Reason);
			return Reason;
		})
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock)
			.Font(FAppStyle::GetFontStyle("DetailsView.CategoryFontStyle"))
			.Text_Lambda([this]
			{
				const FMiniDebugDraftState& Draft = Controller->GetDraftState();
				const FMiniTimeSnapshot& Live = Controller->GetRuntimeState().CurrentTime;
				return Draft.Day != Live.Day || Draft.Hour != Live.Hour
					? LOCTEXT("TimeSectionChanged", "日期与时段设置 *") : LOCTEXT("TimeSection", "日期与时段设置");
			})
			.ColorAndOpacity_Lambda([this]() -> FSlateColor
			{
				const FMiniDebugDraftState& Draft = Controller->GetDraftState();
				const FMiniTimeSnapshot& Live = Controller->GetRuntimeState().CurrentTime;
				return Draft.Day != Live.Day || Draft.Hour != Live.Hour ? FSlateColor(Amber) : FSlateColor::UseForeground();
			})
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 0.0f)
		[
			SAssignNew(DayButtonBox, SHorizontalBox)
			.IsEnabled_Lambda([this] { return Controller->CanApplyAndRefresh(); })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 4.0f)
		[
			SAssignNew(PeriodButtonBox, SHorizontalBox)
			.IsEnabled_Lambda([this] { return Controller->CanApplyAndRefresh(); })
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f, 0.0f, 5.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 8.0f, 0.0f)
			[SNew(STextBlock).Text(LOCTEXT("Hour", "小时"))]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SSpinBox<int32>)
				.MinDesiredWidth(80.0f)
				.MinValue_Lambda([this]() -> TOptional<int32>
				{
					const UMiniDailyScheduleConfig* Config = Controller->GetScheduleConfig();
					return Config ? Config->PeriodDefinitions[0].StartHour : 0;
				})
				.MaxValue(23)
				.Value_Lambda([this] { return Controller->GetDraftState().Hour; })
				.IsEnabled_Lambda([this] { return Controller->CanApplyAndRefresh(); })
				.OnValueChanged_Lambda([this](int32 Hour) { Controller->SetDraftHour(Hour); })
				.OnValueCommitted_Lambda([this](int32 Hour, ETextCommit::Type) { Controller->SetDraftHour(Hour); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.Padding(5.0f)
			.ToolTipText(LOCTEXT("DerivedTooltip", "天气由草稿日期和时段从日程配置派生。"))
			[
				SNew(STextBlock).Text_Lambda([this]
				{
					return FText::Format(LOCTEXT("PreviewWeather", "天气预览（只读）  {0}"),
						WeatherText(Controller->GetDraftState().PreviewWeatherTag));
				})
			]
		]);
}

TSharedRef<SWidget> SMiniGlobalDebugPanel::BuildQuestControlSection()
{
	return MakeCard(SNew(SVerticalBox)
		.ToolTipText_Lambda([this]
		{
			FText Reason;
			Controller->CanApplyAndRefresh(&Reason);
			return Reason;
		})
		+ SVerticalBox::Slot().AutoHeight()
		[MakeHeading(LOCTEXT("QuestSection", "任务状态开关"))]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 3.0f)
		[
			SAssignNew(QuestPresetsBox, SHorizontalBox)
			.IsEnabled_Lambda([this] { return Controller->CanApplyAndRefresh(); })
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SAssignNew(QuestListBox, SVerticalBox)
			.IsEnabled_Lambda([this] { return Controller->CanApplyAndRefresh(); })
		]);
}

TSharedRef<SWidget> SMiniGlobalDebugPanel::BuildFlowActionsSection()
{
	return MakeCard(SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[MakeHeading(LOCTEXT("Actions", "流程快捷控制"))]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f, 0.0f, 4.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.7f).Padding(0.0f, 0.0f, 4.0f, 0.0f)
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "PrimaryButton")
				.ButtonColorAndOpacity_Lambda([this]
				{
					return Controller->GetDraftState().bHasPendingChanges ? FSlateColor(Amber) : FSlateColor(FLinearColor::White);
				})
				.HAlign(HAlign_Center)
				.Text(LOCTEXT("Apply", "一键刷新世界表现"))
				.IsEnabled_Lambda([this] { return Controller->CanApplyAndRefresh(); })
				.ToolTipText_Lambda([this]
				{
					FText Reason;
					return Controller->CanApplyAndRefresh(&Reason) ? LOCTEXT("ApplyTooltip", "应用草稿并统一刷新场景和 HUD。") : Reason;
				})
				.OnClicked_Lambda([this] { Controller->ApplyDraftAndRefreshWorld(); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().FillWidth(0.3f)
			[
				SNew(SButton)
				.HAlign(HAlign_Center)
				.Text(LOCTEXT("Sync", "同步运行时"))
				.IsEnabled_Lambda([this] { return Controller->CanApplyAndRefresh() && Controller->GetDraftState().bHasPendingChanges; })
				.ToolTipText_Lambda([this]
				{
					FText Reason;
					return Controller->CanApplyAndRefresh(&Reason) ? LOCTEXT("SyncTooltip", "用当前运行时状态替换草稿。") : Reason;
				})
				.OnClicked_Lambda([this] { Controller->SyncDraftFromRuntime(); return FReply::Handled(); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SUniformGridPanel)
			.SlotPadding(FMargin(2.0f, 0.0f))
			+ SUniformGridPanel::Slot(0, 0)
			[
				SNew(SButton)
				.HAlign(HAlign_Center)
				.Text(LOCTEXT("TriggerEnding", "直接触发结局结算"))
				.IsEnabled_Lambda([this] { return Controller->CanTriggerEnding(); })
				.ToolTipText_Lambda([this]
				{
					FText Reason;
					if (!Controller->CanTriggerEnding(&Reason)) { return Reason; }
					return Controller->GetDraftState().bHasPendingChanges
						? LOCTEXT("EndingDirtyTooltip", "仍有草稿待应用，本次按运行时任务状态结算。")
						: LOCTEXT("EndingTooltip", "按运行时关键筹备完成数即时结算。");
				})
				.OnClicked_Lambda([this] { Controller->TriggerEndingDebug(); return FReply::Handled(); })
			]
			+ SUniformGridPanel::Slot(1, 0)
			[
				SNew(SButton)
				.HAlign(HAlign_Center)
				.Text(LOCTEXT("Reset", "一键全局重置"))
				.ButtonColorAndOpacity_Lambda([this]
				{
					return Controller->GetRuntimeState().FlowState == EMiniFlowState::EndingScreen
						? FSlateColor(Ending) : FSlateColor(FLinearColor::White);
				})
				.IsEnabled_Lambda([this] { return Controller->CanResetGame(); })
				.ToolTipText_Lambda([this]
				{
					FText Reason;
					return Controller->CanResetGame(&Reason) ? LOCTEXT("ResetTooltip", "即时重开，恢复初始日程、任务和玩家出生位置。") : Reason;
				})
				.OnClicked_Lambda([this] { Controller->ResetGameDebug(); return FReply::Handled(); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 7.0f, 0.0f, 0.0f)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.Padding(5.0f)
			[
				SNew(STextBlock)
				.AutoWrapText(true)
				.Text_Lambda([this]
				{
					const FMiniDebugActionResult& Result = Controller->GetLastActionResult();
					if (!Result.Message.IsEmpty()) { return Result.Message; }
					FText Reason;
					return Controller->CanApplyAndRefresh(&Reason) ? LOCTEXT("Ready", "可以编辑草稿。") : Reason;
				})
				.ColorAndOpacity_Lambda([this]() -> FSlateColor
				{
					const FMiniDebugActionResult& Result = Controller->GetLastActionResult();
					if (Result.Message.IsEmpty()) { return FSlateColor::UseSubduedForeground(); }
					return Result.bSuccess ? Connected : ActionError;
				})
			]
		]);
}

void SMiniGlobalDebugPanel::RebuildDynamicSections()
{
	const UWorld* World = Controller->GetBoundWorld();
	if (World == DisplayedWorld)
	{
		return;
	}

	DisplayedWorld = World;
	DayButtonBox->ClearChildren();
	PeriodButtonBox->ClearChildren();
	QuestPresetsBox->ClearChildren();
	QuestListBox->ClearChildren();
	if (!World)
	{
		return;
	}

	if (const UMiniDailyScheduleConfig* Config = Controller->GetScheduleConfig())
	{
		for (int64 Day = Config->MinDay; Day <= Config->MaxDay; ++Day)
		{
			DayButtonBox->AddSlot().FillWidth(1.0f).Padding(2.0f, 0.0f)
			[
				MakeChoice(FText::Format(LOCTEXT("Day", "Day {0}"), Day),
					[this, Day] { return Controller->GetDraftState().Day == Day; },
					FOnClicked::CreateLambda([this, Day] { Controller->SetDraftDay(static_cast<int32>(Day)); return FReply::Handled(); }))
			];
		}
		for (const FMiniTimePeriodConfig& Period : Config->PeriodDefinitions)
		{
			const FGameplayTag PeriodTag = Period.PeriodTag;
			PeriodButtonBox->AddSlot().FillWidth(1.0f).Padding(2.0f, 0.0f)
			[
				MakeChoice(PeriodText(PeriodTag), [this, PeriodTag] { return Controller->GetDraftState().PeriodTag == PeriodTag; },
					FOnClicked::CreateLambda([this, PeriodTag] { Controller->SetDraftPeriod(PeriodTag); return FReply::Handled(); }))
			];
		}
	}

	QuestPresetsBox->AddSlot().FillWidth(1.0f).Padding(2.0f, 0.0f)
	[
		SNew(SButton).HAlign(HAlign_Center).Text(LOCTEXT("ClearQuests", "全未接取"))
		.OnClicked_Lambda([this]
		{
			Controller->SetAllDraftQuestsState(EMiniQuestState::NotAccepted);
			return FReply::Handled();
		})
	];
	const int32 Total = Controller->GetRuntimeState().TotalKeyQuestCount;
	TArray<int32> PresetCounts;
	if (Total > 0)
	{
		PresetCounts.Add(0);
		PresetCounts.AddUnique(FMath::Min(2, Total));
		PresetCounts.AddUnique(Total);
	}
	for (int32 Count : PresetCounts)
	{
		QuestPresetsBox->AddSlot().FillWidth(1.0f).Padding(2.0f, 0.0f)
		[
			SNew(SButton).HAlign(HAlign_Center).Text(FText::Format(LOCTEXT("KeyPreset", "关键 {0}/{1}"), Count, Total))
			.OnClicked_Lambda([this, Count] { Controller->SetKeyDraftQuestsCompleted(Count); return FReply::Handled(); })
		];
	}

	const TArray<FMiniDebugQuestItem>& Quests = Controller->GetDraftState().Quests;
	const TPair<EMiniQuestState, FText> States[] = {
		{EMiniQuestState::NotAccepted, LOCTEXT("NotAccepted", "未接取")},
		{EMiniQuestState::Accepted, LOCTEXT("Accepted", "已接取")},
		{EMiniQuestState::Expired, LOCTEXT("Expired", "已过期")},
		{EMiniQuestState::Completed, LOCTEXT("Completed", "已完成")}
	};
	for (int32 Index = 0; Index < Quests.Num(); ++Index)
	{
		const FMiniDebugQuestItem& Quest = Quests[Index];
		const bool bKey = Quest.Category == EMiniQuestCategory::KeyPreparation;
		TSharedRef<SUniformGridPanel> Choices = SNew(SUniformGridPanel).SlotPadding(FMargin(2.0f, 0.0f));
		for (int32 Column = 0; Column < UE_ARRAY_COUNT(States); ++Column)
		{
			const EMiniQuestState State = States[Column].Key;
			Choices->AddSlot(Column, 0)
			[
				MakeChoice(States[Column].Value,
					[this, Index, State] { return Controller->GetDraftState().Quests[Index].DraftState == State; },
					FOnClicked::CreateLambda([this, Tag = Quest.QuestTag, State]
					{
						Controller->SetDraftQuestState(Tag, State);
						return FReply::Handled();
					}))
			];
		}
		QuestListBox->AddSlot().AutoHeight().Padding(0.0f, 3.0f)
		[
			MakeCard(SNew(SVerticalBox)
				.ToolTipText(Quest.GrantedCausalTag.IsValid() ? FText::FromName(Quest.GrantedCausalTag.GetTagName()) : FText::GetEmpty())
				+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 4.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 6.0f, 0.0f)
					[
						SNew(STextBlock)
						.ColorAndOpacity(bKey ? FLinearColor(0.95f, 0.75f, 0.30f) : FLinearColor(0.62f, 0.70f, 0.80f))
						.Text(bKey ? LOCTEXT("KeyQuest", "[关键]") : LOCTEXT("DailyQuest", "[日常]"))
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[SNew(STextBlock).Text(Quest.DisplayName.IsEmpty() ? FText::FromName(Quest.QuestTag.GetTagName()) : Quest.DisplayName)]
					+ SHorizontalBox::Slot().AutoWidth().Padding(4.0f, 0.0f, 0.0f, 0.0f)
					[
						SNew(STextBlock).Text(LOCTEXT("QuestChanged", "*")).ColorAndOpacity(Amber)
						.Visibility_Lambda([this, Index]
						{
							const FMiniDebugQuestItem& Item = Controller->GetDraftState().Quests[Index];
							return Item.RuntimeState != Item.DraftState ? EVisibility::Visible : EVisibility::Collapsed;
						})
					]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[Choices])
		];
	}
}

#undef LOCTEXT_NAMESPACE
