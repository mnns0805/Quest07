#include "MultiSettings.h"

#include "ToolMenus.h"
#include "Editor.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "BlueprintEditorModule.h"

#define LOCTEXT_NAMESPACE "FMultiSettingsModule"

// -------------------------------------------------------------------
// 멀티플레이어 옵션 제어 헬퍼 함수들
// -------------------------------------------------------------------

static void SetPlayNetMode(EPlayNetMode InNetMode)
{
	if (ULevelEditorPlaySettings* PlaySettings = GetMutableDefault<ULevelEditorPlaySettings>())
	{
		PlaySettings->SetPlayNetMode(InNetMode);
		PlaySettings->PostEditChange();
		PlaySettings->SaveConfig();
	}
}

static void ToggleLaunchSeparateServer()
{
	if (ULevelEditorPlaySettings* PlaySettings = GetMutableDefault<ULevelEditorPlaySettings>())
	{
		PlaySettings->bLaunchSeparateServer = !PlaySettings->bLaunchSeparateServer;
		PlaySettings->PostEditChange();
		PlaySettings->SaveConfig();
	}
}

static void ToggleRunUnderOneProcess()
{
	if (ULevelEditorPlaySettings* PlaySettings = GetMutableDefault<ULevelEditorPlaySettings>())
	{
		bool bCurrentValue = false;
		PlaySettings->GetRunUnderOneProcess(bCurrentValue);
		PlaySettings->SetRunUnderOneProcess(!bCurrentValue);
		PlaySettings->PostEditChange();
		PlaySettings->SaveConfig();
	}
}

static void ToggleAllowLateJoin()
{
	if (ULevelEditorPlaySettings* PlaySettings = GetMutableDefault<ULevelEditorPlaySettings>())
	{
		FString Params = PlaySettings->AdditionalLaunchParameters;
		if (Params.Contains(TEXT("-LateJoin")))
		{
			Params.ReplaceInline(TEXT("-LateJoin"), TEXT(""));
			Params.TrimStartAndEndInline();
		}
		else
		{
			if (!Params.IsEmpty())
			{
				Params += TEXT(" ");
			}
			Params += TEXT("-LateJoin");
		}

		PlaySettings->AdditionalLaunchParameters = Params;
		PlaySettings->PostEditChange();
		PlaySettings->SaveConfig();
	}
}

static bool IsLateJoinEnabled()
{
	if (const ULevelEditorPlaySettings* PlaySettings = GetDefault<ULevelEditorPlaySettings>())
	{
		return PlaySettings->AdditionalLaunchParameters.Contains(TEXT("-LateJoin"));
	}
	return false;
}

// Dedicated Getter/Setter 사용
static TOptional<int32> GetPlayNumberOfClients()
{
	if (const ULevelEditorPlaySettings* PlaySettings = GetDefault<ULevelEditorPlaySettings>())
	{
		int32 NumClients = 1;
		if (PlaySettings->GetPlayNumberOfClients(NumClients))
		{
			return NumClients;
		}
	}
	return 1;
}

static void SetPlayNumberOfClients(int32 NewValue, ETextCommit::Type CommitType)
{
	if (ULevelEditorPlaySettings* PlaySettings = GetMutableDefault<ULevelEditorPlaySettings>())
	{
		PlaySettings->SetPlayNumberOfClients(FMath::Max(1, NewValue));
		PlaySettings->PostEditChange();
		PlaySettings->SaveConfig();
	}
}

// -------------------------------------------------------------------
// 위젯 및 메뉴 구성
// -------------------------------------------------------------------

