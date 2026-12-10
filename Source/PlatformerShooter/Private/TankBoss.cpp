// Iron March - tank boss.

#include "TankBoss.h"

#include "AIController.h"
#include "Components/StaticMeshComponent.h"
#include "ConscriptCharacter.h"
#include "EngineUtils.h"
#include "HealthComponent.h"
#include "IronExplosion.h"
#include "IronMarchHUD.h"
#include "IronMarchTypes.h"
#include "IronProjectile.h"
#include "KadeCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "TankWeakPoint.h"

namespace
{
	const FLinearColor TankGreen(0.16f, 0.2f, 0.12f);
	const FLinearColor TankDark(0.06f, 0.06f, 0.05f);
	const FLinearColor TankWarning(1.f, 0.1f, 0.f);
	const FLinearColor ShellOrange(1.f, 0.45f, 0.05f);

	// Tank layout in cm, relative to the actor (on the floor, facing -X). Used by several functions.
	constexpr float HullFrontX = -350.f;
	constexpr float HullBackX = 350.f;
	constexpr float HullTopZ = 200.f;
	const FVector CannonPivotLocation(-200.f, 0.f, 262.f);
	constexpr float CannonLength = 250.f;
	constexpr float MachineGunLowZ = 55.f;   // jump over this sweep
	constexpr float MachineGunHighZ = 150.f; // crouch under this sweep
}

ATankBoss::ATankBoss()
{
	PrimaryActorTick.bCanEverTick = true;

	// A controller only so damage from the tank counts as Enemy fire (no friendly fire on its own Conscripts).
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	RootComponent = Base;

	// Hull and tracks behave like level geometry (WorldStatic): they stop bullets and Kade, and Kade can stand on them.
	auto MakeSolid = [](UStaticMeshComponent* Mesh)
	{
		Mesh->SetCollisionProfileName(TEXT("BlockAll"));
		Mesh->SetCollisionObjectType(ECC_WorldStatic);
	};

	Tracks = IronMarch::CreateShape(this, TEXT("Tracks"), EIronShape::Cube, Base, FVector(0.f, 0.f, 35.f),  FVector(7.6f, 2.6f, 0.7f));
	Hull   = IronMarch::CreateShape(this, TEXT("Hull"),   EIronShape::Cube, Base, FVector(0.f, 0.f, 125.f), FVector(7.f, 2.4f, 1.5f));
	Turret = IronMarch::CreateShape(this, TEXT("Turret"), EIronShape::Cube, Base, FVector(-50.f, 0.f, 250.f), FVector(3.f, 2.f, 1.f));
	MakeSolid(Tracks);
	MakeSolid(Hull);
	MakeSolid(Turret);

	// The barrel is just for show (no collision); it grows forward from the pivot, which turns to aim.
	CannonPivot = CreateDefaultSubobject<USceneComponent>(TEXT("CannonPivot"));
	CannonPivot->SetupAttachment(Base);
	CannonPivot->SetRelativeLocation(CannonPivotLocation);
	CannonBarrel = IronMarch::CreateShape(this, TEXT("CannonBarrel"), EIronShape::Cube, CannonPivot, FVector(CannonLength * 0.5f, 0.f, 0.f), FVector(CannonLength / 100.f, 0.32f, 0.32f));

	HatchLid = IronMarch::CreateShape(this, TEXT("HatchLid"), EIronShape::Cube,   Base, FVector(-50.f, 0.f, 305.f), FVector(0.9f, 0.9f, 0.1f));
	WrenHead = IronMarch::CreateShape(this, TEXT("WrenHead"), EIronShape::Sphere, Base, FVector(-50.f, 0.f, 365.f), FVector(0.42f));
	WrenCap  = IronMarch::CreateShape(this, TEXT("WrenCap"),  EIronShape::Cube,   Base, FVector(-50.f, 0.f, 390.f), FVector(0.46f, 0.46f, 0.12f));
	WrenHead->SetVisibility(false);
	WrenCap->SetVisibility(false);

	MachineGun = IronMarch::CreateShape(this, TEXT("MachineGun"), EIronShape::Cube, Base, FVector(HullFrontX - 25.f, 0.f, 120.f), FVector(0.6f, 0.16f, 0.16f));

	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	Health->Team = EIronTeam::Enemy;
	Health->MaxHealth = 100000.f; // never hurt directly: only the weak points can be damaged

	ProjectileClass = AIronProjectile::StaticClass();
	ExplosionClass = AIronExplosion::StaticClass();
	ReinforcementClass = AConscriptCharacter::StaticClass();
	ReinforcementPoints = { FVector(-2400.f, 0.f, 150.f), FVector(-1500.f, 0.f, 900.f) };
}

