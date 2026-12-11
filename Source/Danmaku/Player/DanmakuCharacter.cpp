#include "Player/DanmakuCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "UObject/ConstructorHelpers.h"

ADanmakuCharacter::ADanmakuCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	// 見下ろし視点なのでコントローラ回転は使わない
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	// 移動設定
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->bOrientRotationToMovement = false;
	MoveComp->RotationRate = FRotator(0.0f, 640.0f, 0.0f);
	MoveComp->MaxWalkSpeed = NormalSpeed;
	MoveComp->JumpZVelocity = JumpVelocity;
	MoveComp->AirControl = AirControl;
	MoveComp->BrakingDecelerationWalking = 2000.0f;
	MoveComp->bConstrainToPlane = false;
	MoveComp->bSnapToPlaneAtStart = false;

	// カメラブーム（見下ろし・固定角度）
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(true);
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->bInheritPitch = false;
	CameraBoom->bInheritYaw = false;
	CameraBoom->bInheritRoll = false;
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->TargetArmLength = CameraArmLength;
	CameraBoom->SetRelativeRotation(CameraAngle);

	// カメラ
	TopDownCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("TopDownCamera"));
	TopDownCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	TopDownCamera->bUsePawnControlRotation = false;
	TopDownCamera->SetFieldOfView(75.0f);

	// 仮の視認用メッシュ（BPで差し替え可能）
	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(RootComponent);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BodyMesh->SetGenerateOverlapEvents(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (ConeMesh.Succeeded())
	{
		BodyMesh->SetStaticMesh(ConeMesh.Object);
		BodyMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -96.0f));
		BodyMesh->SetRelativeScale3D(FVector(0.7f, 0.7f, 1.4f));
	}
}

void ADanmakuCharacter::BeginPlay()
{
	Super::BeginPlay();
	CurrentHP = MaxHP;
	AddDefaultMappingContext();
	ApplyCameraSettings();
	UpdateMoveSpeed();

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->JumpZVelocity = JumpVelocity;
		MoveComp->AirControl = AirControl;
	}
}

void ADanmakuCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyCameraSettings();
}

void ADanmakuCharacter::ApplyCameraSettings()
{
	if (CameraBoom)
	{
		CameraBoom->TargetArmLength = CameraArmLength;
		CameraBoom->SetRelativeRotation(CameraAngle);
	}
}

void ADanmakuCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	AddDefaultMappingContext();

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
		{
			EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ADanmakuCharacter::Move);
		}

		if (SlowAction)
		{
			EnhancedInput->BindAction(SlowAction, ETriggerEvent::Started, this, &ADanmakuCharacter::StartSlow);
			EnhancedInput->BindAction(SlowAction, ETriggerEvent::Completed, this, &ADanmakuCharacter::StopSlow);
			EnhancedInput->BindAction(SlowAction, ETriggerEvent::Canceled, this, &ADanmakuCharacter::StopSlow);
		}

		if (DashAction)
		{
			EnhancedInput->BindAction(DashAction, ETriggerEvent::Started, this, &ADanmakuCharacter::StartDash);
			EnhancedInput->BindAction(DashAction, ETriggerEvent::Completed, this, &ADanmakuCharacter::StopDash);
			EnhancedInput->BindAction(DashAction, ETriggerEvent::Canceled, this, &ADanmakuCharacter::StopDash);
		}

		if (JumpAction)
		{
			EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &ADanmakuCharacter::DoJumpStart);
			EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ADanmakuCharacter::DoJumpEnd);
			EnhancedInput->BindAction(JumpAction, ETriggerEvent::Canceled, this, &ADanmakuCharacter::DoJumpEnd);
		}
	}
}

void ADanmakuCharacter::AddDefaultMappingContext()
{
	if (bMappingContextAdded || !DefaultMappingContext)
	{
		return;
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* LP = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LP))
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
				bMappingContextAdded = true;
			}
		}
	}
}

void ADanmakuCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();
	if (!Controller || MovementVector.IsNearlyZero())
	{
		return;
	}

	// カメラは固定角度なのでワールド軸ベースで移動（前=+X, 右=+Y）
	AddMovementInput(FVector::ForwardVector, MovementVector.Y);
	AddMovementInput(FVector::RightVector, MovementVector.X);
}

void ADanmakuCharacter::UpdateMoveSpeed()
{
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MoveComp)
	{
		return;
	}

	// Ctrl と Shift 同時押しは低速を優先
	if (bIsSlow)
	{
		MoveComp->MaxWalkSpeed = SlowSpeed;
	}
	else if (bIsDash)
	{
		MoveComp->MaxWalkSpeed = DashSpeed;
	}
	else
	{
		MoveComp->MaxWalkSpeed = NormalSpeed;
	}
}

void ADanmakuCharacter::StartSlow(const FInputActionValue& Value)
{
	bIsSlow = true;
	UpdateMoveSpeed();
}

void ADanmakuCharacter::StopSlow(const FInputActionValue& Value)
{
	bIsSlow = false;
	UpdateMoveSpeed();
}

void ADanmakuCharacter::StartDash(const FInputActionValue& Value)
{
	bIsDash = true;
	UpdateMoveSpeed();
}

void ADanmakuCharacter::StopDash(const FInputActionValue& Value)
{
	bIsDash = false;
	UpdateMoveSpeed();
}

void ADanmakuCharacter::DoJumpStart(const FInputActionValue& Value)
{
	Jump();
}

void ADanmakuCharacter::DoJumpEnd(const FInputActionValue& Value)
{
	StopJumping();
}

float ADanmakuCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDead || bInvincible || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	const float AppliedDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	CurrentHP = FMath::Clamp(CurrentHP - AppliedDamage, 0.0f, MaxHP);

	bInvincible = true;
	GetWorldTimerManager().SetTimer(InvincibleTimer, this, &ADanmakuCharacter::ResetInvincibility, InvincibleTime, false);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Red,
			FString::Printf(TEXT("Player HP: %.0f / %.0f"), CurrentHP, MaxHP));
	}

	if (CurrentHP <= 0.0f)
	{
		bDead = true;
		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			MoveComp->DisableMovement();
		}
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			PC->DisableInput(PC);
		}
	}

	return AppliedDamage;
}

void ADanmakuCharacter::ResetInvincibility()
{
	bInvincible = false;
}