TSharedRef<SWidget> MakeMultiSettingsMenu()
{
	FMenuBuilder MenuBuilder(true, nullptr);

	MenuBuilder.BeginSection("MultiplayerOptions", LOCTEXT("MultiplayerOptionsSection", "멀티플레이어 옵션"));
	{
		// 1. 플레이어 수 (숫자 입력 위젯 - VAlign_Center로 수정)
		TSharedRef<SWidget> PlayerCountWidget = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(12.0f, 2.0f, 8.0f, 2.0f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("PlayerCountLabel", "플레이어 수"))
				.Font(FAppStyle::GetFontStyle("PropertyWindow.NormalFont"))
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.Padding(0.0f, 2.0f, 8.0f, 2.0f)
			[
				SNew(SNumericEntryBox<int32>)
				.AllowSpin(true)
				.MinValue(1)
				.MaxValue(64)
				.Value_Static(&GetPlayNumberOfClients)
				.OnValueCommitted_Static(&SetPlayNumberOfClients)
			];

		MenuBuilder.AddWidget(PlayerCountWidget, FText::GetEmpty(), true);

		// 2. 개별 서버 실행 (체크박스)
		MenuBuilder.AddMenuEntry(
			LOCTEXT("SeparateServer", "개별 서버 실행"),
			LOCTEXT("SeparateServer_ToolTip", "별도의 전용 서버 프로세스를 실행합니다."),
			FSlateIcon(),
			FUIAction(
				FExecuteAction::CreateStatic(&ToggleLaunchSeparateServer),
				FCanExecuteAction(),
				FIsActionChecked::CreateLambda([]() {
					const ULevelEditorPlaySettings* Settings = GetDefault<ULevelEditorPlaySettings>();
					return Settings ? Settings->bLaunchSeparateServer : false;
				})
			),
			NAME_None,
			EUserInterfaceActionType::ToggleButton
		);

		// 3. 단일 프로세스 하 실행 (체크박스)
		MenuBuilder.AddMenuEntry(
			LOCTEXT("RunUnderOneProcess", "단일 프로세스 하 실행"),
			LOCTEXT("RunUnderOneProcess_TT", "단일 프로세스 내에서 여러 에디터 인스턴스를 실행합니다."),
			FSlateIcon(),
			FUIAction(
				FExecuteAction::CreateStatic(&ToggleRunUnderOneProcess),
				FCanExecuteAction(),
				FIsActionChecked::CreateLambda([]() {
					const ULevelEditorPlaySettings* Settings = GetDefault<ULevelEditorPlaySettings>();
					bool bVal = false;
					if (Settings)
					{
						Settings->GetRunUnderOneProcess(bVal);
					}
					return bVal;
				})
			),
			NAME_None,
			EUserInterfaceActionType::ToggleButton
		);

		// 4. LateJoin 허용 (체크박스)
		MenuBuilder.AddMenuEntry(
			LOCTEXT("AllowLateJoin", "Late Join 허용"),
			LOCTEXT("AllowLateJoin_TT", "추가 실행 파라미터(-LateJoin)를 통해 게임 실행 도중 진입을 허용합니다."),
			FSlateIcon(),
			FUIAction(
				FExecuteAction::CreateStatic(&ToggleAllowLateJoin),
				FCanExecuteAction(),
				FIsActionChecked::CreateStatic(&IsLateJoinEnabled)
			),
			NAME_None,
			EUserInterfaceActionType::ToggleButton
		);
	}
	MenuBuilder.EndSection();

	MenuBuilder.AddMenuSeparator();

	// 5. 넷 모드 플레이 (라디오 버튼 선택)
	MenuBuilder.BeginSection("NetMode", LOCTEXT("NetModeSection", "넷 모드 플레이"));
	{
		MenuBuilder.AddMenuEntry(
			LOCTEXT("NetMode_Standalone", "Play Standalone (오프라인)"),
			LOCTEXT("NetMode_Standalone_TT", "네트워크 접속 없이 독립된 단일 플레이어로 실행합니다."),
			FSlateIcon(),
			FUIAction(
				FExecuteAction::CreateStatic(&SetPlayNetMode, EPlayNetMode::PIE_Standalone),
				FCanExecuteAction(),
				FIsActionChecked::CreateLambda([]() {
					const ULevelEditorPlaySettings* Settings = GetDefault<ULevelEditorPlaySettings>();
					EPlayNetMode NetMode;
					return Settings && Settings->GetPlayNetMode(NetMode) && NetMode == EPlayNetMode::PIE_Standalone;
				})
			),
			NAME_None,
			EUserInterfaceActionType::RadioButton
		);

		MenuBuilder.AddMenuEntry(
			LOCTEXT("NetMode_ListenServer", "Play As Listen Server"),
			LOCTEXT("NetMode_ListenServer_TT", "에디터 인스턴스가 서버이자 호스트 플레이어로 작동합니다."),
			FSlateIcon(),
			FUIAction(
				FExecuteAction::CreateStatic(&SetPlayNetMode, EPlayNetMode::PIE_ListenServer),
				FCanExecuteAction(),
				FIsActionChecked::CreateLambda([]() {
					const ULevelEditorPlaySettings* Settings = GetDefault<ULevelEditorPlaySettings>();
					EPlayNetMode NetMode;
					return Settings && Settings->GetPlayNetMode(NetMode) && NetMode == EPlayNetMode::PIE_ListenServer;
				})
			),
			NAME_None,
			EUserInterfaceActionType::RadioButton
		);

		MenuBuilder.AddMenuEntry(
			LOCTEXT("NetMode_Client", "Play As Client"),
			LOCTEXT("NetMode_Client_TT", "클라이언트로 실행하며 별도의 데디케이티드/리슨 서버에 접속합니다."),
			FSlateIcon(),
			FUIAction(
				FExecuteAction::CreateStatic(&SetPlayNetMode, EPlayNetMode::PIE_Client),
				FCanExecuteAction(),
				FIsActionChecked::CreateLambda([]() {
					const ULevelEditorPlaySettings* Settings = GetDefault<ULevelEditorPlaySettings>();
					EPlayNetMode NetMode;
					return Settings && Settings->GetPlayNetMode(NetMode) && NetMode == EPlayNetMode::PIE_Client;
				})
			),
			NAME_None,
			EUserInterfaceActionType::RadioButton
		);
	}
	MenuBuilder.EndSection();

	return MenuBuilder.MakeWidget();
}