void ATankBoss::BeginPlay()
{
	Super::BeginPlay();
	StartLocation = GetActorLocation();

	IronMarch::Paint(Hull, TankGreen);
	IronMarch::Paint(Turret, TankGreen);
	IronMarch::Paint(Tracks, TankDark);
	IronMarch::Paint(CannonBarrel, TankDark);
	IronMarch::Paint(HatchLid, TankDark);
	IronMarch::Paint(MachineGun, TankDark);
	IronMarch::Paint(WrenHead, FLinearColor(0.75f, 0.52f, 0.38f));
	IronMarch::Paint(WrenCap, FLinearColor(0.12f, 0.14f, 0.1f));

	// Weak points: separate little actors riding on the tank (see ATankWeakPoint for why).
	// Spawned "deferred" so Setup() sets their health BEFORE their BeginPlay fills it up.
	auto SpawnWeakPoint = [this](const FVector& LocalCenter, const FVector& HalfSize, float MaxHealth, const FLinearColor& Color)
	{
		const FTransform SpawnTransform(GetActorTransform().TransformPosition(LocalCenter));
		ATankWeakPoint* Point = GetWorld()->SpawnActorDeferred<ATankWeakPoint>(ATankWeakPoint::StaticClass(), SpawnTransform, this,
			nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Point->Setup(HalfSize, MaxHealth, Color);
		Point->FinishSpawning(SpawnTransform);
		Point->AttachToComponent(Base, FAttachmentTransformRules::KeepWorldTransform);
		return Point;
	};

	// The front drive wheel sits low and sticks out past the hull: crouch-shoot it.
	TreadsPoint = SpawnWeakPoint(FVector(-390.f, 0.f, 45.f), FVector(30.f, 110.f, 45.f), TreadsHealth, FLinearColor(1.f, 0.75f, 0.f));
	TreadsPoint->GetHealth()->OnDeath.AddDynamic(this, &ATankBoss::HandleTreadsDestroyed);

	// The hatch on the turret roof: only reachable by standing on the hull.
	HatchPoint = SpawnWeakPoint(FVector(-50.f, 0.f, 322.f), FVector(45.f, 45.f, 22.f), HatchHealth, FLinearColor(1.f, 0.3f, 0.1f));
	HatchPoint->SetExposed(false);
	HatchPoint->GetHealth()->OnDeath.AddDynamic(this, &ATankBoss::HandleHatchDestroyed);

	// The treads weak point is only shootable once the fight starts.
	TreadsPoint->SetExposed(false);
	AimCannonAt(GetActorLocation() + FVector(-1000.f, 0.f, 150.f));
}

ATankBoss* ATankBoss::FindActiveBoss(const UWorld* World)
{
	for (TActorIterator<ATankBoss> It(World); It; ++It)
	{
		if (It->IsFighting())
		{
			return *It;
		}
	}
	return nullptr;
}

float ATankBoss::GetBossHealthPercent() const
{
	if (Phase == EPhase::Treads && TreadsPoint)
	{
		return 0.5f + 0.5f * TreadsPoint->GetHealth()->GetHealthPercent();
	}
	if (Phase == EPhase::Hatch && HatchPoint)
	{
		return 0.5f * HatchPoint->GetHealth()->GetHealthPercent();
	}
	return Phase == EPhase::Dormant ? 1.f : 0.f;
}

// =============================================================================
// Every frame
// =============================================================================

void ATankBoss::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	switch (Phase)
	{
	case EPhase::Dormant:
		if (const APawn* Kade = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			if (GetActorLocation().X - Kade->GetActorLocation().X < ActivationDistance)
			{
				StartFight();
			}
		}
		break;

	case EPhase::Treads:    TickTreadsPhase(DeltaSeconds); break;
	case EPhase::Hatch:     TickHatchPhase(DeltaSeconds);  break;
	case EPhase::Destroyed: TickDestroyed(DeltaSeconds);   break;
	}
}

