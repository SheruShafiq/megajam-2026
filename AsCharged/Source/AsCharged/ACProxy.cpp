#include "ACProxy.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	UStaticMeshComponent* MakePart(AActor* Owner, USceneComponent* Parent, const TCHAR* Name, UStaticMesh* Mesh,
		const FVector& Location, const FVector& Scale)
	{
		UStaticMeshComponent* Part = Owner->CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Parent);
		Part->SetStaticMesh(Mesh);
		Part->SetRelativeLocation(Location);
		Part->SetRelativeScale3D(Scale);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		Part->SetCanEverAffectNavigation(false);
		return Part;
	}

	void Tint(UStaticMeshComponent* Part, const FLinearColor& Color)
	{
		if (!Part)
		{
			return;
		}
		UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0));
		if (!Material)
		{
			// The engine's shape material has no colour input; ours does.
			static TWeakObjectPtr<UMaterialInterface> Flat;
			if (!Flat.IsValid())
			{
				Flat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Look/M_Flat.M_Flat"));
			}
			Material = Flat.IsValid() ? UMaterialInstanceDynamic::Create(Flat.Get(), Part) : nullptr;
			if (Material)
			{
				Part->SetMaterial(0, Material);
			}
		}
		if (Material)
		{
			Material->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
}

void FACProxyBody::Build(AActor* Owner, USceneComponent* Parent, float HalfHeight)
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));

	Root = Owner->CreateDefaultSubobject<USceneComponent>(TEXT("ProxyRoot"));
	Root->SetupAttachment(Parent);
	Root->SetRelativeLocation(FVector(0, 0, -HalfHeight));   // feet on the floor

	Torso = MakePart(Owner, Root, TEXT("ProxyTorso"), Cylinder.Object, FVector(0, 0, 75), FVector(0.42f, 0.30f, 1.50f));
	Head = MakePart(Owner, Root, TEXT("ProxyHead"), Sphere.Object, FVector(0, 0, 163), FVector(0.24f));
	Nose = MakePart(Owner, Root, TEXT("ProxyNose"), Cube.Object, FVector(15, 0, 163), FVector(0.12f, 0.05f, 0.05f));

	ArmPivot = Owner->CreateDefaultSubobject<USceneComponent>(TEXT("ProxyArm"));
	ArmPivot->SetupAttachment(Root);
	ArmPivot->SetRelativeLocation(FVector(12, 26, 138));
	Blade = MakePart(Owner, ArmPivot, TEXT("ProxyBlade"), Cube.Object, FVector(0, 0, 55), FVector(0.04f, 0.09f, 1.00f));
	SetPose(EACProxyPose::Rest);
}

void FACProxyBody::SetColors(const FLinearColor& Body, const FLinearColor& BladeColor)
{
	Tint(Torso, Body);
	Tint(Head, Body);
	Tint(Nose, FLinearColor(0.02f, 0.02f, 0.02f));
	Tint(Blade, BladeColor);
}

void FACProxyBody::SetBladeColor(const FLinearColor& BladeColor)
{
	Tint(Blade, BladeColor);
}

void FACProxyBody::SetPose(EACProxyPose Pose)
{
	if (!ArmPivot)
	{
		return;
	}
	// The blade points along the pivot's +Z. Pitch tips it forward (negative) or back (positive).
	FRotator Rotation = FRotator::ZeroRotator;
	switch (Pose)
	{
	case EACProxyPose::Rest:   Rotation = FRotator(165, 0, 0); break;     // down at the side
	case EACProxyPose::Guard:  Rotation = FRotator(-35, 0, 0); break;     // up and forward
	case EACProxyPose::Raised: Rotation = FRotator(40, 0, 0); break;      // back over the shoulder
	case EACProxyPose::Struck: Rotation = FRotator(-100, 0, 0); break;    // through the target
	case EACProxyPose::Parry:  Rotation = FRotator(-30, 0, -65); break;   // across the body
	case EACProxyPose::Reel:   Rotation = FRotator(75, 0, 25); break;     // thrown back
	}
	ArmPivot->SetRelativeRotation(Rotation);
}

void FACProxyBody::SetVisible(bool bVisible)
{
	if (Root)
	{
		Root->SetVisibility(bVisible, true);
	}
}

FVector FACProxyBody::BladeTip() const
{
	if (!Blade)
	{
		return FVector::ZeroVector;
	}
	return Blade->GetComponentLocation() + Blade->GetUpVector() * 50.0f;
}
