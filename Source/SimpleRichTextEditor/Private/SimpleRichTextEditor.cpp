// Copyright 2026 UnrealEssence. All Rights Reserved.

#include "SimpleRichTextEditor.h"
#include "SimpleRichTextBlockCustomization.h"
#include "SimpleRichTextBlock.h"

#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"

#define LOCTEXT_NAMESPACE "FSimpleRichTextEditorModule"

void FSimpleRichTextEditorModule::StartupModule()
{
	FSimpleRichTextBlockCustomization::Register();
}

void FSimpleRichTextEditorModule::ShutdownModule()
{
	FSimpleRichTextBlockCustomization::Unregister();
}

#undef LOCTEXT_NAMESPACE
    
IMPLEMENT_MODULE(FSimpleRichTextEditorModule, SimpleRichTextEditor)