void ATankBoss::StartFight()
{
	Phase = EPhase::Treads;
	Attack = EAttack::Rest;
	AttackTimer = 1.5f; // a breath before the first shell
	TreadsPoint->SetExposed(true);

	if (AKadeCharacter* Kade = Cast<AKadeCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		const float X = GetActorLocation().X;
		Kade->SetArenaLimits(X + ArenaLeft, X + HullBackX);
		Kade->SetCameraDistanceOverride(ArenaCameraDistance); // pull back so the whole tank is on screen
	}
	AIronMarchHUD::ShowToast(this, BossName + TEXT("  -  SHOOT THE TREADS (CROUCH!)"), 3.f);
}

// --- Phase 1: cannon --------------------------------------------------------------

void ATankBoss::TickTreadsPhase(float DeltaSeconds)
{
	AKadeCharacter* Kade = Cast<AKadeCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Kade || Kade->IsDead())
	{
		SetGlow(CannonBarrel, false);
		return;
	}

	// No hiding on top of the tank in phase 1: it lurches and throws Kade off.
	OnHullTime = IsKadeOnHull() ? OnHullTime + DeltaSeconds : 0.f;
	if (OnHullTime > 1.f)
	{
		OnHullTime = 0.f;
		Kade->LaunchCharacter(FVector(-1100.f, 0.f, 550.f), true, true);
		AIronExplosion::SpawnEffect(GetWorld(), GetActorTransform().TransformPosition(FVector(HullFrontX, 0.f, 20.f)), 120.f, FLinearColor(0.5f, 0.45f, 0.4f), 0.3f);
	}

	AttackTimer -= DeltaSeconds;
	const FVector KadeChest = Kade->GetActorLocation() + FVector(0.f, 0.f, 30.f);

	if (Attack == EAttack::Rest)
	{
		AimCannonAt(KadeChest);
		if (AttackTimer <= 0.f)
		{
			Attack = EAttack::CannonWarn;
			AttackTimer = CannonWarnTime;
			SetGlow(CannonBarrel, true);
		}
	}
	else if (Attack == EAttack::CannonWarn)
	{
		// Track Kade until the last moment, then hold still: that is the cue to move.
		if (AttackTimer > CannonLockTime)
		{
			AimCannonAt(KadeChest);
		}
		if (AttackTimer <= 0.f)
		{
			FireCannon();
			SetGlow(CannonBarrel, false);
			Attack = EAttack::Rest;
			AttackTimer = CannonCooldown;
		}
	}
}

void ATankBoss::AimCannonAt(const FVector& Target)
{
	// Free aim (not 8-way): it's a tank. Limit how far it can tip up or down.
	FVector Direction = (Target - CannonPivot->GetComponentLocation()).GetSafeNormal();
	FRotator Rotation = Direction.Rotation();
	Rotation.Pitch = FMath::Clamp(Rotation.Pitch, -35.f, 30.f);
	Rotation.Yaw = 180.f; // always pointing left, toward the arena
	CannonPivot->SetWorldRotation(Rotation);
	CannonAim = Rotation.Vector();
}

void ATankBoss::FireCannon()
{
	const FVector Muzzle = CannonPivot->GetComponentLocation() + CannonAim * (CannonLength + 20.f);
	if (AIronProjectile* Shell = AIronProjectile::Fire(this, Muzzle, CannonAim, 0.f, ShellSpeed, 4.f, ShellOrange, ProjectileClass))
	{
		Shell->MakeExplosive(ShellDamage, ShellRadius, ExplosionClass);
		Shell->SetLifeSpan(4.f);
	}
	if (!IronMarch::SpawnMuzzleFlash(this, CannonMuzzleFlash, Muzzle, CannonAim, CannonMuzzleFlashScale))
	{
		AIronExplosion::SpawnEffect(GetWorld(), Muzzle, 90.f, ShellOrange, 0.12f); // muzzle blast
	}
}

