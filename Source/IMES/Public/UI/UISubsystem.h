#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "UISubsystem.generated.h"

UCLASS()
class IMES_API UUISubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickableWhenPaused() const override { return true; }

	virtual TStatId GetStatId() const override
	{
		RETURN_QUICK_DECLARE_CYCLE_STAT(USimpleUISubsystem, STATGROUP_Tickables);
	}

private:
	void DrawMainPanel();

	bool  bShowDetails = true;
	float Speed        = 1.f;
	int32 ClickCount   = 0;
};
