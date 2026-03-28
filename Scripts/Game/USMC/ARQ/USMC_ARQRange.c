[EntityEditorProps(category: "USMC/ARQ", description: "ARQ range root. Owns lane discovery and modular lane lookup.", color: "0 220 180 255")]
class USMC_ARQRangeClass : GenericEntityClass {}

class USMC_ARQRange : GenericEntity
{
	[Attribute(desc: "Lane controller entity names. Add or remove entries in Workbench as needed.")]
	protected ref array<string> m_LaneEntityNames;

	[Attribute("40", UIWidgets.Slider, "Highest numbered ARQ_Lane_<n> name to auto-scan for fallback discovery", "1 200 1")]
	protected int m_MaxAutoLaneNumber;

	[Attribute("1", UIWidgets.CheckBox, "If enabled, this range plays PA voice commands")]
	protected bool m_PlayVoiceCommands;

	[Attribute("0.75", UIWidgets.Slider, "Gap between PA command clips (seconds)", "0.0 10.0 0.05")]
	protected float m_CommandGapSeconds;

	[Attribute(desc: "Named world entities that should act as PA speakers for range commands. Leave empty to play non-spatial audio.")]
	protected ref array<string> m_CommandSpeakerEntityNames;

	[Attribute("120.0", UIWidgets.Slider, "Approximate PA speaker audible radius in meters", "1.0 1000.0 1.0")]
	protected float m_CommandSpeakerRadius;

	[Attribute("", UIWidgets.ResourceNamePicker, "Optional ACP sound project for spatial PA playback", "acp")]
	protected ResourceName m_CommandSoundProject;

	protected ref array<USMC_ARQLaneController> m_Lanes = {};
	protected ref array<IEntity> m_CommandSpeakers = {};

	override void EOnInit(IEntity owner)
	{
		EnsureDefaultLaneNames();
		ResolveLanes();
		ResolveCommandSpeakers();
		SetEventMask(EntityEvent.INIT);
	}

	protected void ResolveCommandSpeakers()
	{
		m_CommandSpeakers.Clear();

		if (!m_CommandSpeakerEntityNames)
			m_CommandSpeakerEntityNames = {};

		if (m_CommandSpeakerEntityNames.Count() == 0)
			return;

		World world = GetWorld();
		if (!world)
			return;

		foreach (string speakerEntityName : m_CommandSpeakerEntityNames)
		{
			if (!speakerEntityName || speakerEntityName.IsEmpty())
				continue;

			IEntity speaker = world.FindEntityByName(speakerEntityName);
			if (!speaker)
			{
				Print(string.Format("[ARQ][RANGE] Command speaker not found range=%1 speakerName=%2", GetName(), speakerEntityName));
				continue;
			}

			m_CommandSpeakers.Insert(speaker);
		}
	}

	protected void EnsureCommandSpeakersResolved()
	{
		if (m_CommandSpeakers && m_CommandSpeakers.Count() > 0)
			return;

		ResolveCommandSpeakers();
	}

	void ResolveLanes()
	{
		m_Lanes.Clear();
		EnsureDefaultLaneNames();

		foreach (string laneEntityName : m_LaneEntityNames)
			ResolveNamedLane(laneEntityName);

		AutoResolveNumberedLanes();

		Print(string.Format("[ARQ][RANGE] ResolveLanes complete. range=%1 lanes=%2", GetName(), m_Lanes.Count()));
	}

	protected void EnsureDefaultLaneNames()
	{
		if (!m_LaneEntityNames)
			m_LaneEntityNames = {};

		if (m_LaneEntityNames.Count() > 0)
			return;

		m_LaneEntityNames.Insert("ARQ_Lane_1");
		m_LaneEntityNames.Insert("ARQ_Lane_2");
	}

	protected void ResolveNamedLane(string laneEntityName)
	{
		if (!laneEntityName || laneEntityName.IsEmpty())
			return;

		World world = GetWorld();
		if (!world)
			return;

		IEntity ent = world.FindEntityByName(laneEntityName);
		USMC_ARQLaneController lane = USMC_ARQLaneController.Cast(ent);
		if (!lane)
		{
			Print(string.Format("[ARQ][RANGE] ResolveNamedLane miss range=%1 laneName=%2", GetName(), laneEntityName));
			return;
		}

		InsertLane(lane, "ResolveNamedLane");
	}

	protected void AutoResolveNumberedLanes()
	{
		World world = GetWorld();
		if (!world)
			return;

		int maxLaneNumber = Math.Max(m_MaxAutoLaneNumber, 1);
		for (int laneNumber = 1; laneNumber <= maxLaneNumber; laneNumber++)
		{
			string laneEntityName = string.Format("ARQ_Lane_%1", laneNumber);
			IEntity ent = world.FindEntityByName(laneEntityName);
			USMC_ARQLaneController lane = USMC_ARQLaneController.Cast(ent);
			if (!lane)
				continue;

			InsertLane(lane, "AutoResolveNumberedLanes");
		}
	}

	protected void InsertLane(USMC_ARQLaneController lane, string source)
	{
		if (!lane)
			return;

		foreach (USMC_ARQLaneController existingLane : m_Lanes)
		{
			if (existingLane == lane)
				return;
		}

		m_Lanes.Insert(lane);
		Print(string.Format("[ARQ][RANGE] %1 range=%2 lane=%3 laneNumber=%4 total=%5",
			source,
			GetName(),
			lane.GetName(),
			lane.GetLaneNumber(),
			m_Lanes.Count()));
	}

	array<USMC_ARQLaneController> GetLanes()
	{
		ResolveLanes();
		return m_Lanes;
	}