void ATankBoss::HandleTreadsDestroyed(AController* Killer)
{
	// Phase 2: the tread is wrecked, the hatch opens and Wren shows himself.
	Phase = EPhase::Hatch;
	Attack = EAttack::Rest;
	AttackTimer = 2.f;
	ReinforcementTimer = 3.f;
	PistolTimer = PistolInterval;
	SetGlow(CannonBarrel, false);

	AIronExplosion::Explode(GetWorld(), TreadsPoint->GetActorLocation(), 0.f, 250.f, this, nullptr, ExplosionClass);
	TreadsPoint->SetExposed(false);

	HatchLid->SetRelativeLocation(FVector(5.f, 0.f, 350.f));
	HatchLid->SetRelativeRotation(FRotator(80.f, 0.f, 0.f)); // flipped up
	WrenHead->SetVisibility(true);
	WrenCap->SetVisibility(true);
	HatchPoint->SetExposed(true);

	AIronMarchHUD::ShowToast(this, TEXT("WREN IS EXPOSED  -  GET ON THE TANK, SHOOT THE HATCH"), 3.f);
}

// --- Phase 2: machine-gun sweeps, Wren's pistol, reinforcements ---------------------

void ATankBoss::TickHatchPhase(float DeltaSeconds)
{
	AKadeCharacter* Kade = Cast<AKadeCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Kade || Kade->IsDead())
	{
		SetGlow(MachineGun, false);
		SetGlow(CannonBarrel, false);
		return;
	}
	const FVector KadeChest = Kade->GetActorLocation() + FVector(0.f, 0.f, 30.f);

	// Reinforcements run in every few seconds, up to a limit.
	ReinforcementTimer -= DeltaSeconds;
	if (ReinforcementTimer <= 0.f)
	{
		ReinforcementTimer = ReinforcementInterval;
		if (AliveReinforcements < MaxReinforcements)
		{
			SpawnReinforcement();
		}
	}

	// Wren fires his pistol when Kade comes close (e.g. climbs onto the hull).
	PistolTimer -= DeltaSeconds;
	if (PistolTimer <= 0.f && FVector::Dist(KadeChest, WrenHead->GetComponentLocation()) < PistolRange)
	{
		PistolTimer = PistolInterval;
		FireWrenPistol();
	}

	// Attacks: mostly machine-gun sweeps, with a cannon shell every third attack.
	AttackTimer -= DeltaSeconds;
	switch (Attack)
	{
	case EAttack::Rest:
		AimCannonAt(KadeChest);
		if (AttackTimer <= 0.f)
		{
			if (AttacksSinceSweep >= 2)
			{
				Attack = EAttack::CannonWarn;
				AttackTimer = CannonWarnTime;
				SetGlow(CannonBarrel, true);
				AttacksSinceSweep = 0;
			}
			else
			{
				// Pick a height and move the gun there first, so the player can read it:
				// gun high = crouch, gun low = jump.
				bSweepHigh = FMath::RandBool();
				Attack = EAttack::SweepWarn;
				AttackTimer = SweepWarnTime;
				MachineGun->SetRelativeLocation(FVector(HullFrontX - 25.f, 0.f, bSweepHigh ? MachineGunHighZ : MachineGunLowZ));
				SetGlow(MachineGun, true);
				++AttacksSinceSweep;
			}
		}
		break;

	case EAttack::CannonWarn:
		if (AttackTimer > CannonLockTime)
		{
			AimCannonAt(KadeChest);
		}
		if (AttackTimer <= 0.f)
		{
			FireCannon();
			SetGlow(CannonBarrel, false);
			Attack = EAttack::Rest;
			AttackTimer = CannonCooldown;
		}
		break;

	case EAttack::SweepWarn:
		if (AttackTimer <= 0.f)
		{
			Attack = EAttack::Sweep;
			AttackTimer = SweepDuration;
			SweepShotTimer = 0.f;
		}
		break;

	case EAttack::Sweep:
		SweepShotTimer -= DeltaSeconds;
		if (SweepShotTimer <= 0.f)
		{
			SweepShotTimer = SweepShotInterval;
			FireSweepBullet();
		}
		if (AttackTimer <= 0.f)
		{
			SetGlow(MachineGun, false);
			Attack = EAttack::Rest;
			AttackTimer = 1.2f;
		}
		break;
	}
}

void ATankBoss::FireSweepBullet()
{
	// A flat stream at one height, straight down the arena.
	const FVector Muzzle = MachineGun->GetComponentLocation() + FVector(-40.f, 0.f, 0.f);
	AIronProjectile::Fire(this, Muzzle, FVector(-1.f, 0.f, 0.f), SweepBulletDamage, 2100.f, 1.4f, FLinearColor(1.f, 0.25f, 0.f), ProjectileClass);
	IronMarch::SpawnMuzzleFlash(this, GunMuzzleFlash, Muzzle, FVector(-1.f, 0.f, 0.f));
}

