#include "Boss/DanmakuKagomeSpell.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ADanmakuKagomeSpell::ADanmakuKagomeSpell()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	// 3軸（赤・青・緑）を別ISMにして色分けする
	auto MakePelletISM = [&](const TCHAR* Name) -> UInstancedStaticMeshComponent*
	{
		UInstancedStaticMeshComponent* ISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		ISM->SetupAttachment(Root);
		ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ISM->SetCastShadow(false);
		return ISM;
	};

	PelletISM_Red = MakePelletISM(TEXT("PelletISM_Red"));
	PelletISM_Blue = MakePelletISM(TEXT("PelletISM_Blue"));
	PelletISM_Green = MakePelletISM(TEXT("PelletISM_Green"));

	OrbISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("OrbISM"));
	OrbISM->SetupAttachment(Root);
	OrbISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OrbISM->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (Sphere.Succeeded())
	{
		PelletISM_Red->SetStaticMesh(Sphere.Object);
		PelletISM_Blue->SetStaticMesh(Sphere.Object);
		PelletISM_Green->SetStaticMesh(Sphere.Object);
		OrbISM->SetStaticMesh(Sphere.Object);
	}

	// 既存の赤・青マテリアルと、緑マテリアルを割り当てる
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RedMat(
		TEXT("/Game/Danmaku/Materials/MI_EnemyBullet_Red.MI_EnemyBullet_Red"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BlueMat(
		TEXT("/Game/Danmaku/Materials/MI_PlayerBullet_Blue.MI_PlayerBullet_Blue"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GreenMat(
		TEXT("/Game/Danmaku/Materials/MI_Kagome_Green.MI_Kagome_Green"));

	if (RedMat.Succeeded()) { PelletISM_Red->SetMaterial(0, RedMat.Object); }
	if (BlueMat.Succeeded()) { PelletISM_Blue->SetMaterial(0, BlueMat.Object); }
	if (GreenMat.Succeeded())
	{
		PelletISM_Green->SetMaterial(0, GreenMat.Object);
		OrbISM->SetMaterial(0, GreenMat.Object);
	}
}

void ADanmakuKagomeSpell::BeginPlay()
{
	Super::BeginPlay();

	// 開始時に必殺技として自動発動
	if (bAutoStart)
	{
		if (AutoStartDelay > 0.0f)
		{
			GetWorldTimerManager().SetTimer(AutoStartTimer, this, &ADanmakuKagomeSpell::StartSpell, AutoStartDelay, false);
		}
		else
		{
			StartSpell();
		}
	}
}

void ADanmakuKagomeSpell::StartSpell()
{
	WaveCount = 0;
	BeginWave();
}

void ADanmakuKagomeSpell::BeginWave()
{
	Center = GetActorLocation();
	Phase = EKagomePhase::Forming;
	PhaseTime = 0.0f;
	GridRebuildTimer = 0.0f;

	Pellets.Reset();
	Orbs.Reset();
	SpatialHash.Reset();
	PelletISM_Red->ClearInstances();
	PelletISM_Blue->ClearInstances();
	PelletISM_Green->ClearInstances();
	OrbISM->ClearInstances();

	BuildNet();
}

void ADanmakuKagomeSpell::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (Phase == EKagomePhase::Idle || Phase == EKagomePhase::Finished)
	{
		return;
	}

	PhaseTime += DeltaSeconds;

	switch (Phase)
	{
	case EKagomePhase::Forming:
		UpdatePellets(DeltaSeconds);
		if (PhaseTime >= FormTime)
		{
			Phase = EKagomePhase::Holding;
			PhaseTime = 0.0f;
		}
		break;

	case EKagomePhase::Holding:
		// 網目を維持しつつ、ごくゆっくり外側へドリフト
		UpdatePellets(DeltaSeconds);
		if (PhaseTime >= HoldTime)
		{
			StartOrbPhase();
		}
		break;

	case EKagomePhase::Orbs:
		UpdateOrbs(DeltaSeconds);
		UpdatePellets(DeltaSeconds);

		// 小弾が動いている間は空間ハッシュを定期的に再構築
		GridRebuildTimer -= DeltaSeconds;
		if (GridRebuildTimer <= 0.0f)
		{
			RebuildSpatialHash();
			GridRebuildTimer = 0.1f;
		}

		if (PhaseTime >= OrbPhaseDuration)
		{
			++WaveCount;
			const bool bCanLoop = bLoopWaves && (MaxWaves <= 0 || WaveCount < MaxWaves);
			if (bCanLoop)
			{
				// 次のウェーブは網目の角度を少しずらす
				NetAngleOffset += WaveAngleStep;
				Phase = EKagomePhase::Waiting;
				PhaseTime = 0.0f;
			}
			else
			{
				Phase = EKagomePhase::Finished;
				SetLifeSpan(1.0f);
			}
		}
		break;

	case EKagomePhase::Waiting:
		if (PhaseTime >= WaveInterval)
		{
			BeginWave();
		}
		break;

	default:
		break;
	}
}

FVector ADanmakuKagomeSpell::ToWorld(const FVector2D& P) const
{
	return FVector(P.X, P.Y, Center.Z);
}

float ADanmakuKagomeSpell::GetEffectiveLineSpacing() const
{
	// 正三角形格子: 平行線の間隔 = 格子ピッチ * sqrt(3)/2
	return bExactTriangularLattice
		? PelletSpacing * FMath::Sqrt(3.0f) * 0.5f
		: LineSpacing;
}

UInstancedStaticMeshComponent* ADanmakuKagomeSpell::GetPelletISM(int32 Family) const
{
	switch (Family % 3)
	{
	case 1: return PelletISM_Blue.Get();
	case 2: return PelletISM_Green.Get();
	default: return PelletISM_Red.Get();
	}
}

int32 ADanmakuKagomeSpell::AddPelletInstance(int32 Family, const FVector& Pos, float Scale)
{
	const FTransform T(FRotator::ZeroRotator, Pos, FVector(Scale));
	return GetPelletISM(Family)->AddInstance(T, /*bWorldSpace=*/true);
}

void ADanmakuKagomeSpell::UpdatePelletInstance(const FKagomePellet& Pellet)
{
	const float Scale = PelletRadius / 50.0f; // エンジンのSphereは半径50
	const FTransform T(FRotator::ZeroRotator, Pellet.Position, FVector(Pellet.bAlive ? Scale : 0.001f));
	GetPelletISM(Pellet.Family)->UpdateInstanceTransform(Pellet.InstanceIndex, T,
		/*bWorldSpace=*/true, /*bMarkRenderStateDirty=*/false, /*bTeleport=*/true);
}

void ADanmakuKagomeSpell::BuildNet()
{
	const FVector2D C(Center.X, Center.Y);

	const float Pitch = FMath::Max(10.0f, PelletSpacing);
	const float LineGap = FMath::Max(10.0f, GetEffectiveLineSpacing());

	// 交点の重複を避けるための量子化キー
	const float DedupSize = FMath::Max(1.0f, Pitch * 0.35f);
	TSet<FIntPoint> Used;

	// 3方向（0°, 60°, 120°）の平行線群で三角格子＝籠目を織る
	for (int32 Family = 0; Family < 3; ++Family)
	{
		const float AngleRad = FMath::DegreesToRadians(NetAngleOffset + Family * 60.0f);
		const FVector2D Dir(FMath::Cos(AngleRad), FMath::Sin(AngleRad));
		const FVector2D Normal(-Dir.Y, Dir.X);

		const int32 HalfLines = LineCount / 2;
		for (int32 L = -HalfLines; L <= HalfLines; ++L)
		{
			// 三角格子では1本おきに半ピッチずらす
			const float Stagger = (FMath::Abs(L) % 2 == 1) ? Pitch * 0.5f : 0.0f;
			const FVector2D LineCenter = C + Normal * (L * LineGap);

			for (float T = -LineLength + Stagger; T <= LineLength; T += Pitch)
			{
				const FVector2D P = LineCenter + Dir * T;
				const FIntPoint Key(
					FMath::RoundToInt(P.X / DedupSize),
					FMath::RoundToInt(P.Y / DedupSize));
				if (Used.Contains(Key))
				{
					continue;
				}
				Used.Add(Key);

				FKagomePellet Pellet;
				Pellet.Position = ToWorld(P);
				Pellet.Family = Family;

				// 網目維持中は中心から外向きにごくゆっくり移動
				const FVector2D Out = (P - C).GetSafeNormal();
				Pellet.Velocity = FVector(Out.X, Out.Y, 0.0f) * NetDriftSpeed;
				Pellet.InstanceIndex = AddPelletInstance(Family, Pellet.Position, PelletRadius / 50.0f);

				Pellets.Add(Pellet);
			}
		}
	}

	UE_LOG(LogTemp, Log, TEXT("Kagome net built: %d pellets (wave %d)"), Pellets.Num(), WaveCount);
}

void ADanmakuKagomeSpell::StartOrbPhase()
{
	Phase = EKagomePhase::Orbs;
	PhaseTime = 0.0f;
	GridRebuildTimer = 0.0f;

	RebuildSpatialHash();
	Orbs.Reset();
	OrbISM->ClearInstances();

	// 自機狙いを基準角度にする（放射状にしたい場合は bAimAtPlayer=false）
	float BaseAngleDeg = 0.0f;
	if (bAimAtPlayer)
	{
		const FVector D = GetPlayerLocation() - Center;
		BaseAngleDeg = FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X));
	}

	const int32 Count = FMath::Max(1, OrbCount);
	const float Step = SpreadAngleDeg / static_cast<float>(Count);

	for (int32 i = 0; i < Count; ++i)
	{
		const float AngleDeg = BaseAngleDeg + (i - (Count - 1) * 0.5f) * Step;
		const float AngleRad = FMath::DegreesToRadians(AngleDeg);

		FKagomeOrb Orb;
		Orb.Position = Center;
		Orb.Velocity = FVector(FMath::Cos(AngleRad), FMath::Sin(AngleRad), 0.0f) * OrbSpeed;

		const FTransform T(FRotator::ZeroRotator, Orb.Position, FVector(OrbRadius / 50.0f));
		Orb.InstanceIndex = OrbISM->AddInstance(T, true);
		Orbs.Add(Orb);
	}
}