	USMC_ARQLaneController GetLaneByNumber(int laneNumber)
	{
		if (!m_Lanes || m_Lanes.Count() == 0)
			ResolveLanes();

		foreach (USMC_ARQLaneController lane : m_Lanes)
		{
			if (!lane)
				continue;

			if (lane.GetLaneNumber() == laneNumber)
				return lane;
		}

		return null;
	}

	USMC_ARQLaneController GetFirstLane()
	{
		if (!m_Lanes || m_Lanes.Count() == 0)
			ResolveLanes();

		foreach (USMC_ARQLaneController lane : m_Lanes)
		{
			if (lane)
				return lane;
		}

		return null;
	}

	void StartLaneByNumber(int laneNumber)
	{
		if (!m_Lanes || m_Lanes.Count() == 0)
			ResolveLanes();

		USMC_ARQLaneController lane = GetLaneByNumber(laneNumber);
		if (!lane)
			lane = GetFirstLane();

		if (!lane)
		{
			Print(string.Format("[ARQ][RANGE] StartLaneByNumber failed. range=%1 laneNumber=%2", GetName(), laneNumber));
			return;
		}

		lane.RequestStart();
	}

	void StartAllLanes()
	{
		ResolveLanes();

		int started = 0;
		foreach (USMC_ARQLaneController lane : m_Lanes)
		{
			if (!lane)
				continue;

			lane.RequestStart();
			started++;
		}

		Print(string.Format("[ARQ][RANGE] StartAllLanes complete. range=%1 started=%2", GetName(), started));
	}

	bool ShouldPlayVoiceCommands()
	{
		return m_PlayVoiceCommands;
	}

	float GetCommandGapSeconds()
	{
		return m_CommandGapSeconds;
	}

	void PlayVoiceCommand(string resourceName)
	{
		if (resourceName.IsEmpty())
			return;

		RpcDo_PlayVoiceCommand(resourceName);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayVoiceCommand(string resourceName)
	{
		PlayVoiceCommandLocal(resourceName);
	}

	protected void PlayVoiceCommandLocal(string resourceName)
	{
		EnsureCommandSpeakersResolved();

		string eventName = GetCommandEventName(resourceName);
		bool useSpatialEventPlayback = (!m_CommandSoundProject.IsEmpty()) && (!eventName.IsEmpty());

		if (!m_CommandSpeakers || m_CommandSpeakers.Count() == 0)
		{
			if (useSpatialEventPlayback)
			{
				vector rangeTransform[4];
				GetTransform(rangeTransform);
				AudioSystem.PlayEvent(m_CommandSoundProject, eventName, rangeTransform);
			}
			else
			{
				AudioSystem.PlaySound(resourceName);
			}

			return;
		}

		foreach (IEntity speaker : m_CommandSpeakers)
		{
			if (!speaker)
				continue;

			SoundComponent soundComponent = GetSpeakerSoundComponent(speaker);
			Print(string.Format("[ARQ][AUDIO] SoundEvent speaker=%1 hasComponent=%2 event=%3",
				speaker.GetName(), soundComponent != null, eventName));

			if (soundComponent && !eventName.IsEmpty())
			{
				soundComponent.SoundEvent(eventName);
				continue;
			}

			Print(string.Format("[ARQ][AUDIO] Speaker missing SoundComponent or event mapping speaker=%1 resource=%2",
				speaker.GetName(), resourceName));
		}
	}

	protected SoundComponent GetSpeakerSoundComponent(IEntity speaker)
	{
		if (!speaker)
			return null;

		return SoundComponent.Cast(speaker.FindComponent(SoundComponent));
	}

	protected string GetCommandEventName(string resourceName)
	{
		switch (resourceName)
		{
			case USMC_ARQLaneController.CMD_SAFETY: return "Safety";
			case USMC_ARQLaneController.CMD_MOVE_500: return "move_500";
			case USMC_ARQLaneController.CMD_FACE_DOWN: return "Face_down";
			case USMC_ARQLaneController.CMD_500_SLOW: return "500_Slow";
			case USMC_ARQLaneController.CMD_READY_FULL: return "Ready_Full";
			case USMC_ARQLaneController.CMD_CEASEFIRE_1: return "Ceasefire_1";
			case USMC_ARQLaneController.CMD_FACE_UP: return "Face_Up";
			case USMC_ARQLaneController.CMD_MOVE_300: return "Move_300";
			case USMC_ARQLaneController.CMD_300_CP: return "300_CP";
			case USMC_ARQLaneController.CMD_MOVE_200: return "Move_200";
			case USMC_ARQLaneController.CMD_200_CP: return "200_CP";
			case USMC_ARQLaneController.CMD_200_RAPID: return "200_Rapid";
			case USMC_ARQLaneController.CMD_MOVE_100: return "Move_100";
			case USMC_ARQLaneController.CMD_100_CP: return "100_CP";
			case USMC_ARQLaneController.CMD_100_RAPID: return "100_Rapid";
			case USMC_ARQLaneController.CMD_MOVE_25: return "Move_25";
			case USMC_ARQLaneController.CMD_25_HEAD: return "25_Head";
			case USMC_ARQLaneController.CMD_FAILURE_TO_STOP: return "Failure_to_Stop";
			case USMC_ARQLaneController.CMD_BOX_DRILL: return "Box_Drill";
			case USMC_ARQLaneController.CMD_FAILURE_TO_STOP_MOVING: return "Failure_to_stop_Moving";
			case USMC_ARQLaneController.CMD_MOVING_READY: return "MovingReady";
			case USMC_ARQLaneController.CMD_MOVE: return "Move";
			case USMC_ARQLaneController.CMD_CONTACT: return "Contact";
			case USMC_ARQLaneController.CMD_CEASE_2: return "Cease_2";
		}

		return string.Empty;
	}
}





