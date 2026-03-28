[EntityEditorProps(category: "USMC/ARQ", description: "Single lane ARQ controller. Runs stages and drills, stores results for board.", color: "0 200 255 255")]
class USMC_ARQLaneControllerClass : GenericEntityClass {}

class USMC_ARQLaneController : GenericEntity
{
	[Attribute("1", UIWidgets.Slider, "Lane number used by modular range lookup", "1 40 1")]
	protected int m_LaneNumber;

	// Rating thresholds
	[Attribute("45", UIWidgets.Slider, "Expert min destroys (out of 50)", "43 50 1")]
	protected int m_ExpertMin;

	[Attribute("35", UIWidgets.Slider, "Sharpshooter min destroys (out of 50)", "31 42 1")]
	protected int m_SharpMin;

	[Attribute("25", UIWidgets.Slider, "Marksman min destroys (out of 50)", "15 30 1")]
	protected int m_MarksmanMin;

	// Timing
	[Attribute("2.0", UIWidgets.Slider, "Reset time between iterations (seconds)", "0.0 20.0 0.1")]
	protected float m_ResetBetweenIterations;

	[Attribute("4.0", UIWidgets.Slider, "Reset time between stages/drills (seconds)", "0.0 100.0 0.5")]
	protected float m_ResetBetweenPhases;

	[Attribute("3.0", UIWidgets.Slider, "Delay after lane activation before Stage 1 starts (seconds)", "0.0 30.0 0.5")]
	protected float m_StartDelaySeconds;

	protected ref array<USMC_ARQTarget> m_Targets = {};
	[Attribute("ARQ_Range", UIWidgets.EditBox, "Owning range entity name for PA and modular lookup")]
	protected string m_RangeEntityName;
	protected USMC_ARQRange m_Range;

	protected bool m_TargetWindowActive = false;
	protected ref array<EArqCatcherId> m_ActiveTargetIds = {};

	// Shooter registration
	[RplProp()] protected int m_RegisteredShooterId = -1;
	[RplProp()] protected string m_RegisteredShooterName = "";
	protected int m_ShooterId = -1;
	protected bool m_Running = false;
	protected EArqPhase m_Phase = EArqPhase.NONE;
	protected EArqDestroyMode m_CurrentMode = EArqDestroyMode.BODY_OR_HEAD;

	// Replicated scoreboard fields
	[RplProp()] protected string m_ShooterName = "";
	[RplProp()] protected int m_TotalDestroys = 0;
	[RplProp()] protected bool m_DrillA_Pass = false;
	[RplProp()] protected bool m_DrillB_Pass = false;
	[RplProp()] protected bool m_DrillC_Pass = false;
	[RplProp()] protected string m_Rating = "";

	// Iteration tracking
	protected int m_RoundsAllowed = 0;
	protected bool m_StrictShots = false;
	protected bool m_IterFailed = false;
	protected bool m_IterHasDestroy = false;
	protected int m_ShotsCounted = 0;

	// Drill tracking
	protected bool m_AnyIterPassedThisDrill = false;
	protected ref array<ref USMC_ARQShotRule> m_DrillPattern = {};
	protected int m_DrillPatternIndex = 0;

	protected EArqPhase m_PendingPhaseAfterCommands = EArqPhase.NONE;
	protected bool m_FinishAfterCommands = false;
	protected bool m_SuppressNextDrillContact = false;

	static const string CMD_SAFETY = "Sounds/Safety.wav";
	static const string CMD_MOVE_500 = "Sounds/move_500.wav";
	static const string CMD_FACE_DOWN = "Sounds/Face_down.wav";
	static const string CMD_500_SLOW = "Sounds/500_Slow.wav";
	static const string CMD_READY_FULL = "Sounds/Ready_Full.wav";
	static const string CMD_CEASEFIRE_1 = "Sounds/Ceasefire_1.wav";
	static const string CMD_FACE_UP = "Sounds/Face_Up.wav";
	static const string CMD_MOVE_300 = "Sounds/Move_300.wav";
	static const string CMD_300_CP = "Sounds/300_CP.wav";
	static const string CMD_MOVE_200 = "Sounds/Move_200.wav";
	static const string CMD_200_CP = "Sounds/200_CP.wav";
	static const string CMD_200_RAPID = "Sounds/200_Rapid.wav";
	static const string CMD_MOVE_100 = "Sounds/Move_100.wav";
	static const string CMD_100_CP = "Sounds/100_CP.wav";
	static const string CMD_100_RAPID = "Sounds/100_Rapid.wav";
	static const string CMD_MOVE_25 = "Sounds/Move_25.wav";
	static const string CMD_25_HEAD = "Sounds/25_Head.wav";
	static const string CMD_FAILURE_TO_STOP = "Sounds/Failure_to_Stop.wav";
	static const string CMD_BOX_DRILL = "Sounds/Box_Drill.wav";
	static const string CMD_FAILURE_TO_STOP_MOVING = "Sounds/Failure_to_stop_Moving.wav";
	static const string CMD_MOVING_READY = "Sounds/MovingReady.wav";
	static const string CMD_MOVE = "Sounds/Move.wav";
	static const string CMD_CONTACT = "Sounds/Contact.wav";
	static const string CMD_CEASE_2 = "Sounds/Cease_2.wav";