FIntPoint ADanmakuKagomeSpell::ToCell(const FVector& P) const
{
	const float CellSize = FMath::Max(1.0f, InterferenceRadius);
	return FIntPoint(FMath::FloorToInt(P.X / CellSize), FMath::FloorToInt(P.Y / CellSize));
}

void ADanmakuKagomeSpell::RebuildSpatialHash()
{
	SpatialHash.Reset();
	for (int32 i = 0; i < Pellets.Num(); ++i)
	{
		const FKagomePellet& P = Pellets[i];
		if (P.bAlive && !P.bScattered)
		{
			SpatialHash.FindOrAdd(ToCell(P.Position)).Add(i);
		}
	}
}

void ADanmakuKagomeSpell::UpdateOrbs(float Dt)
{
	const float RadiusSq = FMath::Square(InterferenceRadius);

	for (FKagomeOrb& Orb : Orbs)
	{
		if (!Orb.bActive)
		{
			continue;
		}

		// 大玉は減速しない（等速直線運動）
		Orb.Position += Orb.Velocity * Dt;

		const FVector OrbForward = Orb.Velocity.GetSafeNormal();
		const FIntPoint Cell = ToCell(Orb.Position);

		// 近傍セルだけを走査して干渉判定
		for (int32 DX = -1; DX <= 1; ++DX)
		{
			for (int32 DY = -1; DY <= 1; ++DY)
			{
				const TArray<int32>* Bucket = SpatialHash.Find(FIntPoint(Cell.X + DX, Cell.Y + DY));
				if (!Bucket)
				{
					continue;
				}
				for (int32 Index : *Bucket)
				{
					FKagomePellet& P = Pellets[Index];
					// 1つの小弾につき1回のみ干渉
					if (!P.bAlive || P.bScattered)
					{
						continue;
					}

					const FVector Delta = P.Position - Orb.Position;
					if (Delta.SizeSquared2D() > RadiusSq)
					{
						continue;
					}

					// 1) 大玉→小弾の法線方向
					FVector Normal = Delta;
					Normal.Z = 0.0f;
					Normal = Normal.GetSafeNormal();
					if (Normal.IsNearlyZero())
					{
						Normal = OrbForward;
					}

					// 2) 大玉の進行方向とブレンド
					FVector Dir = Normal * PushOutward + OrbForward * PushForward;
					Dir = Dir.GetSafeNormal();

					// 3) ±数度のランダム揺らぎ
					const float Jitter = FMath::DegreesToRadians(
						FMath::FRandRange(-ScatterJitterDeg, ScatterJitterDeg));
					const float CosJ = FMath::Cos(Jitter);
					const float SinJ = FMath::Sin(Jitter);
					Dir = FVector(Dir.X * CosJ - Dir.Y * SinJ, Dir.X * SinJ + Dir.Y * CosJ, 0.0f).GetSafeNormal();

					// 初速 → 一定速度へ減衰するカーブ用の値を保存
					P.ScatterDir = Dir;
					P.ScatterInitialSpeed = FMath::Min(PushStrength * ScatterInitialSpeedMultiplier, MaxScatterSpeed);
					P.ScatterConstantSpeed = FMath::Min(ScatterConstantSpeed, P.ScatterInitialSpeed);
					P.Velocity = Dir * P.ScatterInitialSpeed;
					P.bScattered = true;
					P.Age = 0.0f;
				}
			}
		}

		// 弾き飛ばしながらそのまま直進し、射程外で消える
		if (FVector::DistSquared2D(Orb.Position, Center) > FMath::Square(OrbMaxRange))
		{
			Orb.bActive = false;
		}

		// 大玉自体の当たり判定
		DamagePlayerIfInRange(Orb.Position, OrbRadius, OrbDamage);

		const FTransform T(FRotator::ZeroRotator, Orb.Position,
			FVector(Orb.bActive ? OrbRadius / 50.0f : 0.001f));
		OrbISM->UpdateInstanceTransform(Orb.InstanceIndex, T, true, false, true);
	}
	OrbISM->MarkRenderStateDirty();
}

