#include "StrandDuel.h"
#include "StrandSiege.h"

namespace Strand
{
namespace
{
float Round(float A) { return std::atan2(std::sin(A), std::cos(A)); }
float Ease(float T) { T = std::clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
constexpr float BodyHalf = .30f, FriendHalf = .17f;
constexpr float Loaded = .30f, Through = .60f;      // where the wind-up and the cut end in the clips. A blow lands at .48
}

EStroke FDuel::Reads(int Move)
{
	switch (Move)
	{
	case 0: case 8: return EStroke::Overhead;
	case 2: case 6: return EStroke::Thrust;
	case 7: return EStroke::None;
	default: return EStroke::Slash;
	}
}
int FDuel::Clip() const
{
	switch (Stroke)
	{
	case EStroke::Overhead: return bHeavy ? 8 : 0;
	case EStroke::Thrust: return bHeavy ? 6 : 2;
	case EStroke::Kick: return 7;
	default: return bFromLeft ? 5 : 1;
	}
}

FDuel::FDuel(FBattle& InBattle, FFighter& InFighter, uint32_t Seed) : B(InBattle), F(InFighter), Rand(Seed), Inner(InBattle.OnPlayerHit)
{
	Was = F.Pos; YawWas = F.LookYaw;
	B.OnPlayerHit = [this](float Damage, float DirX, float DirZ) { return Taken(Damage, DirX, DirZ); };
}
FDuel::~FDuel() { B.OnPlayerHit = Inner; }

void FDuel::Drop()
{
	if (Phase != EDuelPhase::Idle) F.Attack = 0.f;
	Phase = EDuelPhase::Idle; Stroke = Wanted = EStroke::None; Eyes.clear(); Met.clear();
	T = Pause = Buffer = Broken = Riposte = Flow = 0.f; bPending = false;
}
bool FDuel::Spend(float Cost)
{
	const bool bEnough = F.Stamina >= Cost;
	F.Stamina = std::max(0.f, F.Stamina - Cost); StaminaWas = F.Stamina; Rest = Tuning.Rest;
	return bEnough;
}
void FDuel::Finish(float Seconds) { Phase = EDuelPhase::Recover; T = 0.f; Over = Seconds * (bLastHeavy ? HeavyRecovery : 1.f); Pause = 0.f; Eyes.clear(); }

void FDuel::Start(EStroke What)
{
	const FStrokeSpec& S = Spec(What);
	Stroke = What; Phase = EDuelPhase::Windup; T = Age = 0.f; bBegan = true;
	bHeavy = bChanged = bStopped = bShown = bReached = false; Energy = 1.f; Met.clear();
	bBonus = Riposte > 0.f; bFromGuard = SinceGuard <= Tuning.FromGuard; Flow = 0.f;
	bTired = !Spend(S.Cost) || F.Stamina < Tuning.Tired;
	Wind = S.Quick * std::clamp(F.Hero.Swing / .5f, .92f, 1.15f) * (bTired ? Tuning.TiredSlow : 1.f) * (bBonus ? Tuning.RiposteQuick : 1.f);
	bFromLeft = !bFromLeft; Riposte = 0.f; Guesses.clear();
	Show();
}

FHeroInput FDuel::Before(float Dt, FHeroInput In, FDuelInput Ask, bool bOnFoot)
{
	bFeinted = bCountered = bBroke = bClanged = bOpened = bBegan = false;
	const bool bPress = In.bAttack && !bWasAttack; bWasAttack = In.bAttack;
	bFoot = bOnFoot && Fights() && !F.IsDown();
	if (!bFoot) { Drop(); return In; }
	if (bPress && Ask.Press == EStroke::None) Ask.Press = Ask.bAlt ? EStroke::Overhead : EStroke::Slash;
	bHolding = Ask.bHeld || In.bAttack;
	Broken = std::max(0.f, Broken - Dt); Riposte = std::max(0.f, Riposte - Dt); Flow = std::max(0.f, Flow - Dt);
	FlinchFor = std::max(0.f, FlinchFor - Dt); Rest = std::max(0.f, Rest - Dt); Buffer = std::max(0.f, Buffer - Dt);
	for (float& H : Habit) H = std::max(0.f, H - Tuning.HabitFade * Dt);
	const bool bGuardPress = In.bGuard && !bWasGuard; bWasGuard = In.bGuard;
	if (Broken > 0.f) { In.bGuard = In.bDodge = In.bRun = false; Ask.Press = EStroke::None; Buffer = 0.f; }
	if (Phase == EDuelPhase::Windup && T < Wind * Tuning.FeintBy + (bHolding ? .12f : 0.f))
	{
		if (bGuardPress && F.Stamina > Tuning.FeintCost)
		{      // pulled: whoever believed it has his guard up for nothing
			Spend(Tuning.FeintCost); Phase = EDuelPhase::Idle; F.Attack = 0.f; Stroke = EStroke::None; Eyes.clear(); bFeinted = true; ++Feints; Ask.Press = EStroke::None;
		}
		else if (Ask.Press != EStroke::None && Ask.Press != EStroke::Kick && Ask.Press != Stroke && Stroke != EStroke::Kick && !bChanged && F.Stamina > Tuning.MorphCost)
		{      // changed for another in mid-air, once. The men who saw the first still answer the first
			Spend(Tuning.MorphCost); const float Done = T / Wind; Stroke = Ask.Press; bChanged = true; Ask.Press = EStroke::None;
			Wind = Spec(Stroke).Quick * std::clamp(F.Hero.Swing / .5f, .92f, 1.15f) * (bTired ? Tuning.TiredSlow : 1.f); T = std::min(Done, .45f) * Wind; ++Feints; bFeinted = true;
			for (FEye& E : Eyes) if (E.Skill > Tuning.Veteran && Rand.Next() < .5f) E.What = Stroke;      // half the practised men are not fooled
		}
	}
	if (Ask.Press != EStroke::None) { Wanted = Ask.Press; Buffer = .20f; }
	SinceGuard = F.Guard > .35f && In.bGuard && Phase == EDuelPhase::Idle ? 0.f : SinceGuard + Dt;
	if (Phase == EDuelPhase::Idle && Buffer > 0.f && Broken <= 0.f && F.Dodging() <= 0.f && F.Stamina > .04f) { Buffer = 0.f; Start(Wanted); }

	if (Phase == EDuelPhase::Release || (Phase == EDuelPhase::Recover && bLastHeavy)) In.LookYaw = std::clamp(In.LookYaw, -Tuning.TurnRate * Dt, Tuning.TurnRate * Dt);
	if (Phase == EDuelPhase::Release && Stroke != EStroke::Kick && In.Forward > -.1f) In.Forward = std::max(In.Forward, .8f);      // the step that goes with the blow
	In.bAttack = false;
	// While he swings, FFighter has to know that his hands are full, but not reach the points where it would strike by itself. From the
	// moment the weapon is through it is told so, because the saddle looks for that to decide whether a horse was struck.
	F.StrikeBrake = 0.f;
	F.Attack = Phase == EDuelPhase::Idle ? 0.f : bReached && Stroke != EStroke::Kick ? .5f : .001f;
	bGuarded = In.bGuard && Phase == EDuelPhase::Idle;
	Was = F.Pos; YawWas = F.LookYaw; StaminaWas = F.Stamina;
	return In;
}

void FDuel::After(float Dt, FDragon& EnemyDragon)
{
	if (!bFoot) return;
	if (F.IsDown()) { Drop(); return; }
	// Running and dodging are paid for as before. What changes is that wind comes back only when he stops spending it.
	if (F.Dodging() > .9f && F.Stamina < StaminaWas) Rest = std::max(Rest, .35f);
	if (Rest > 0.f || bGuarded || Phase == EDuelPhase::Windup || Phase == EDuelPhase::Release) F.Stamina = std::min(F.Stamina, StaminaWas);
	if (bPending) { F.bBlocked = true; bPending = false; }
	Drags(); Cover(Dt);
	float Left = Dt;
	if (Phase == EDuelPhase::Idle) { F.Attack = 0.f; Read(Dt); return; }
	Age += Dt;
	while (Left > 1e-6f && Phase != EDuelPhase::Idle)
	{
		const float K0 = 1.f - Left / Dt;
		if (Phase == EDuelPhase::Windup)
		{
			const FStrokeSpec& S = Spec(Stroke);
			const float Full = Wind * S.Heavy / S.Quick;
			// Held past a tap, it gathers weight until it is full, and then has to go.
			const bool bGather = bHolding && !bTired && Stroke != EStroke::Kick;
			const float End = T < Wind ? Wind : bGather ? Full : T;
			const float Step = std::clamp(End - T, 0.f, Left);
			T += Step; Left -= Step;
			if (bGather && !bShown && T > Wind + .05f) { bShown = true; Show(); }      // now they can all see that it will be a heavy one
			if (T >= Full - 1e-4f && bGather) bHeavy = true;
			if (T >= Wind - 1e-4f && (!bGather || bHeavy))
			{
				if (bHeavy) Spend(S.HeavyCost - S.Cost);
				Phase = EDuelPhase::Release; T = 0.f; bLastHeavy = bHeavy;
				Habit[size_t(Stroke)] = std::min(1.f, Habit[size_t(Stroke)] + Tuning.Habit); for (size_t I = 1; I < 5; ++I) if (I != size_t(Stroke)) Habit[I] *= .7f;
			}
		}
		else if (Phase == EDuelPhase::Release)
		{
			const float Long = Spec(Stroke).Release;
			if (Pause > 0.f) { const float Step = std::min(Pause, Left); Pause -= Step; Left -= Step; continue; }
			const float Step = std::min({Long - T, Left, .006f});
			const float U0 = T / Long; T += Step; Left -= Step;
			const float U1 = std::min(1.f, T / Long);
			if (U0 < .5f && U1 >= .5f)
			{
				bReached = true;
				if (Stroke != EStroke::Kick && std::hypot(EnemyDragon.Pos.X - F.Pos.X, EnemyDragon.Pos.Z - F.Pos.Z) < 8.5f && EnemyDragon.Pos.Y - F.Pos.Y < 7.f) EnemyDragon.Harm(bHeavy ? 10.f : 6.f);
			}
			Sweep(U0, U1, K0, 1.f - Left / Dt);
			if (Phase == EDuelPhase::Release && (bStopped || T >= Long - 1e-5f))
			{
				const FStrokeSpec& S = Spec(Stroke);
				if (Met.empty() && !bClanged && Stroke != EStroke::Kick && F.Hero.Side == Attacker)
					B.Batter(F.Pos.X + std::sin(F.LookYaw) * 1.4f, F.Pos.Z + std::cos(F.LookYaw) * 1.4f, 1.2f, 26.f * F.Hero.Damage * (bHeavy ? S.HeavyDamage : S.Damage));
				Finish(Met.empty() ? S.Miss * (bHeavy ? 1.5f : 1.f) : S.Hit);
			}
		}
		else
		{
			const float Step = std::min(Over - T, Left); T += Step; Left -= Step;
			if (T >= Over - 1e-5f) { Phase = EDuelPhase::Idle; F.Attack = 0.f; Stroke = EStroke::None; break; }
		}
	}
	if (Phase != EDuelPhase::Idle)
	{
		F.Attack = std::clamp(Pose(), .001f, .999f);
		F.Combo = Stroke == EStroke::Overhead ? 2 : Stroke == EStroke::Slash && bFromLeft ? 1 : 0;      // the three cuts drawn in first person
	}
	Read(Dt);
}

float FDuel::Pose() const
{
	if (Phase == EDuelPhase::Windup)
	{
		const FStrokeSpec& S = Spec(Stroke); const float Full = Wind * S.Heavy / S.Quick;
		return T <= Wind ? .25f * T / Wind : .25f + (Loaded - .25f) * Ease((T - Wind) / std::max(.01f, Full - Wind));
	}
	// A light blow leaves from a shorter backswing.
	const float From = bHeavy ? Loaded : .25f;
	if (Phase == EDuelPhase::Release) return From + (Through - From) * T / Spec(Stroke).Release;
	return Through + (1.f - Through) * T / std::max(.01f, Over);
}

// ---------------------------------------------------------------- the weapon in flight
float FDuel::Wall(const FVec& At, float Way, float Reach) const
{
	const float S = std::sin(Way), C = std::cos(Way);
	float Enter = 1.f, Least = 1.f;
	if (B.Story) { if (B.Story->Block({At.X, At.Y + 1.2f, At.Z}, {At.X + S * Reach, At.Y + 1.2f, At.Z + C * Reach}, Enter)) Least = Enter; }
	if (Town::Near(At.X, At.Z) && Town::Blocks(At.X, At.Y + 1.2f, At.Z, S * Reach, 0.f, C * Reach, B.Open(), Enter)) Least = std::min(Least, Enter);
	if (std::abs(At.X) < 5.4f + Reach) for (float Q = .4f; Q < Reach; Q += .2f) { float X = At.X + S * Q, Z = At.Z + C * Q; if (PierPush(X, Z, .01f)) { Least = std::min(Least, Q / Reach); break; } }
	return Least * Reach;
}
void FDuel::Sweep(float U0, float U1, float K0, float K1)
{
	const float K = .5f * (K0 + K1), Yaw = YawWas + Round(F.LookYaw - YawWas) * K;
	const FVec At = Was + (F.Pos - Was) * K;
	const float Reach = Spec(Stroke).Reach;
	if (Stroke == EStroke::Slash)
	{      // the edge goes across, and turning with it brings it there sooner
		const float Half = std::min(F.Hero.ArcHalf, 1.2f) * (F.Hero.Kind == EHeroKind::Spear ? 2.1f : 1.f) * (bHeavy ? 1.1f : Tuning.LightArc), Side = bFromLeft ? 1.f : -1.f;
		const float A = Side * Half * (1.f - 2.f * Ease(U1));
		Touch(At, Yaw + A, Reach, 0.f, true);
	}
	else if (Stroke == EStroke::Thrust)
	{
		const float Out = .55f + (Reach - .55f) * Ease(U1 / .8f);
		Touch(At, Yaw, Out, .24f, true);
	}
	else if (U0 < .5f && U1 >= .5f) Touch(At, Yaw, Reach, Stroke == EStroke::Kick ? .30f : .26f, true);
}
// Everything a straight weapon reaches from a point along one heading, nearest first. Wide is half the width of its path. True if it was stopped.
bool FDuel::Touch(const FVec& At, float Way, float Reach, float Wide, bool bWall)
{
	const float S = std::sin(Way), C = std::cos(Way), Limit = bWall ? Wall(At, Way, Reach) : Reach;
	struct FBody { int Who; float Far; bool bFriend; };
	std::vector<FBody> Found;
	const bool bCross = Stroke == EStroke::Slash;
	B.Near(At.X, At.Z, Reach + .25f, [&](int K, float)
	{
		if (K == B.Player) return;
		const float DX = B.X[K] - At.X, DZ = B.Z[K] - At.Z, L = std::hypot(DX, DZ);
		const float Along = DX * S + DZ * C, Across = std::abs(DX * C - DZ * S);
		const bool bFriend = B.Side[K] == F.Hero.Side;
		if (std::abs(B.Y[K] - At.Y) > 1.6f || L > Reach || Along < (bFriend ? .3f : .05f)) return;
		// A friend at arm's length is in the way of a broad cut only where the blade is, and he leans aside from a point.
		if (Across > (bFriend ? FriendHalf : (bCross ? BodyHalf : std::max(Wide, .12f) + .08f))) return;
		if (bFriend && (B.Act[K] == EAct::Down || (bCross && L > 1.3f))) return;
		if (!bFriend && B.Story && !B.Story->CanHit(B.Player, K)) return;
		if (std::find(Met.begin(), Met.end(), K) != Met.end()) return;
		Found.push_back({K, Along, bFriend});
	});
	// Men on their feet are in front of men on the ground.
	std::sort(Found.begin(), Found.end(), [&](const FBody& L, const FBody& R) { return L.Far + (B.Act[L.Who] == EAct::Down ? .8f : 0.f) < R.Far + (B.Act[R.Who] == EAct::Down ? .8f : 0.f); });
	for (const FBody& Body : Found)
	{
		if (bStopped || Phase != EDuelPhase::Release || Body.Far - BodyHalf > Limit) break;
		if (Body.bFriend) { bStopped = true; return true; }      // caught on a friend's shield. He is not hurt, and the blow is lost
		Land(Body.Who, At);
	}
	if (!bStopped && Phase == EDuelPhase::Release && Limit < Reach * .82f && Stroke != EStroke::Kick)
	{      // stone, timber or a doorpost
		bStopped = bClanged = true; F.Shake = std::max(F.Shake, .16f); F.GuardRecoil = std::max(F.GuardRecoil, .5f);
		B.Events.push_back({EEvent::Blow, At.X + S * Limit, At.Y + 1.2f, At.Z + C * Limit, S, 0, C, F.Hero.Side, false, B.Player, EMet::Weapon, bHeavy ? .9f : .6f});
	}
	return bStopped;
}
void FDuel::Land(int K, const FVec& At)
{
	const FStrokeSpec& S = Spec(Stroke);
	const float DX = B.X[K] - At.X, DZ = B.Z[K] - At.Z, L = std::max(.05f, std::hypot(DX, DZ)), A = DX / L, C = DZ / L;
	const float Facing = -(A * std::sin(B.Yaw[K]) + C * std::cos(B.Yaw[K]));
	const bool bParry = B.Act[K] == EAct::Parry && Facing > .3f && B.ActT[K] > .14f && B.ActT[K] < .79f && B.Arm[K] != Bow;
	float Damage = F.Hero.Damage * (bHeavy ? S.HeavyDamage : S.Damage) * Energy * (bTired ? Tuning.TiredShare : 1.f) * (bBonus ? Tuning.OpenShare : 1.f);
	float Push = bHeavy ? 4.4f : 2.8f;
	Met.push_back(K);
	if (F.Hero.Kind == EHeroKind::Spear && Stroke == EStroke::Thrust && L < Tuning.TooNear) Damage *= Tuning.TooNearShare;
	if (Facing < -.3f) Damage *= Tuning.BackShare;
	else
	{
		const bool bShaken = std::any_of(Shaken.begin(), Shaken.end(), [K](const FShaken& M) { return M.Who == K; });
		if (B.Act[K] == EAct::Stagger && !bShaken) Damage *= Tuning.StaggerShare;
		else if (!bHeavy && !bBonus && Facing > .3f && B.Act[K] != EAct::Down) Damage *= Tuning.FrontShare;
	}
	// A man who has begun his own blow goes through with it if all that touches him is a tapped cut. A heavy one, a kick or an early thrust stops him.
	const float Swung = B.ActT[K], Rate = B.ActRate[K], VX = B.VX[K], VZ = B.VZ[K]; const uint8_t Swing = B.Move[K];
	const bool bCommitted = B.Act[K] == EAct::Swing && Facing > .3f && !bHeavy && !bBonus && Stroke != EStroke::Kick && Swung > (Stroke == EStroke::Thrust ? .30f : .10f) && Swung < .5f;
	if (Stroke == EStroke::Kick)
	{
		Push = 2.6f;
		if (bParry) { B.Act[K] = EAct::Ready; bOpened = true; ++Opened; }
	}
	else if (bParry)
	{
		// He guards against the attack he thought he saw. Another one finds the way past, though it loses something on the shield's edge.
		for (const FGuess& G : Guesses) if (G.Who == K && G.What != Stroke) { B.Act[K] = EAct::Ready; if (!bHeavy) Damage *= .8f; bOpened = true; ++Opened; break; }
	}
	// FBattle::Arc does the wounding, so that armour, morale, sounds and the way he falls stay the game's own. From just in front of him,
	// and no wider than he is, it can find nobody else.
	const FHits H = B.Arc(B.X[K] - A * .42f, B.Z[K] - C * .42f, std::atan2(A, C), .62f, .3f, Damage, F.Hero.Side, Push);
	if (bCommitted && B.Dead[K] == 0.f && B.Act[K] == EAct::Stagger) { B.Act[K] = EAct::Swing; B.ActT[K] = Swung; B.ActRate[K] = Rate; B.Move[K] = Swing; B.VX[K] = VX; B.VZ[K] = VZ; }
	const bool bFirst = Met.size() == 1;
	if (bFirst) F.LastHits = {};
	F.LastHits.Struck += H.Struck; F.LastHits.Killed += H.Killed; F.LastHits.Caught |= H.Caught;
	F.bLanded |= H.Struck > 0;
	F.Shake = std::max(F.Shake, bHeavy ? .2f : .13f);
	Pause = H.Caught ? .07f : bHeavy ? .055f : .04f;
	if (H.Caught)
	{      // and the answer comes straight back, before another blow could
		if (B.Act[K] == EAct::Parry) B.ActT[K] = std::max(B.ActT[K], Tuning.Answer);
		Finish(S.Caught); return;
	}
	// A tapped blow to a man who faces it shakes him, but does not hold him there for the next: he is back sooner, and behind his guard.
	// After a heavy blow, a parry or a counter he is not, and that is the time to press him.
	if (!bHeavy && !bBonus && Stroke != EStroke::Kick && Facing > .3f && B.Dead[K] == 0.f && B.Act[K] == EAct::Stagger)
	{
		B.ActRate[K] *= Tuning.Recovers; Shaken.push_back({K, 1.2f});
	}
	Energy *= .58f;
	if (Stroke != EStroke::Slash || Met.size() >= (bHeavy ? 3u : 1u)) bStopped = true;
}

// ---------------------------------------------------------------- blows that come the other way
int FDuel::Striker(float DirX, float DirZ) const
{
	int Best = -1; float Least = 4.f;
	B.Near(F.Pos.X, F.Pos.Z, 3.4f, [&](int K, float D)
	{
		if (B.Side[K] == F.Hero.Side || B.Act[K] != EAct::Swing || B.Target[K] != B.Player || B.ActT[K] < .5f || B.ActT[K] > .62f || B.WasChecked(K)) return;
		const float L = std::max(.05f, std::sqrt(D)), Dot = -((B.X[K] - F.Pos.X) * DirX + (B.Z[K] - F.Pos.Z) * DirZ) / L;
		const float Score = 6.f * (1.f - Dot) + std::abs(B.ActT[K] - .5f);
		if (Dot > .9f && Score < Least) { Least = Score; Best = K; }
	});
	return Best;
}
EBlow FDuel::Taken(float Damage, float DirX, float DirZ)
{
	if (!bFoot || F.IsDown() || (DirX == 0.f && DirZ == 0.f)) return Inner(Damage, DirX, DirZ);
	const int K = Striker(DirX, DirZ);      // -1 for an arrow, a horse or a dragon's tail, which nothing here can answer
	const float Facing = -(DirX * std::sin(F.LookYaw) + DirZ * std::cos(F.LookYaw));
	if (K >= 0 && F.Dodging() <= .5f)
	{
		const EStroke Coming = Reads(B.Move[K]);
		if (Phase == EDuelPhase::Windup && bFromGuard && Age <= Tuning.CounterFor && Coming != EStroke::None && Coming == Stroke && Facing > .42f)
		{      // the same blow, sooner: his is beaten aside and this one goes straight in
			bCountered = bBonus = bPending = true; ++Counters; T = std::max(T, Wind * .8f);
			F.Stamina = std::min(1.f, F.Stamina + .08f); F.HitFrom = std::atan2(-DirX, -DirZ); F.GuardRecoil = .6f; F.Shake = std::max(F.Shake, .18f);
			return EBlow::Turned;
		}
		if (Flow > 0.f && bGuarded && Facing > .5f)
		{
			Flow = 0.f; Riposte = Tuning.Riposte; bPending = true; F.HitFrom = std::atan2(-DirX, -DirZ); F.GuardRecoil = .85f; F.Shake = std::max(F.Shake, .16f);
			return EBlow::Turned;
		}
	}
	if (Broken > 0.f || (Phase != EDuelPhase::Idle && Stroke == EStroke::Kick) || (Phase == EDuelPhase::Recover && bLastHeavy)) Damage *= Tuning.Exposed;
	const EBlow R = Inner(Damage, DirX, DirZ);
	if (R == EBlow::Turned) { Riposte = Tuning.Riposte; Flow = Tuning.Flow; }
	else if (R == EBlow::Blocked)
	{
		Riposte = std::max(Riposte, .25f);
		if (K >= 0)
		{
			const EStroke Coming = Reads(B.Move[K]);
			Spend(Tuning.BlockCost[Coming == EStroke::None ? 4 : int(Coming)]);
		}
		Rest = std::max(Rest, Tuning.Rest);
		if (F.Stamina <= .06f) { Broken = Tuning.Broken; Riposte = 0.f; F.GuardRecoil = 1.f; F.Shake = std::max(F.Shake, .4f); bBroke = true; ++Breaks; }
	}
	else if (R == EBlow::Landed && Phase == EDuelPhase::Windup && FlinchFor <= 0.f && !F.IsDown()) { FlinchFor = Tuning.Flinch; bLastHeavy = false; Finish(.2f); }
	return R;
}

// ---------------------------------------------------------------- what the enemies make of him
// The one place besides Land where a soldier's state is written from outside FBattle. It does what the private FBattle::Begin does.
void FDuel::Put(int I, EAct What, float Seconds, int Which) { B.Act[I] = What; B.ActT[I] = 0.f; B.ActRate[I] = 1.f / Seconds; B.Move[I] = uint8_t(Which); B.WantX[I] = B.WantZ[I] = 0.f; }
void FDuel::Show()
{
	Eyes.clear();
	if (Stroke == EStroke::Kick) return;      // too quick and too low to see coming
	const float S = std::sin(F.LookYaw), C = std::cos(F.LookYaw), Wide = Stroke == EStroke::Slash ? (bShown ? .35f : .7f) : .85f;
	B.Near(F.Pos.X, F.Pos.Z, Spec(Stroke).Reach + .5f, [&](int K, float D)
	{
		if (B.Side[K] == F.Hero.Side || B.Arm[K] == Bow || B.Act[K] == EAct::Down || Eyes.size() >= 8) return;
		const float L = std::max(.05f, std::sqrt(D)), A = (B.X[K] - F.Pos.X) / L, V = (B.Z[K] - F.Pos.Z) / L;
		if (A * S + V * C < Wide || -A * std::sin(B.Yaw[K]) - V * std::cos(B.Yaw[K]) < .38f) return;
		const float Skill = std::fmod(B.Seed[K] * 37.7f, 1.f);
		Eyes.push_back({K, Tuning.SeeDull + (Tuning.See - Tuning.SeeDull) * Skill + .05f * Rand.Next(), Skill, Stroke});
	});
}
void FDuel::Read(float Dt)
{
	for (size_t I = 0; I < Eyes.size();)
	{
		FEye& E = Eyes[I]; const int K = E.Who; E.Wait -= Dt;
		const bool bGone = B.Dead[K] > 0.f || B.Out[K];
		if (!bGone && E.Wait > 0.f) { ++I; continue; }
		if (!bGone && !B.Busy(K) && Phase != EDuelPhase::Idle && Phase != EDuelPhase::Recover && B.Breath[K] > .08f && B.Poise[K] > .23f)
		{
			const float Known = Habit[size_t(Stroke)];
			const float Chance = std::min(.93f, (.42f + .26f * E.Skill + Tuning.HabitWeight * Known) * (.5f + .5f * B.Breath[K]));
			const float Roll = Rand.Next();
			if (Roll < Chance)
			{
				const FStrokeSpec& S = Spec(Stroke);
				const float Until = Phase == EDuelPhase::Windup ? std::max(0.f, Wind - T) + .5f * S.Release : std::max(0.f, .5f * S.Release - T);
				B.Target[K] = B.Player;
				if (Roll < Chance * (bShown ? .35f : .8f))
				{      // a guard for this attack, timed for a tapped blow. One that is held back outlasts it, so a man who sees that would rather be elsewhere
					Put(K, EAct::Parry, std::max(.40f, Until * 2.2f), E.What == EStroke::Overhead ? 1 : E.What == EStroke::Thrust ? 2 : 0);
					Guesses.push_back({K, E.What}); B.Breath[K] -= .06f;
				}
				else
				{
					const float L = std::max(.05f, std::hypot(B.X[K] - F.Pos.X, B.Z[K] - F.Pos.Z)), A = (B.X[K] - F.Pos.X) / L, V = (B.Z[K] - F.Pos.Z) / L;
					const float Aside = (Stroke == EStroke::Slash ? .9f : 2.6f) * (Rand.Next() < .5f ? -1.f : 1.f);
					Put(K, EAct::Dodge, .56f, 0); B.VX[K] += A * 2.6f + V * Aside; B.VZ[K] += V * 2.6f - A * Aside; B.Breath[K] -= .11f;
				}
			}
		}
		E = Eyes.back(); Eyes.pop_back();
	}
}
// Between blows some of them stand behind the shield for a moment. Whatever strikes it is lost, and answered; a boot opens it.
void FDuel::Cover(float Dt)
{
	for (size_t I = 0; I < Shaken.size();)
	{
		FShaken& M = Shaken[I]; const int K = M.Who; M.Left -= Dt;
		const bool bUp = B.Dead[K] == 0.f && !B.Out[K] && B.Act[K] == EAct::Ready;
		if (M.Left > 0.f && B.Dead[K] == 0.f && B.Act[K] == EAct::Stagger) { ++I; continue; }
		if (bUp && B.Arm[K] != Bow && Rand.Next() < Tuning.Wary + (1.f - Tuning.Wary) * .6f * std::fmod(B.Seed[K] * 37.7f, 1.f)) { B.Target[K] = B.Player; Put(K, EAct::Parry, .8f, 0); }
		M = Shaken.back(); Shaken.pop_back();
	}
	int Up = 0;
	B.Near(F.Pos.X, F.Pos.Z, 2.7f, [&](int K, float) { Up += B.Side[K] != F.Hero.Side && B.Act[K] == EAct::Parry; });
	B.Near(F.Pos.X, F.Pos.Z, 2.7f, [&](int K, float D)
	{
		if (Up >= 2 || B.Side[K] == F.Hero.Side || B.Arm[K] == Bow || B.Busy(K) || B.Target[K] != B.Player || B.Cooldown[K] < .35f || B.Poise[K] < .3f) return;
		const float L = std::max(.05f, std::sqrt(D)), A = (B.X[K] - F.Pos.X) / L, C = (B.Z[K] - F.Pos.Z) / L;
		if (A * std::sin(F.LookYaw) + C * std::cos(F.LookYaw) < .5f || -A * std::sin(B.Yaw[K]) - C * std::cos(B.Yaw[K]) < .6f) return;
		if (Rand.Next() > (B.Arm[K] == Blade ? Tuning.CoverBlade : Tuning.CoverSpear) * Dt) return;
		Put(K, EAct::Parry, Tuning.CoverFor * (.85f + .3f * Rand.Next()), 0); ++Up;
	});
}
// A practised man does not always strike in the same time. He holds the weapon back a little longer, and a guard raised by rote is early.
void FDuel::Drags()
{
	for (size_t I = 0; I < Held.size();)
	{
		const FHeld H = Held[I];
		const bool bSame = B.Act[H.Who] == EAct::Swing && B.ActRate[H.Who] == H.Rate * Tuning.Drag;
		if (bSame && B.ActT[H.Who] < .38f && B.Dead[H.Who] == 0.f) { ++I; continue; }
		if (bSame) B.ActRate[H.Who] = H.Rate;
		Held[I] = Held.back(); Held.pop_back();
	}
	for (size_t I = 0; I < Judged.size();) { const int K = Judged[I]; if (B.Act[K] == EAct::Swing && B.ActT[K] < .5f) ++I; else { Judged[I] = Judged.back(); Judged.pop_back(); } }
	B.Near(F.Pos.X, F.Pos.Z, 3.4f, [&](int K, float)
	{
		if (B.Side[K] == F.Hero.Side || B.Act[K] != EAct::Swing || B.Target[K] != B.Player || B.ActT[K] > .2f) return;
		if (std::find(Judged.begin(), Judged.end(), K) != Judged.end()) return;
		Judged.push_back(K);
		if (std::fmod(B.Seed[K] * 37.7f, 1.f) < Tuning.Veteran || Rand.Next() > Tuning.DragShare) return;
		Held.push_back({K, B.ActRate[K]}); B.ActRate[K] *= Tuning.Drag;
	});
}
}
