[EntityEditorProps(category: "USMC/ARQ", description: "Range Control Tower console. Starts ARQ for the user on a selected lane.", color: "0 200 100 255")]
class USMC_ARQRangeStartConsoleClass : GenericEntityClass {}

class USMC_ARQRangeStartConsole : GenericEntity
{
	[Attribute("ARQ_Range", UIWidgets.EditBox, "Range root entity name")]
	protected string m_RangeEntityName;

	[Attribute("1", UIWidgets.CheckBox, "If enabled, the console starts every lane in the resolved range root")]
	protected bool m_StartAllLanesInRange;

	[Attribute("1", UIWidgets.Slider, "Lane number to start", "1 32 1")]
	protected int m_LaneNumber;

	protected USMC_ARQRange m_Range;
	protected USMC_ARQLaneController m_Lane;

	override void EOnInit(IEntity owner)
	{
		Print(string.Format("[ARQ] Console EOnInit. server=%1 rangeName=%2 owner=%3",
			Replication.IsServer(), m_RangeEntityName, owner));

		FindLane();
		SetEventMask(EntityEvent.INIT);
	}

	protected void FindLane()
	{
		FindRange();

		if (m_Range)
		{
			m_Lane = m_Range.GetLaneByNumber(m_LaneNumber);
			if (!m_Lane)
				m_Lane = m_Range.GetFirstLane();

			Print(string.Format("[ARQ] Console FindLane via range: range=%1 laneNumber=%2 lane=%3",
				m_Range,
				m_LaneNumber,
				m_Lane));

			if (m_Lane)
				return;
		}
	}

	protected void FindRange()
	{
		if (m_Range)
			return;

		if (!m_RangeEntityName || m_RangeEntityName.IsEmpty())
			return;

		World world = GetWorld();
		if (!world)
			return;

		IEntity ent = world.FindEntityByName(m_RangeEntityName);
		m_Range = USMC_ARQRange.Cast(ent);
		Print(string.Format("[ARQ] Console FindRange: found named range=%1 for name=%2", m_Range, m_RangeEntityName));
	}
	
	void StartForPlayer(int playerId)
	{
		Print(string.Format("[ARQ] Console StartForPlayer called. server=%1 playerId=%2 lane=%3 startAll=%4",
			Replication.IsServer(), playerId, m_Lane, m_StartAllLanesInRange));

		FindRange();
		if (m_Range && m_StartAllLanesInRange)
		{
			m_Lane = null;
			Print(string.Format("[ARQ] Console starting all lanes in range=%1 (laneNumber/name ignored)", m_Range));
			m_Range.StartAllLanes();
			return;
		}

		if (!m_Lane)
			FindLane();

		if (!m_Lane)
		{
			Print(string.Format("[ARQ] ARQ START CONSOLE: lane not found laneNumber=%1 range=%2", m_LaneNumber, m_RangeEntityName));
			return;
		}

		Print("[ARQ] Console calling lane.RequestStart()");
		m_Lane.RequestStart();
	}
};
