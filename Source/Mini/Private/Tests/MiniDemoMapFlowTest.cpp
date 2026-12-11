#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "UI/Dialogue/MiniDialogueWidget.h"
#include "Gameplay/MiniFlowPlayerController.h"
#include "Gameplay/MiniFlowPoint.h"
#include "UI/Flow/MiniFlowWidget.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Subsystem/Flow/MiniGameFlowSubsystem.h"
#include "Subsystem/Interaction/MiniInteractionSubsystem.h"
#include "Subsystem/Time/MiniTimeSubsystem.h"
#include "Subsystem/World/MiniWorldDirectorSubsystem.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace
{
	UWorld* FindDemoPIEWorld()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			UWorld* World = Context.World();
			if (Context.WorldType == EWorldType::PIE && World && World->GetMapName().EndsWith(TEXT("DemoMap")))
			{
				return World;
			}
		}
		return nullptr;
	}

	UButton* FindDialogueButton(UWorld* World, int32 Index)
	{
		TArray<UUserWidget*> FlowWidgets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, FlowWidgets, UMiniFlowWidget::StaticClass());
		if (FlowWidgets.Num() != 1)
		{
			return nullptr;
		}
		UMiniDialogueWidget* Dialogue = Cast<UMiniDialogueWidget>(FlowWidgets[0]->GetWidgetFromName(TEXT("DialogueWidget")));
		UPanelWidget* Options = Dialogue ? Cast<UPanelWidget>(Dialogue->GetWidgetFromName(TEXT("OptionsBox"))) : nullptr;
		UUserWidget* Row = Options ? Cast<UUserWidget>(Options->GetChildAt(Index)) : nullptr;
		return Row ? Cast<UButton>(Row->GetWidgetFromName(TEXT("OptionButton"))) : nullptr;
	}

	bool PlacePlayerAtPoint(AMiniFlowPlayerController& Controller, const TCHAR* PointLabel)
	{
		for (const AMiniFlowPoint* Point : TActorRange<AMiniFlowPoint>(Controller.GetWorld()))
		{
			if (Point->GetActorLabel() == PointLabel)
			{
				return Controller.GetPawn()->SetActorLocation(Point->GetActorLocation() + FVector(0.0, 0.0, 100.0));
			}
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMiniDemoMapFlowTest, "Mini.GameFlow.DemoMapPIE",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMiniDemoMapFlowTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(FPackageName::LongPackageNameToFilename(
		TEXT("/Game/Map/DemoMap"), FPackageName::GetMapPackageExtension())));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.0f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this]()
	{
		UWorld* World = FindDemoPIEWorld();
		if (!TestNotNull(TEXT("DemoMap PIE world"), World))
		{
			return true;
		}

		AMiniFlowPlayerController* Controller = Cast<AMiniFlowPlayerController>(World->GetFirstPlayerController());
		if (!TestNotNull(TEXT("Map creates flow controller"), Controller)
			|| !TestNotNull(TEXT("Player spawned"), Controller->GetPawn()))
		{
			return true;
		}

		TArray<UUserWidget*> Widgets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, Widgets, UMiniFlowWidget::StaticClass());
		TestEqual(TEXT("Controller adds one flow widget"), Widgets.Num(), 1);
		if (Widgets.Num() == 1)
		{
			for (const FName Name : {FName(TEXT("ClockText")), FName(TEXT("PromptText")), FName(TEXT("EndingPanel")),
				FName(TEXT("EndingTitleText")), FName(TEXT("EndingDescriptionText")), FName(TEXT("EndingCountText")),
				FName(TEXT("RestartButton")), FName(TEXT("DialogueWidget"))})
			{
				TestNotNull(*FString::Printf(TEXT("Flow widget binds %s"), *Name.ToString()), Widgets[0]->GetWidgetFromName(Name));
			}
		}
		UMiniGameFlowSubsystem* Flow = World->GetSubsystem<UMiniGameFlowSubsystem>();
		UMiniInteractionSubsystem* Interaction = World->GetSubsystem<UMiniInteractionSubsystem>();

		if (TestTrue(TEXT("Move to notice board"), PlacePlayerAtPoint(*Controller, TEXT("Flow - Notice Board"))))
		{
			Controller->Interact();
			FMiniActiveDialogueView View;
			TestTrue(TEXT("Notice shows dialogue"), Interaction->GetActiveDialogueView(View));
			TestEqual(TEXT("Notice offers observation only"), View.Options.Num(), 1);
			Controller->CancelDialogue();
			TestFalse(TEXT("Cancel clears dialogue and cursor"), Interaction->IsDialogueActive() || Controller->bShowMouseCursor);
		}

		if (TestTrue(TEXT("Move to bed point"), PlacePlayerAtPoint(*Controller, TEXT("Flow - Rest"))))
		{
			Controller->Interact();
			TestTrue(TEXT("Bed opens dialogue and captures input"),
				Interaction->IsDialogueActive() && Controller->bShowMouseCursor && Controller->IsMoveInputIgnored());
			TestEqual(TEXT("Bed waits for confirmation"), Flow->GetCurrentState(), EMiniFlowState::FreePlay);
			if (UButton* Button = FindDialogueButton(World, 0); TestNotNull(TEXT("Bed confirmation button"), Button))
			{
				Button->OnClicked.Broadcast();
				TestEqual(TEXT("Rest starts with fade out"), Flow->GetCurrentState(), EMiniFlowState::FadingOut);
			}
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.4f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this]()
	{
		UWorld* World = FindDemoPIEWorld();
		if (!World)
		{
			return true;
		}

		UMiniGameFlowSubsystem* Flow = World->GetSubsystem<UMiniGameFlowSubsystem>();
		UMiniTimeSubsystem* Time = World->GetGameInstance()->GetSubsystem<UMiniTimeSubsystem>();
		TestEqual(TEXT("Rest advances to noon"), Time->GetCurrentHour(), 12);
		TestEqual(TEXT("Rest refreshes the world"), World->GetSubsystem<UMiniWorldDirectorSubsystem>()
			->GetCurrentSnapshot().Context.PeriodTag, Time->GetCurrentPeriodTag());

		AMiniFlowPlayerController* Controller = Cast<AMiniFlowPlayerController>(World->GetFirstPlayerController());
		if (Controller && Controller->GetPawn()
			&& TestTrue(TEXT("Move to festival point"), PlacePlayerAtPoint(*Controller, TEXT("Flow - Festival"))))
		{
			TestTrue(TEXT("Set final night"), Time->JumpToTime(4, 18));
			TestTrue(TEXT("Apply festival presentation"), Flow->DebugRefreshWorld());
			Controller->Interact();
			TestEqual(TEXT("Festival waits for confirmation"), Flow->GetCurrentState(), EMiniFlowState::FreePlay);
			if (UButton* Button = FindDialogueButton(World, 0); TestNotNull(TEXT("Festival confirmation button"), Button))
			{
				Button->OnClicked.Broadcast();
			}
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this]()
	{
		UWorld* World = FindDemoPIEWorld();
		if (!World)
		{
			return true;
		}

		UMiniGameFlowSubsystem* Flow = World->GetSubsystem<UMiniGameFlowSubsystem>();
		TestEqual(TEXT("Festival point opens ending"), Flow->GetCurrentState(), EMiniFlowState::EndingScreen);
		if (AMiniFlowPlayerController* Controller = Cast<AMiniFlowPlayerController>(World->GetFirstPlayerController()))
		{
			TestTrue(TEXT("Ending shows pointer for restart"), Controller->bShowMouseCursor);
			Controller->RestartFromEnding();
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this]()
	{
		UWorld* World = FindDemoPIEWorld();
		if (!World)
		{
			return true;
		}

		const UMiniGameFlowSubsystem* Flow = World->GetSubsystem<UMiniGameFlowSubsystem>();
		const UMiniTimeSubsystem* Time = World->GetGameInstance()->GetSubsystem<UMiniTimeSubsystem>();
		TestEqual(TEXT("Restart restores free play"), Flow->GetCurrentState(), EMiniFlowState::FreePlay);
		TestEqual(TEXT("Restart restores first day"), Time->GetCurrentDay(), 1);
		TestEqual(TEXT("Restart restores six o’clock"), Time->GetCurrentHour(), 6);

		const APlayerController* Controller = World->GetFirstPlayerController();
		if (Controller && Controller->GetPawn())
		{
			const APlayerStart* Start = Cast<APlayerStart>(Controller->StartSpot.Get());
			TestTrue(TEXT("Restart returns player to map start"),
				Start && FVector::DistSquared2D(Start->GetActorLocation(), Controller->GetPawn()->GetActorLocation()) < 4.0);
			TestFalse(TEXT("Restart restores cursor-free movement"), Controller->bShowMouseCursor || Controller->IsMoveInputIgnored());
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
