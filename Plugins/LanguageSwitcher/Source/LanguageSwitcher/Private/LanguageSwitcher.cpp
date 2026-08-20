#include "LanguageSwitcher.h"
#include "LanguageSwitcherStyle.h"
#include "LanguageSwitcherCommands.h"

#include "ToolMenus.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/Culture.h"
#include "Editor.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "BlueprintEditorModule.h"

#define LOCTEXT_NAMESPACE "FLanguageSwitcherModule"

static FDelegateHandle BlueprintMenuExtenderHandle;

void FLanguageSwitcherModule::StartupModule()
{
	FLanguageSwitcherStyle::Initialize();
	FLanguageSwitcherStyle::ReloadTextures();

	FLanguageSwitcherCommands::Register();

	PluginCommands = MakeShareable(new FUICommandList);

	// 1. 메인 레벨 에디터 툴바 등록
	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FLanguageSwitcherModule::RegisterMenus));

	// 2. 블루프린트 에디터 모듈 안전하게 로드 후 Extender 등록
	if (FModuleManager::Get().IsModuleLoaded("Kismet"))
	{
		FBlueprintEditorModule& BlueprintEditorModule = FModuleManager::GetModuleChecked<FBlueprintEditorModule>("Kismet");
		
		FAssetEditorExtender ExtenderDelegate = FAssetEditorExtender::CreateRaw(this, &FLanguageSwitcherModule::OnExtendBlueprintEditorToolbar);
		BlueprintMenuExtenderHandle = ExtenderDelegate.GetHandle();
		
		BlueprintEditorModule.GetMenuExtensibilityManager()->GetExtenderDelegates().Add(ExtenderDelegate);
	}
	else
	{
		// Kismet 모듈이 나중에 로드될 경우를 대비한 모듈 로드 완료 콜백 바인딩
		FModuleManager::Get().OnModulesChanged().AddLambda([this](FName ModuleName, EModuleChangeReason Reason) {
			if (ModuleName == "Kismet" && Reason == EModuleChangeReason::ModuleLoaded)
			{
				FBlueprintEditorModule& BlueprintEditorModule = FModuleManager::GetModuleChecked<FBlueprintEditorModule>("Kismet");
				
				FAssetEditorExtender ExtenderDelegate = FAssetEditorExtender::CreateRaw(this, &FLanguageSwitcherModule::OnExtendBlueprintEditorToolbar);
				BlueprintMenuExtenderHandle = ExtenderDelegate.GetHandle();
				
				BlueprintEditorModule.GetMenuExtensibilityManager()->GetExtenderDelegates().Add(ExtenderDelegate);
			}
		});
	}
}

void FLanguageSwitcherModule::ShutdownModule()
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

	FLanguageSwitcherStyle::Shutdown();
	FLanguageSwitcherCommands::Unregister();
}

// 특정 언어 코드(Culture)로 에디터 언어 변경
void SetEditorLanguage(FString TargetCulture)
{
	FInternationalization::Get().SetCurrentLanguage(TargetCulture);

	if (GEditor)
	{
		GEditor->SaveConfig();
	}
}

// 드롭다운 메뉴 항목 생성
TSharedRef<SWidget> MakeLanguageMenu()
{
	FMenuBuilder MenuBuilder(true, nullptr);

	MenuBuilder.AddMenuEntry(
		LOCTEXT("Lang_KO", "한국어 (Korean)"),
		LOCTEXT("Lang_KO_ToolTip", "에디터 언어를 한국어로 변경합니다."),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateStatic(&SetEditorLanguage, FString(TEXT("ko"))))
	);

	MenuBuilder.AddMenuEntry(
		LOCTEXT("Lang_EN", "English (영어)"),
		LOCTEXT("Lang_EN_ToolTip", "에디터 언어를 영어로 변경합니다."),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateStatic(&SetEditorLanguage, FString(TEXT("en"))))
	);

	MenuBuilder.AddMenuEntry(
		LOCTEXT("Lang_JA", "日本語 (일본어)"),
		LOCTEXT("Lang_JA_ToolTip", "에디터 언어를 일본어로 변경합니다."),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateStatic(&SetEditorLanguage, FString(TEXT("ja"))))
	);

	MenuBuilder.AddMenuEntry(
		LOCTEXT("Lang_ZH", "简体中文 (중국어 간체)"),
		LOCTEXT("Lang_ZH_ToolTip", "에디터 언어를 중국어로 변경합니다."),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateStatic(&SetEditorLanguage, FString(TEXT("zh-Hans"))))
	);

	return MenuBuilder.MakeWidget();
}

// 위젯 생성 함수
TSharedRef<SWidget> CreateLanguageWidget()
{
	return SNew(SComboButton)
		.ComboButtonStyle(FAppStyle::Get(), "SimpleComboButton")
		.OnGetMenuContent(FOnGetContent::CreateStatic(&MakeLanguageMenu))
		.ToolTipText(LOCTEXT("ToggleLangTooltip", "에디터 언어를 선택합니다."))
		.ButtonContent()
		[
			SNew(STextBlock)
			.Text(LOCTEXT("ToggleLangTitle", "LanguageSwitcher"))
			.Font(FAppStyle::GetFontStyle("BoldFont"))
		];
}

FToolMenuEntry CreateLanguageWidgetEntry()
{
	return FToolMenuEntry::InitWidget(
		"ToggleLanguageWidget",
		CreateLanguageWidget(),
		LOCTEXT("ToggleLangLabel", "LanguageSwitcher")
	);
}

// 메인 레벨 에디터 메뉴 등록
void FLanguageSwitcherModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.User");
	if (Menu)
	{
		FToolMenuSection& Section = Menu->FindOrAddSection("LanguageTools");
		if (!Section.FindEntry("ToggleLanguageWidget"))
		{
			Section.AddEntry(CreateLanguageWidgetEntry());
		}
	}
}

// 블루프린트 에디터 툴바 Extender 콜백
TSharedRef<FExtender> FLanguageSwitcherModule::OnExtendBlueprintEditorToolbar(const TSharedRef<FUICommandList> CommandList, const TArray<UObject*> ContextSensitiveObjects)
{
	TSharedRef<FExtender> ToolbarExtender = MakeShareable(new FExtender);

	// 블루프린트 에디터 상단 툴바의 Debugging 섹션 위치 뒤에 위젯 추가
	ToolbarExtender->AddToolBarExtension(
		"Debugging",
		EExtensionHook::After,
		PluginCommands,
		FToolBarExtensionDelegate::CreateLambda([](FToolBarBuilder& ToolbarBuilder) {
			ToolbarBuilder.AddWidget(CreateLanguageWidget());
		})
	);

	return ToolbarExtender;
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FLanguageSwitcherModule, LanguageSwitcher)