TSharedRef<SWidget> CreateMultiSettingsWidget()
{
	return SNew(SComboButton)
		.ComboButtonStyle(FAppStyle::Get(), "SimpleComboButton")
		.OnGetMenuContent(FOnGetContent::CreateStatic(&MakeMultiSettingsMenu))
		.ToolTipText(LOCTEXT("ToggleMultiSettingsTooltip", "MultiSettings: PIE 멀티플레이어 옵션을 변경합니다."))
		.ButtonContent()
		[
			SNew(STextBlock)
			.Text(LOCTEXT("ToggleMultiSettingsTitle", "MultiSettings"))
			.Font(FAppStyle::GetFontStyle("BoldFont"))
		];
}

FToolMenuEntry CreateMultiSettingsWidgetEntry()
{
	return FToolMenuEntry::InitWidget(
		"ToggleMultiSettingsWidget",
		CreateMultiSettingsWidget(),
		LOCTEXT("ToggleMultiSettingsLabel", "MultiSettings")
	);
}

// -------------------------------------------------------------------
// 모듈 생명주기 및 툴바 등록
// -------------------------------------------------------------------

void FMultiSettingsModule::StartupModule()
{
	PluginCommands = MakeShareable(new FUICommandList);

	// 1. 레벨 에디터 툴바 등록
	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FMultiSettingsModule::RegisterMenus));

	// 2. 블루프린트 에디터 툴바 Extender 등록
	if (FModuleManager::Get().IsModuleLoaded("Kismet"))
	{
		FBlueprintEditorModule& BlueprintEditorModule = FModuleManager::GetModuleChecked<FBlueprintEditorModule>("Kismet");
		
		FAssetEditorExtender ExtenderDelegate = FAssetEditorExtender::CreateRaw(this, &FMultiSettingsModule::OnExtendBlueprintEditorToolbar);
		BlueprintMenuExtenderHandle = ExtenderDelegate.GetHandle();
		
		BlueprintEditorModule.GetMenuExtensibilityManager()->GetExtenderDelegates().Add(ExtenderDelegate);
	}
	else
	{
		FModuleManager::Get().OnModulesChanged().AddLambda([this](FName ModuleName, EModuleChangeReason Reason) {
			if (ModuleName == "Kismet" && Reason == EModuleChangeReason::ModuleLoaded)
			{
				FBlueprintEditorModule& BlueprintEditorModule = FModuleManager::GetModuleChecked<FBlueprintEditorModule>("Kismet");
				
				FAssetEditorExtender ExtenderDelegate = FAssetEditorExtender::CreateRaw(this, &FMultiSettingsModule::OnExtendBlueprintEditorToolbar);
				BlueprintMenuExtenderHandle = ExtenderDelegate.GetHandle();
				
				BlueprintEditorModule.GetMenuExtensibilityManager()->GetExtenderDelegates().Add(ExtenderDelegate);
			}
		});
	}
}

void FMultiSettingsModule::ShutdownModule()
{
	if (FModuleManager::Get().IsModuleLoaded("Kismet"))
	{
		FBlueprintEditorModule& BlueprintEditorModule = FModuleManager::GetModuleChecked<FBlueprintEditorModule>("Kismet");
		auto& MenuExtenders = BlueprintEditorModule.GetMenuExtensibilityManager()->GetExtenderDelegates();
		
		MenuExtenders.RemoveAll([this](const FAssetEditorExtender& Delegate) {
			return Delegate.GetHandle() == BlueprintMenuExtenderHandle;
		});
	}

	if (UToolMenus* ToolMenus = UToolMenus::Get())
	{
		ToolMenus->UnregisterOwner(this);
	}
}

void FMultiSettingsModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.User");
	if (Menu)
	{
		FToolMenuSection& Section = Menu->FindOrAddSection("MultiSettingsTools");
		if (!Section.FindEntry("ToggleMultiSettingsWidget"))
		{
			Section.AddEntry(CreateMultiSettingsWidgetEntry());
		}
	}
}

TSharedRef<FExtender> FMultiSettingsModule::OnExtendBlueprintEditorToolbar(const TSharedRef<FUICommandList> CommandList, const TArray<UObject*> ContextSensitiveObjects)
{
	TSharedRef<FExtender> ToolbarExtender = MakeShareable(new FExtender);

	ToolbarExtender->AddToolBarExtension(
		"Debugging",
		EExtensionHook::After,
		PluginCommands,
		FToolBarExtensionDelegate::CreateLambda([](FToolBarBuilder& ToolbarBuilder) {
			ToolbarBuilder.AddWidget(CreateMultiSettingsWidget());
		})
	);

	return ToolbarExtender;
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FMultiSettingsModule, MultiSettings)