	protected static const float DUR_SAFETY = 56.951;
	protected static const float DUR_MOVE_500 = 5.667;
	protected static const float DUR_FACE_DOWN = 4.988;
	protected static const float DUR_500_SLOW = 8.098;
	protected static const float DUR_READY_FULL = 9.815;
	protected static const float DUR_CEASEFIRE_1 = 5.016;
	protected static const float DUR_FACE_UP = 5.901;
	protected static const float DUR_MOVE_300 = 5.689;
	protected static const float DUR_300_CP = 8.034;
	protected static const float DUR_MOVE_200 = 6.479;
	protected static const float DUR_200_CP = 8.011;
	protected static const float DUR_200_RAPID = 12.005;
	protected static const float DUR_MOVE_100 = 5.606;
	protected static const float DUR_100_CP = 8.011;
	protected static const float DUR_100_RAPID = 11.993;
	protected static const float DUR_MOVE_25 = 4.868;
	protected static const float DUR_25_HEAD = 8.567;
	protected static const float DUR_FAILURE_TO_STOP = 6.815;
	protected static const float DUR_BOX_DRILL = 12.038;
	protected static const float DUR_FAILURE_TO_STOP_MOVING = 14.265;
	protected static const float DUR_MOVING_READY = 14.994;
	protected static const float DUR_MOVE = 1.556;
	protected static const float DUR_CONTACT = 1.980;
	protected static const float DUR_CEASE_2 = 3.903;

	// ------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		ResolveTargets();
		SetAllTargetsDown();