void ADanmakuKagomeSpell::UpdatePellets(float Dt)
{
	for (FKagomePellet& P : Pellets)
	{
		if (!P.bAlive)
		{
			continue;
		}

		P.Age += Dt;

		if (P.bScattered)
		{
			// 弾かれた直後は速く、ScatterDecelTime かけて一定速度へ
			const float Alpha = ScatterDecelTime > KINDA_SMALL_NUMBER
				? FMath::Clamp(P.Age / ScatterDecelTime, 0.0f, 1.0f)
				: 1.0f;
			const float Speed = FMath::Lerp(P.ScatterInitialSpeed, P.ScatterConstantSpeed, Alpha);
			P.Velocity = P.ScatterDir * Speed;
			P.Position += P.Velocity * Dt;

			if (P.Age >= PelletLifeAfterScatter)
			{
				P.bAlive = false;
				UpdatePelletInstance(P);
				continue;
			}
		}
		else
		{
			// 網目維持中はごくゆっくり移動
			P.Position += P.Velocity * Dt;
		}

		// プレイヤーとの距離判定（コリジョンを使わない軽量判定）
		DamagePlayerIfInRange(P.Position, PelletRadius, PelletDamage);
		UpdatePelletInstance(P);
	}

	PelletISM_Red->MarkRenderStateDirty();
	PelletISM_Blue->MarkRenderStateDirty();
	PelletISM_Green->MarkRenderStateDirty();
}

FVector ADanmakuKagomeSpell::GetPlayerLocation() const
{
	if (const AActor* Player = UGameplayStatics::GetPlayerCharacter(this, 0))
	{
		return Player->GetActorLocation();
	}
	return Center;
}

void ADanmakuKagomeSpell::DamagePlayerIfInRange(const FVector& Pos, float Radius, float Damage)
{
	AActor* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!Player)
	{
		return;
	}

	// 2D弾幕なのでXY平面の距離で判定（Zは無視）
	if (FVector::DistSquared2D(Pos, Player->GetActorLocation()) > FMath::Square(Radius + PlayerHitRadius))
	{
		return;
	}

	// プレイヤー側の無敵時間で連続ヒットは抑制される
	UGameplayStatics::ApplyDamage(Player, Damage, nullptr, this, UDamageType::StaticClass());
}