void ATankBoss::FireWrenPistol()
{
	const APawn* Kade = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Kade)
	{
		return;
	}
	const FVector Start = WrenHead->GetComponentLocation() + FVector(-30.f, 0.f, -10.f);
	const FVector Direction = (Kade->GetActorLocation() + FVector(0.f, 0.f, 30.f) - Start).GetSafeNormal();
	AIronProjectile::Fire(this, Start, Direction, 8.f, 1500.f, 1.3f, FLinearColor(1.f, 0.25f, 0.f), ProjectileClass);
	IronMarch::SpawnMuzzleFlash(this, GunMuzzleFlash, Start, Direction, 0.7f);
}

void ATankBoss::SpawnReinforcement()
{
	if (!ReinforcementClass || ReinforcementPoints.Num() == 0)
	{
		return;
	}
	const FVector Location = GetActorTransform().TransformPosition(ReinforcementPoints[NextReinforcementPoint % ReinforcementPoints.Num()]);
	++NextReinforcementPoint;

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	if (AConscriptCharacter* Soldier = GetWorld()->SpawnActor<AConscriptCharacter>(ReinforcementClass, Location, FRotator::ZeroRotator, Params))
	{
		Soldier->GetHealth()->OnDeath.AddDynamic(this, &ATankBoss::HandleReinforcementDeath);
		++AliveReinforcements;
	}
}

void ATankBoss::HandleReinforcementDeath(AController* Killer)
{
	AliveReinforcements = FMath::Max(AliveReinforcements - 1, 0);
}

bool ATankBoss::IsKadeOnHull() const
{
	const APawn* Kade = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Kade)
	{
		return false;
	}
	const FVector Local = GetActorTransform().InverseTransformPosition(Kade->GetActorLocation());
	return Local.X > HullFrontX - 40.f && Local.X < HullBackX + 40.f && Local.Z > HullTopZ + 60.f;
}

void ATankBoss::SetGlow(UStaticMeshComponent* Part, bool bWarning)
{
	IronMarch::Paint(Part, bWarning ? TankWarning : TankDark);
}

// --- Defeat -----------------------------------------------------------------------

void ATankBoss::HandleHatchDestroyed(AController* Killer)
{
	Phase = EPhase::Destroyed;
	DestroyedTime = 0.f;
	NextWreckBlast = 0.f;
	SetGlow(MachineGun, false);
	SetGlow(CannonBarrel, false);
	HatchPoint->SetExposed(false);

	if (AKadeCharacter* Kade = Cast<AKadeCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Kade->ClearArenaLimits();
		Kade->SetCameraDistanceOverride(0.f);
	}
	AIronMarchHUD::ShowToast(this, TEXT("WREN GOES DOWN WITH HIS TANK"), 4.f);
}

void ATankBoss::TickDestroyed(float DeltaSeconds)
{
	DestroyedTime += DeltaSeconds;

	// 2.5 s of explosions all over the hull (effects only: the fight is over)...
	if (DestroyedTime < 2.5f && DestroyedTime >= NextWreckBlast)
	{
		NextWreckBlast = DestroyedTime + 0.25f;
		const FVector Local(FMath::FRandRange(HullFrontX, HullBackX), 0.f, FMath::FRandRange(60.f, 320.f));
		AIronExplosion::SpawnFireball(GetWorld(), GetActorTransform().TransformPosition(Local), FMath::FRandRange(150.f, 280.f), ExplosionClass);
	}

	// ...then the burnt-out wreck sinks into the dock and stops blocking the way to the ship.
	if (DestroyedTime >= 2.5f)
	{
		Hull->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Tracks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Turret->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		IronMarch::Paint(Hull, TankDark);
		IronMarch::Paint(Turret, TankDark);
		WrenHead->SetVisibility(false);
		WrenCap->SetVisibility(false);

		const float Sink = FMath::Clamp((DestroyedTime - 2.5f) / 3.f, 0.f, 1.f);
		SetActorLocation(StartLocation - FVector(0.f, 0.f, 450.f * Sink));
		if (Sink >= 1.f)
		{
			SetActorTickEnabled(false);
		}
	}
}