		SetEventMask(EntityEvent.INIT);
	}
	
	// ------------------------------------------------------------
	protected void ResolveTargets()
	{
		m_Targets.Clear();
	
		Print(string.Format("[ARQ] ResolveTargets START on entity=%1", this));

		CollectTargetsRecursive(this);
	
		Print(string.Format("[ARQ] ResolveTargets END targetsFound=%1", m_Targets.Count()));
	}

	protected USMC_ARQRange GetOwningRange()
	{
		if (m_Range)
			return m_Range;

		IEntity parent = GetParent();
		while (parent)
		{
			USMC_ARQRange rangeFromParent = USMC_ARQRange.Cast(parent);
			if (rangeFromParent)
			{
				m_Range = rangeFromParent;
				return m_Range;
			}

			parent = parent.GetParent();
		}

		World world = GetWorld();
		if (!world)
			return null;

		if (!m_RangeEntityName.IsEmpty())
		{
			USMC_ARQRange namedRange = USMC_ARQRange.Cast(world.FindEntityByName(m_RangeEntityName));
			if (namedRange)
			{
				m_Range = namedRange;
				return m_Range;
			}
		}

		USMC_ARQRange defaultRange = USMC_ARQRange.Cast(world.FindEntityByName("ARQ_Range"));
		if (defaultRange)
		{
			m_Range = defaultRange;
			return m_Range;
		}

		return null;
	}
	
	protected void EnsureTargetsResolved()
	{
		if (m_Targets && m_Targets.Count() > 0)
			return;
	
		Print(string.Format("[ARQ] EnsureTargetsResolved: targets empty, resolving now. server=%1 lane=%2",
			Replication.IsServer(), GetName()));
	
		ResolveTargets();
	
		Print(string.Format("[ARQ] EnsureTargetsResolved: done. targetsFound=%1", m_Targets.Count()));
	}
	
	protected void CollectTargetsRecursive(IEntity node)
	{
		if (!node)
			return;
	
		IEntity child = node.GetChildren();
		while (child)
		{
			Print(string.Format("[ARQ]  child name=%1 type=%2 parent=%3",
				child.GetName(),
				child.Type(),
				node.GetName()));

			USMC_ARQTarget t = USMC_ARQTarget.Cast(child);
			if (t)
			{
				Print(string.Format("[ARQ]   -> Target resolved %1", child.GetName()));
				m_Targets.Insert(t);
			}
	
			CollectTargetsRecursive(child);
	
			child = child.GetSibling();
		}
	}

	protected void SetAllTargetsDown()
	{
		
		EnsureTargetsResolved();
		
		Print(string.Format("[ARQ] SetAllTargetsDown called. server=%1 targets=%2",
		Replication.IsServer(), m_Targets.Count()));
		
		m_TargetWindowActive = false;
		m_ActiveTargetIds.Clear();

		foreach (USMC_ARQTarget t : m_Targets)
		{
			if (!t) continue;
			t.SetState(ETargetState.TARGET_DOWN);
		}
	}

	protected void SetTargetsUpForIds(array<EArqCatcherId> ids, float exposureSeconds = 0)
	{
		
		EnsureTargetsResolved();
		
		m_TargetWindowActive = true;
		m_ActiveTargetIds.Clear();
	
		foreach (EArqCatcherId id : ids)
			m_ActiveTargetIds.Insert(id);
	
		Print(string.Format("[ARQ] SetTargetsUpForIds called. server=%1 idsCount=%2 targetsFound=%3",
			Replication.IsServer(), ids.Count(), m_Targets.Count()));
	
		foreach (USMC_ARQTarget t : m_Targets)
		{
			if (!t)
				continue;
	
			EArqCatcherId tid = t.GetTargetId();
			bool up = ids.Contains(tid);
	
			string stateStr = "DOWN";
			if (up)
				stateStr = "UP";
	
			Print(string.Format("[ARQ]  target=%1 tid=%2 -> %3",
				t.GetName(), tid, stateStr));
	
			if (up)
			{
				t.SetState(ETargetState.TARGET_UP);
			}
			else
			{
				t.SetState(ETargetState.TARGET_DOWN);
			}
		}
	}

	bool IsTargetExposed(EArqCatcherId id)
	{
		if (!m_Running)
			return false;

		if (!m_TargetWindowActive)
			return false;

		return m_ActiveTargetIds.Contains(id);
	}

	protected bool IsTargetAllowed(EArqCatcherId id)
	{
		switch (m_Phase)
		{
			// Stages on PRIMARY
			case EArqPhase.STAGE_1:
			case EArqPhase.STAGE_2:
			case EArqPhase.STAGE_3:
			case EArqPhase.STAGE_5:
			case EArqPhase.STAGE_7:
				return (id == EArqCatcherId.PRIMARY);

			case EArqPhase.STAGE_4:
			case EArqPhase.STAGE_6:
				return (id == EArqCatcherId.PRIMARY);

			// Drill A: PRIMARY
			case EArqPhase.DRILL_A:
				return (id == EArqCatcherId.PRIMARY);

			// Drill B: Box_Left and Box_Right
			case EArqPhase.DRILL_B:
				return (id == EArqCatcherId.BOX_LEFT || id == EArqCatcherId.BOX_RIGHT);

			// Drill C: PRIMARY 
			case EArqPhase.DRILL_C:
				return (id == EArqCatcherId.PRIMARY);
		}

		return false;
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void RequestRegisterShooter(int playerId)
	{
		if (!Replication.IsServer())
			return;
	
		if (m_Running)
		{
			Print(string.Format("[ARQ] RegisterShooter denied: lane running. lane=%1", GetName()));
			return;
		}
	
		m_RegisteredShooterId = playerId;
		m_RegisteredShooterName = SCR_PlayerNamesFilterCache.GetInstance().GetPlayerDisplayName(playerId);
	
		Print(string.Format("[ARQ] Registered shooter: id=%1 name=%2 lane=%3",
			m_RegisteredShooterId, m_RegisteredShooterName, GetName()));
	
		Replication.BumpMe();
	}
		
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	void RequestStartARQ(int callerId)
	{
		Print(string.Format("[ARQ] Lane RequestStartARQ (compat) received. server=%1 callerId=%2 lane=%3",
			Replication.IsServer(), callerId, GetName()));
	
		if (!Replication.IsServer())
			return;

		StartARQForShooter();
	}
	
	protected void StartARQ_Server()
	{
		Print(string.Format("[ARQ] Lane StartARQ_Server. lane=%1", GetName()));
		StartARQForShooter();
	}

	// Starts the lane. Shooter is intentionally unassigned until first valid hit.
	void StartARQForShooter()
	{
		Print(string.Format("[ARQ] Lane StartARQForShooter entered. server=%1 lane=%2",
			Replication.IsServer(), GetName()));
	
		if (!Replication.IsServer())
			return;
	
		if (m_Running)
			return;
	
		m_Running = true;
	
		// Shooter is unassigned until first valid hit
		m_ShooterId = -1;
		m_ShooterName = "";

		m_RegisteredShooterId = -1;
		m_RegisteredShooterName = "";
	
		m_TotalDestroys = 0;
		m_DrillA_Pass = false;
		m_DrillB_Pass = false;
		m_DrillC_Pass = false;
		m_Rating = "";
	
		SetAllTargetsDown();

		Replication.BumpMe();

		BeginStage1Sequence();
	}

	protected void StartPhase(EArqPhase phase)
	{
		m_Phase = phase;

		switch (phase)
		{
			case EArqPhase.STAGE_1: RunStage(8, 45.0, 5, true,  false, EArqDestroyMode.BODY_OR_HEAD); break;
			case EArqPhase.STAGE_2: RunStage(8, 15.0, 2, true,  false, EArqDestroyMode.BODY_OR_HEAD); break;
			case EArqPhase.STAGE_3: RunStage(7, 10.0, 2, true,  false, EArqDestroyMode.BODY_OR_HEAD); break;
			case EArqPhase.STAGE_4: RunStage(7,  8.0, 5, true,  false, EArqDestroyMode.BODY_OR_HEAD); break;
			case EArqPhase.STAGE_5: RunStage(7,  8.0, 2, true,  false, EArqDestroyMode.BODY_OR_HEAD); break;
			case EArqPhase.STAGE_6: RunStage(7,  8.0, 5, true,  false, EArqDestroyMode.BODY_OR_HEAD); break;
			case EArqPhase.STAGE_7: RunStage(6,  3.0, 1, true,  false, EArqDestroyMode.HEAD_ONLY); break;

			case EArqPhase.DRILL_A: RunDrillA(); break;
			case EArqPhase.DRILL_B: RunDrillB(); break;
			case EArqPhase.DRILL_C: RunDrillC(); break;

			default: FinishARQ(); break;
		}
	}

	protected void AdvancePhase()
	{
		switch (m_Phase)
		{
			case EArqPhase.STAGE_1:
				if (!BeginTransitionSequence(EArqPhase.STAGE_2))
					StartPhase(EArqPhase.STAGE_2);
				break;
			case EArqPhase.STAGE_2:
				if (!BeginTransitionSequence(EArqPhase.STAGE_3))
					StartPhase(EArqPhase.STAGE_3);
				break;
			case EArqPhase.STAGE_3:
				if (!BeginTransitionSequence(EArqPhase.STAGE_4))
					StartPhase(EArqPhase.STAGE_4);
				break;
			case EArqPhase.STAGE_4:
				if (!BeginTransitionSequence(EArqPhase.STAGE_5))
					StartPhase(EArqPhase.STAGE_5);
				break;
			case EArqPhase.STAGE_5:
				if (!BeginTransitionSequence(EArqPhase.STAGE_6))
					StartPhase(EArqPhase.STAGE_6);
				break;
			case EArqPhase.STAGE_6:
				if (!BeginTransitionSequence(EArqPhase.STAGE_7))
					StartPhase(EArqPhase.STAGE_7);
				break;
			case EArqPhase.STAGE_7:
				if (!BeginTransitionSequence(EArqPhase.DRILL_A))
					StartPhase(EArqPhase.DRILL_A);
				break;
			case EArqPhase.DRILL_A:
				if (!BeginTransitionSequence(EArqPhase.DRILL_B))
					StartPhase(EArqPhase.DRILL_B);
				break;
			case EArqPhase.DRILL_B:
				if (!BeginTransitionSequence(EArqPhase.DRILL_C))
					StartPhase(EArqPhase.DRILL_C);
				break;
			case EArqPhase.DRILL_C:
				if (!BeginTransitionSequence(EArqPhase.NONE))
					FinishARQ();
				break;
			default:
				FinishARQ();
				break;
		}
	}

	protected void FinishARQ()
	{
		m_Running = false;
		CancelPendingVoiceCommands();
		SetAllTargetsDown();
		ComputeRating();
		Replication.BumpMe();
	}

	// ------------------------------------------------------------
	protected void BeginIteration(int roundsAllowed, bool strictShots)
	{
		m_RoundsAllowed = roundsAllowed;
		m_StrictShots = strictShots;

		m_ShotsCounted = 0;
		m_IterFailed = false;
		m_IterHasDestroy = false;

		m_DrillPatternIndex = 0;
	}

	// STAGES
	protected void RunStage(int iterations, float secondsPerIter, int roundsPerIter, bool usePrimary, bool useMover, EArqDestroyMode mode)
	{
		GetGame().GetCallqueue().CallLater(RunStageIterLoop, 0, false, iterations, secondsPerIter, roundsPerIter, usePrimary, useMover, mode);
	}

	protected int GetExpectedIterationsForCurrentPhase()
	{
		switch (m_Phase)
		{
			case EArqPhase.STAGE_1: return 8;
			case EArqPhase.STAGE_2: return 8;
			case EArqPhase.STAGE_3: return 7;
			case EArqPhase.STAGE_4: return 7;
			case EArqPhase.STAGE_5: return 7;
			case EArqPhase.STAGE_6: return 7;
			case EArqPhase.STAGE_7: return 6;
			case EArqPhase.DRILL_A: return 4;
			case EArqPhase.DRILL_B: return 4;
			case EArqPhase.DRILL_C: return 2;
		}

		return -1;
	}

	protected void AdvancePhaseWithConfiguredTiming(float extraDelaySeconds = 0)
	{
		int delayMs = 0;
		if (!ShouldPlayVoiceCommands())
			delayMs = (int)(m_ResetBetweenPhases * 1000);
		
		delayMs += (int)(extraDelaySeconds * 1000);

		GetGame().GetCallqueue().CallLater(AdvancePhase, delayMs, false);
	}

	protected bool ShouldPlayVoiceCommands()
	{
		USMC_ARQRange range = GetOwningRange();
		if (!range)
			return false;

		return range.ShouldPlayVoiceCommands();
	}

	protected void CancelPendingVoiceCommands()
	{
		m_PendingPhaseAfterCommands = EArqPhase.NONE;
		m_FinishAfterCommands = false;
		m_SuppressNextDrillContact = false;

		GetGame().GetCallqueue().Remove(PlayVoiceCommand);
		GetGame().GetCallqueue().Remove(StartPendingPhaseAfterCommands);
		GetGame().GetCallqueue().Remove(BeginStage1WithoutVoiceCommands);
	}

	protected void BeginStage1Sequence()
	{
		CancelPendingVoiceCommands();
		Print(string.Format("[ARQ][AUDIO] BeginStage1Sequence lane=%1 running=%2 range=%3 playVoice=%4",
			GetName(), m_Running, GetOwningRange(), ShouldPlayVoiceCommands()));

		if (!ShouldPlayVoiceCommands())
		{
			Print(string.Format("[ARQ][AUDIO] Voice commands disabled for lane=%1; using non-audio start delay=%2",
				GetName(), m_StartDelaySeconds));
			GetGame().GetCallqueue().CallLater(BeginStage1WithoutVoiceCommands, (int)(m_StartDelaySeconds * 1000), false);
			return;
		}

		ref array<string> commands = {};
		commands.Insert(CMD_SAFETY);
		commands.Insert(CMD_MOVE_500);
		commands.Insert(CMD_FACE_DOWN);
		commands.Insert(CMD_500_SLOW);
		commands.Insert(CMD_READY_FULL);

		ref array<float> durations = {};
		durations.Insert(DUR_SAFETY);
		durations.Insert(DUR_MOVE_500);
		durations.Insert(DUR_FACE_DOWN);
		durations.Insert(DUR_500_SLOW);
		durations.Insert(DUR_READY_FULL);

		ref array<float> gaps = {};
		gaps.Insert(1.0);
		gaps.Insert(30.0);
		gaps.Insert(1.0);
		gaps.Insert(15.0);
		gaps.Insert(-1.0);

		ScheduleVoiceCommands(commands, durations, EArqPhase.STAGE_1, false, gaps);
	}

	protected void BeginStage1WithoutVoiceCommands()
	{
		if (!m_Running)
			return;

		StartPhase(EArqPhase.STAGE_1);
	}

	protected void AppendVoiceCommand(array<string> commands, array<float> durations, array<float> gaps, string command, float duration, float gapAfter)
	{
		commands.Insert(command);
		durations.Insert(duration);
		gaps.Insert(gapAfter);
	}

	protected bool BeginTransitionSequence(EArqPhase nextPhase)
	{
		if (!ShouldPlayVoiceCommands())
			return false;

		ref array<string> commands = {};
		ref array<float> durations = {};
		ref array<float> gaps = {};
		bool finishAfterCommands = false;

		switch (nextPhase)
		{
			case EArqPhase.STAGE_2:
				AppendVoiceCommand(commands, durations, gaps, CMD_CEASEFIRE_1, DUR_CEASEFIRE_1, 5.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FACE_UP, DUR_FACE_UP, 15.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_MOVE_300, DUR_MOVE_300, 120.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FACE_DOWN, DUR_FACE_DOWN, 1.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_300_CP, DUR_300_CP, 15.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_READY_FULL, DUR_READY_FULL, -1.0);
				break;
			case EArqPhase.STAGE_3:
				AppendVoiceCommand(commands, durations, gaps, CMD_CEASEFIRE_1, DUR_CEASEFIRE_1, 5.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FACE_UP, DUR_FACE_UP, 25.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_MOVE_200, DUR_MOVE_200, 230.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FACE_DOWN, DUR_FACE_DOWN, 1.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_200_CP, DUR_200_CP, 15.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_READY_FULL, DUR_READY_FULL, -1.0);
				break;
			case EArqPhase.STAGE_4:
				AppendVoiceCommand(commands, durations, gaps, CMD_CEASEFIRE_1, DUR_CEASEFIRE_1, 5.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FACE_UP, DUR_FACE_UP, 30.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FACE_DOWN, DUR_FACE_DOWN, 1.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_200_RAPID, DUR_200_RAPID, 15.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_READY_FULL, DUR_READY_FULL, -1.0);
				break;
			case EArqPhase.STAGE_5:
				AppendVoiceCommand(commands, durations, gaps, CMD_CEASEFIRE_1, DUR_CEASEFIRE_1, 5.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FACE_UP, DUR_FACE_UP, 25.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_MOVE_100, DUR_MOVE_100, 120.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FACE_DOWN, DUR_FACE_DOWN, 1.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_100_CP, DUR_100_CP, 15.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_READY_FULL, DUR_READY_FULL, -1.0);
				break;
			case EArqPhase.STAGE_6:
				AppendVoiceCommand(commands, durations, gaps, CMD_CEASEFIRE_1, DUR_CEASEFIRE_1, 5.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FACE_UP, DUR_FACE_UP, 30.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FACE_DOWN, DUR_FACE_DOWN, 1.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_100_RAPID, DUR_100_RAPID, 15.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_READY_FULL, DUR_READY_FULL, -1.0);
				break;
			case EArqPhase.STAGE_7:
				AppendVoiceCommand(commands, durations, gaps, CMD_CEASEFIRE_1, DUR_CEASEFIRE_1, 5.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FACE_UP, DUR_FACE_UP, 25.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_MOVE_25, DUR_MOVE_25, 120.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FACE_DOWN, DUR_FACE_DOWN, 1.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_25_HEAD, DUR_25_HEAD, 15.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_READY_FULL, DUR_READY_FULL, -1.0);
				break;
			case EArqPhase.DRILL_A:
				AppendVoiceCommand(commands, durations, gaps, CMD_CEASEFIRE_1, DUR_CEASEFIRE_1, 5.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FACE_UP, DUR_FACE_UP, 30.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FACE_DOWN, DUR_FACE_DOWN, 1.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FAILURE_TO_STOP, DUR_FAILURE_TO_STOP, 15.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_READY_FULL, DUR_READY_FULL, -1.0);
				break;
			case EArqPhase.DRILL_B:
				AppendVoiceCommand(commands, durations, gaps, CMD_CEASEFIRE_1, DUR_CEASEFIRE_1, 30.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_BOX_DRILL, DUR_BOX_DRILL, 15.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_READY_FULL, DUR_READY_FULL, -1.0);
				break;
			case EArqPhase.DRILL_C:
				AppendVoiceCommand(commands, durations, gaps, CMD_CEASEFIRE_1, DUR_CEASEFIRE_1, 30.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FAILURE_TO_STOP_MOVING, DUR_FAILURE_TO_STOP_MOVING, 15.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_MOVING_READY, DUR_MOVING_READY, -1.0);
				break;
			case EArqPhase.NONE:
				AppendVoiceCommand(commands, durations, gaps, CMD_CEASEFIRE_1, DUR_CEASEFIRE_1, 5.0);
				AppendVoiceCommand(commands, durations, gaps, CMD_FACE_UP, DUR_FACE_UP, 0.0);
				finishAfterCommands = true;
				break;
			default:
				return false;
		}

		ScheduleVoiceCommands(commands, durations, nextPhase, finishAfterCommands, gaps);
		return true;
	}

	protected void ScheduleVoiceCommands(array<string> commands, array<float> durations, EArqPhase nextPhase, bool finishAfterCommands = false, array<float> gaps = null)
	{
		if (!commands || !durations)
			return;

		if (commands.Count() != durations.Count())
			return;

		if (gaps && gaps.Count() != commands.Count())
			return;

		CancelPendingVoiceCommands();

		m_PendingPhaseAfterCommands = nextPhase;
		m_FinishAfterCommands = finishAfterCommands;

		int delayMs = 0;
		for (int i = 0; i < commands.Count(); i++)
		{
			GetGame().GetCallqueue().CallLater(PlayVoiceCommand, delayMs, false, commands[i]);

			delayMs += (int)(durations[i] * 1000);
			if (gaps)
				delayMs += (int)(gaps[i] * 1000);
		}

		if (nextPhase != EArqPhase.NONE)
			GetGame().GetCallqueue().CallLater(StartPendingPhaseAfterCommands, delayMs, false);
	}

	protected void StartPendingPhaseAfterCommands()
	{
		if (!m_Running)
			return;

		EArqPhase pendingPhase = m_PendingPhaseAfterCommands;
		bool finishAfterCommands = m_FinishAfterCommands;
		m_PendingPhaseAfterCommands = EArqPhase.NONE;
		m_FinishAfterCommands = false;

		if (pendingPhase == EArqPhase.NONE)
		{
			if (finishAfterCommands)
				FinishARQ();
			return;
		}

		StartPhase(pendingPhase);
	}

	protected void PlayVoiceCommand(string resourceName)
	{
		if (resourceName.IsEmpty())
			return;

		USMC_ARQRange range = GetOwningRange();
		Print(string.Format("[ARQ][AUDIO] Lane PlayVoiceCommand lane=%1 resource=%2 range=%3",
			GetName(), resourceName, range));
		if (!range)
			return;

		range.PlayVoiceCommand(resourceName);
	}

	protected void RunStageIterLoop(int iterations, float secondsPerIter, int roundsPerIter, bool usePrimary, bool useMover, EArqDestroyMode mode)
	{
		if (iterations <= 0)
		{
			SetAllTargetsDown();
			AdvancePhaseWithConfiguredTiming();
			return;
		}

		BeginIteration(roundsPerIter, false);
		m_CurrentMode = mode;

		bool firstStageIteration = (iterations == GetExpectedIterationsForCurrentPhase());

		if (ShouldPlayVoiceCommands() && !firstStageIteration)
			PlayVoiceCommand(CMD_CONTACT);

		int startDelayMs = 0;
		if (ShouldPlayVoiceCommands() && !firstStageIteration)
			startDelayMs = (int)(DUR_CONTACT * 1000);

		GetGame().GetCallqueue().CallLater(BeginStageIterationTargets, startDelayMs, false,
			iterations, secondsPerIter, roundsPerIter, usePrimary, useMover, mode);
	}

	protected void BeginStageIterationTargets(int iterations, float secondsPerIter, int roundsPerIter, bool usePrimary, bool useMover, EArqDestroyMode mode)
	{
		ref array<EArqCatcherId> ids = {};
		if (usePrimary) ids.Insert(EArqCatcherId.PRIMARY);
		if (useMover)   ids.Insert(EArqCatcherId.MOVER);

		SetTargetsUpForIds(ids, secondsPerIter);

		GetGame().GetCallqueue().CallLater(EndStageIteration, (int)(secondsPerIter * 1000), false,
			iterations, secondsPerIter, roundsPerIter, usePrimary, useMover, mode);
	}

	protected void EndStageIteration(int iterations, float secondsPerIter, int roundsPerIter, bool usePrimary, bool useMover, EArqDestroyMode mode)
	{
		SetAllTargetsDown();

		bool finalIteration = (iterations <= 1);

		if (ShouldPlayVoiceCommands() && !finalIteration)
			PlayVoiceCommand(CMD_CEASE_2);

		if (m_IterHasDestroy)
		{
			m_TotalDestroys++;
		
			Print(string.Format(
				"[ARQ] TOTAL DESTROYS INCREMENTED lane=%1 shooter=%2 total=%3",
				GetName(),
				m_ShooterId,
				m_TotalDestroys
			));
		}
		else
		{
			Print(string.Format(
				"[ARQ] ITERATION ENDED WITH NO DESTROY lane=%1 shooter=%2 total=%3",
				GetName(),
				m_ShooterId,
				m_TotalDestroys
			));
		}

		Replication.BumpMe();

		if (finalIteration)
		{
			AdvancePhaseWithConfiguredTiming();
			return;
		}

		GetGame().GetCallqueue().CallLater(RunStageIterLoop, (int)(m_ResetBetweenIterations * 1000), false,
			iterations - 1, secondsPerIter, roundsPerIter, usePrimary, useMover, mode);
	}

	// DRILLS
	protected void RunDrillCommon(string drillId, int iterations, float secondsPerIter, int roundsPerIter, array<ref USMC_ARQShotRule> pattern)
	{
		m_AnyIterPassedThisDrill = false;
		m_DrillPattern = pattern;

		GetGame().GetCallqueue().CallLater(RunDrillIterLoop, 0, false, drillId, iterations, secondsPerIter, roundsPerIter);
	}

	protected void RunDrillIterLoop(string drillId, int iterations, float secondsPerIter, int roundsPerIter)
	{
		if (iterations <= 0)
		{
			SetAllTargetsDown();
			SetDrillResult(drillId, m_AnyIterPassedThisDrill);
			AdvancePhaseWithConfiguredTiming();
			return;
		}

		BeginIteration(roundsPerIter, true);
		m_CurrentMode = EArqDestroyMode.BODY_OR_HEAD;

		bool firstDrillIteration = (iterations == GetExpectedIterationsForCurrentPhase());
		bool suppressContact = firstDrillIteration || m_SuppressNextDrillContact;
		m_SuppressNextDrillContact = false;

		if (ShouldPlayVoiceCommands() && !suppressContact)
			PlayVoiceCommand(CMD_CONTACT);

		int startDelayMs = 0;
		if (ShouldPlayVoiceCommands() && !suppressContact)
			startDelayMs = (int)(DUR_CONTACT * 1000);

		GetGame().GetCallqueue().CallLater(BeginDrillIterationTargets, startDelayMs, false,
			drillId, iterations, secondsPerIter, roundsPerIter);
	}

	protected void BeginDrillIterationTargets(string drillId, int iterations, float secondsPerIter, int roundsPerIter)
	{
		ref array<EArqCatcherId> ids = {};

		if (drillId == "A")
		{
			ids.Insert(EArqCatcherId.PRIMARY);
		}
		else if (drillId == "B")
		{
			ids.Insert(EArqCatcherId.BOX_LEFT);
			ids.Insert(EArqCatcherId.BOX_RIGHT);
		}
		else if (drillId == "C")
		{
			ids.Insert(EArqCatcherId.PRIMARY);
		}

		SetTargetsUpForIds(ids, secondsPerIter);

		GetGame().GetCallqueue().CallLater(EndDrillIteration, (int)(secondsPerIter * 1000), false,
			drillId, iterations, secondsPerIter, roundsPerIter);
	}

	protected void EndDrillIteration(string drillId, int iterations, float secondsPerIter, int roundsPerIter)
	{
		SetAllTargetsDown();

		bool finalIteration = (iterations <= 1);

		if (ShouldPlayVoiceCommands() && !finalIteration)
			PlayVoiceCommand(CMD_CEASE_2);

		bool pass = (!m_IterFailed) && (m_ShotsCounted == roundsPerIter) && (m_DrillPatternIndex == m_DrillPattern.Count());
		if (pass)
			m_AnyIterPassedThisDrill = true;

		if (finalIteration)
		{
			AdvancePhaseWithConfiguredTiming();
			return;
		}

		if (drillId == "C" && ShouldPlayVoiceCommands())
		{
			GetGame().GetCallqueue().CallLater(PlayVoiceCommand, (int)(DUR_CEASE_2 * 1000), false, CMD_MOVE);
			GetGame().GetCallqueue().CallLater(PlayVoiceCommand, (int)((DUR_CEASE_2 + DUR_MOVE + 7.0) * 1000), false, CMD_CONTACT);
			m_SuppressNextDrillContact = true;
			GetGame().GetCallqueue().CallLater(RunDrillIterLoop, (int)((DUR_CEASE_2 + DUR_MOVE + 7.0 + DUR_CONTACT) * 1000), false,
				drillId, iterations - 1, secondsPerIter, roundsPerIter);
			return;
		}

		GetGame().GetCallqueue().CallLater(RunDrillIterLoop, (int)(m_ResetBetweenIterations * 1000), false,
			drillId, iterations - 1, secondsPerIter, roundsPerIter);
	}

	protected void SetDrillResult(string drillId, bool pass)
	{
		if (drillId == "A") m_DrillA_Pass = pass;
		else if (drillId == "B") m_DrillB_Pass = pass;
		else if (drillId == "C") m_DrillC_Pass = pass;

		Replication.BumpMe();
	}

	protected void RunDrillA()
	{
		array<ref USMC_ARQShotRule> pattern = {};
		pattern.Insert(new USMC_ARQShotRule(EArqCatcherId.PRIMARY, EArqImpactZone.CHEST));
		pattern.Insert(new USMC_ARQShotRule(EArqCatcherId.PRIMARY, EArqImpactZone.CHEST));
		pattern.Insert(new USMC_ARQShotRule(EArqCatcherId.PRIMARY, EArqImpactZone.HEAD));

		RunDrillCommon("A", 4, 5.0, 3, pattern);
	}

	protected void RunDrillB()
	{
		array<ref USMC_ARQShotRule> pattern = {};
		pattern.Insert(new USMC_ARQShotRule(EArqCatcherId.BOX_LEFT,  EArqImpactZone.CHEST));
		pattern.Insert(new USMC_ARQShotRule(EArqCatcherId.BOX_LEFT,  EArqImpactZone.CHEST));
		pattern.Insert(new USMC_ARQShotRule(EArqCatcherId.BOX_RIGHT, EArqImpactZone.CHEST));
		pattern.Insert(new USMC_ARQShotRule(EArqCatcherId.BOX_RIGHT, EArqImpactZone.CHEST));
		pattern.Insert(new USMC_ARQShotRule(EArqCatcherId.BOX_RIGHT, EArqImpactZone.HEAD));
		pattern.Insert(new USMC_ARQShotRule(EArqCatcherId.BOX_LEFT,  EArqImpactZone.HEAD));

		RunDrillCommon("B", 4, 10.0, 6, pattern);
	}

	protected void RunDrillC()
	{
		array<ref USMC_ARQShotRule> pattern = {};
		pattern.Insert(new USMC_ARQShotRule(EArqCatcherId.PRIMARY, EArqImpactZone.CHEST));
		pattern.Insert(new USMC_ARQShotRule(EArqCatcherId.PRIMARY, EArqImpactZone.CHEST));
		pattern.Insert(new USMC_ARQShotRule(EArqCatcherId.PRIMARY, EArqImpactZone.HEAD));

		RunDrillCommon("C", 2, 15.0, 3, pattern);
	}

	protected void HandleHit(int shooterId, EArqCatcherId targetId, EArqImpactZone zone)
	{
		if (!m_Running) return;
		if (m_IterFailed) return;
	
		// Must be in the currently exposed window
		if (!IsTargetExposed(targetId))
			return;
	
		// Must match phase rules
		if (!IsTargetAllowed(targetId))
			return;
	
		// Shooter Registeration during live window
		if (m_ShooterId < 0)
		{
			m_ShooterId = shooterId;
			m_ShooterName = SCR_PlayerNamesFilterCache.GetInstance().GetPlayerDisplayName(shooterId);
	
			Print(string.Format("[ARQ] Shooter auto-registered: id=%1 name=%2 lane=%3",
				m_ShooterId,
				m_ShooterName,
				GetName()));
	
			Replication.BumpMe();
		}
	
		// Ignore anyone other than assigned shooter
		if (shooterId != m_ShooterId)
			return;
	
		m_ShotsCounted++;
	
		// Too many shots logic
		if (m_StrictShots && m_ShotsCounted > m_RoundsAllowed)
		{
			m_IterFailed = true;
			return;
		}
	
		// Stages ignore extra shots beyond allowance
		if (!m_StrictShots && m_ShotsCounted > m_RoundsAllowed)
			return;
	
		// Stage logic
		if (!m_StrictShots)
		{
			bool qualifies = false;
		
			if (m_CurrentMode == EArqDestroyMode.BODY_OR_HEAD)
				qualifies = (zone == EArqImpactZone.CHEST || zone == EArqImpactZone.HEAD);
			else if (m_CurrentMode == EArqDestroyMode.HEAD_ONLY)
				qualifies = (zone == EArqImpactZone.HEAD);
		
			if (qualifies)
			{
				m_IterHasDestroy = true;
		
				Print(string.Format(
					"[ARQ] ITER DESTROY REGISTERED shooter=%1 phase=%2 shots=%3",
					m_ShooterId,
					m_Phase,
					m_ShotsCounted
				));
			}
		
			return;
		}
	
		// Drill logic
		if (zone == EArqImpactZone.MISS)
		{
			m_IterFailed = true;
			return;
		}
	
		int idx = m_DrillPatternIndex;
		if (idx >= m_DrillPattern.Count())
		{
			m_IterFailed = true;
			return;
		}
	
		USMC_ARQShotRule rule = m_DrillPattern[idx];
		if (!rule)
		{
			m_IterFailed = true;
			return;
		}
	
		if (targetId != rule.m_Catcher)
		{
			m_IterFailed = true;
			return;
		}
	
		if (zone != rule.m_Zone)
		{
			m_IterFailed = true;
			return;
		}
	
		m_DrillPatternIndex++;
	}

	void OnARQTargetImpact(USMC_ARQTarget target, int shooterId, EArqCatcherId targetId, vector localHit, vector localNormal)
	{
		EArqImpactZone zone = USMC_ARQZones.GetZone(localHit);

		HandleHit(shooterId, targetId, zone);
	}

	protected void ComputeRating()
	{
		int d = m_TotalDestroys;
		int drillsPassed = 0;

		if (m_DrillA_Pass)
			drillsPassed++;
		if (m_DrillB_Pass)
			drillsPassed++;
		if (m_DrillC_Pass)
			drillsPassed++;

		if (drillsPassed <= 0)
		{
			m_Rating = "Unq";
			return;
		}

		if (drillsPassed >= 3 && d >= m_ExpertMin)
		{
			m_Rating = "Expert";
			return;
		}

		if (drillsPassed >= 2 && d >= m_SharpMin)
		{
			m_Rating = "Sharpshooter";
			return;
		}

		if (drillsPassed >= 1 && d >= m_MarksmanMin)
		{
			m_Rating = "Marksman";
			return;
		}

		m_Rating = "Unq";
	}

	// Board getters
	int GetLaneNumber() { return m_LaneNumber; }
	string GetShooterName() { return m_ShooterName; }
	int GetTotalDestroys() { return m_TotalDestroys; }
	bool GetDrillAPass() { return m_DrillA_Pass; }
	bool GetDrillBPass() { return m_DrillB_Pass; }
	bool GetDrillCPass() { return m_DrillC_Pass; }
	string GetRating() { return m_Rating; }
	
	// Public entry point. Starts lane unassigned.
	void RequestStart()
	{
		if (Replication.IsServer())
		{
			StartARQ_Unassigned();
			return;
		}
	
		RpcAskStart_Unassigned();
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAskStart_Unassigned()
	{
		StartARQ_Unassigned();
	}

	protected void StartARQ_Unassigned()
	{
		if (!Replication.IsServer())
			return;
	
		if (m_Running)
			return;
	
		m_Running = true;
	
		m_ShooterId = -1;
		m_ShooterName = "";
	
		m_TotalDestroys = 0;
		m_DrillA_Pass = false;
		m_DrillB_Pass = false;
		m_DrillC_Pass = false;
		m_Rating = "";

		SetAllTargetsDown();

		Replication.BumpMe();

		BeginStage1Sequence();
	}
};






