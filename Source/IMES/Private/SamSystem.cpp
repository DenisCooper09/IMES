#include "SamSystem.h"
#include "OrbitCamera.h"

ASamSystem::ASamSystem()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ASamSystem::BeginPlay()
{
	Super::BeginPlay();

	LauncherMesh = FindComponentByClass<USkeletalMeshComponent>();

	SetHolders(1.0f);
	SetLauncherElevation(38.0f);
}

void ASamSystem::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);
}

bool ASamSystem::Fire(AActor* TargetActor)
{
	if (!LauncherMesh || !MissileClass || NextTubeIndex >= 4)
		return false;

	const FTransform SocketTransform = LauncherMesh->GetSocketTransform(TubeNames[NextTubeIndex], RTS_World);

	FActorSpawnParameters Params;
	Params.Owner                          = this;
	Params.Instigator                     = GetInstigator();
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (AMissile* Missile = GetWorld()->SpawnActor<AMissile>(MissileClass, SocketTransform, Params))
	{
		Missile->SetTarget(TargetActor);
		Missile->ResetAndReinitialize();
		Missile->SetActorTickEnabled(true);

		if (OrbitCamera)
		{
			OrbitCamera->SetTargetActor(Missile);
			OrbitCamera->AddTickPrerequisiteActor(Missile);
		}

		++NextTubeIndex;

		return true;
	}

	return false;
}
