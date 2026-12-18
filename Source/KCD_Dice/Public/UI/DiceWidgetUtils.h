// KCD 骰子游戏 - UMG 纯 C++ 构建工具
// 不依赖编辑器 WBP 资产，控件树全部代码生成，打包即可用。

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"

namespace DiceUI
{
	/** 创建文本块 */
	inline UTextBlock* MakeText(UWidgetTree* Tree, const FString& Text, int32 FontSize,
		FLinearColor Color = FLinearColor::White)
	{
		UTextBlock* TextBlock = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		TextBlock->SetText(FText::FromString(Text));
		FSlateFontInfo Font = TextBlock->GetFont();
		Font.Size = FontSize;
		TextBlock->SetFont(Font);
		TextBlock->SetColorAndOpacity(FSlateColor(Color));
		return TextBlock;
	}

	/** 创建带文字标签的按钮 */
	inline UButton* MakeButton(UWidgetTree* Tree, UTextBlock*& OutLabel, const FString& Label,
		int32 FontSize = 18)
	{
		UButton* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass());
		OutLabel = MakeText(Tree, Label, FontSize);
		Button->AddChild(OutLabel);
		Button->SetBackgroundColor(FLinearColor(0.15f, 0.15f, 0.18f));
		return Button;
	}

	/** 按钮选中态配色 */
	inline void SetButtonHighlight(UButton* Button, bool bHighlighted)
	{
		if (Button)
		{
			Button->SetBackgroundColor(bHighlighted
				? FLinearColor(0.85f, 0.65f, 0.1f)
				: FLinearColor(0.15f, 0.15f, 0.18f));
		}
	}
}