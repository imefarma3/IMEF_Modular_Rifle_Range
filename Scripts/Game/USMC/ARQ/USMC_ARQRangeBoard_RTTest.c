[EntityEditorProps(category: "USMC/ARQ", description: "Prototype render-target board for multiplayer scoreboard testing.", color: "0 180 255 255")]
class USMC_ARQRangeBoard_RTTestClass : GenericEntityClass {}

class USMC_ARQRangeBoard_RTTest : GenericEntity
{
	protected const int MAX_BOARD_ROWS = 8;

	[Attribute("ARQ_Range", UIWidgets.EditBox, "Range root entity name")]
	protected string m_RangeEntityName;

	[Attribute("1", UIWidgets.Slider, "Starting lane number shown on this board", "1 40 1")]
	protected int m_BoardStartLaneNumber;

	[Attribute("Layouts/USMC_ARQBoardRTTest.layout", UIWidgets.ResourceNamePicker, "Render target layout", "layout")]
	protected ResourceName m_BoardLayout;

	protected USMC_ARQRange m_Range;
	protected Widget m_Root;
	protected RTTextureWidget m_RTTexture;
	protected bool m_Ticking;

override void EOnInit(IEntity owner)
	{
		FindRange();
		EnsureRTLayout();
		UpdateBoard();
		StartTicking();
	}

	protected bool CanRenderLocally()
	{
		if (!GetGame())
			return false;

		return (GetGame().GetWorkspace() != null);
	}

	protected void EnsureRTLayout()
	{
		if (!CanRenderLocally())
			return;

		if (!m_Root)
		{
			ResourceName layout = ResolveBoardLayout();

			m_Root = GetGame().GetWorkspace().CreateWidgets(layout);
			if (!m_Root)
				return;
		}

		if (!m_RTTexture)
			m_RTTexture = RTTextureWidget.Cast(m_Root.FindAnyWidget("RTTexture0"));

		if (!m_RTTexture)
			return;

		m_RTTexture.SetRenderTarget(this);
	}

	protected ResourceName ResolveBoardLayout()
	{
		if (m_BoardLayout && !m_BoardLayout.IsEmpty())
			return m_BoardLayout;

		string boardName = GetName();
		if (boardName == "ARQBoard_1")
			return "{68E1022B5C6C1002}Layouts/USMC_ARQBoardRTTest.layout";
		if (boardName == "ARQBoard_2")
			return "{7A08E2D68B7A43F1}Layouts/USMC_ARQBoardRTTest_9_16.layout";
		if (boardName == "ARQBoard_3")
			return "{17B9C3E454F144F2}Layouts/USMC_ARQBoardRTTest_17_24.layout";
		if (boardName == "ARQBoard_4")
			return "{25C4A0EF3D4E45A3}Layouts/USMC_ARQBoardRTTest_25_32.layout";
		if (boardName == "ARQBoard_5")
			return "{33D5B1FC2E5F46B4}Layouts/USMC_ARQBoardRTTest_33_40.layout";

		return "{68E1022B5C6C1002}Layouts/USMC_ARQBoardRTTest.layout";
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
	}

	protected void StartTicking()
	{
		if (m_Ticking)
			return;

		m_Ticking = true;
		GetGame().GetCallqueue().CallLater(TickBoard, 250, true);
	}

	protected void TickBoard()
	{
		EnsureRTLayout();
		
		if (!m_Range)
			FindRange();

		UpdateBoard();
	}

	protected void UpdateBoard()
	{
		if (!m_Root)
			return;

		int startLaneNumber = GetBoardStartLaneNumber();

		for (int row = 1; row <= MAX_BOARD_ROWS; row++)
		{
			USMC_ARQLaneController lane = null;
			if (m_Range)
				lane = m_Range.GetLaneByNumber(startLaneNumber + row - 1);

			UpdateRow(row, lane);
		}
	}

	protected void SetText(string widgetName, string value)
	{
		TextWidget text = TextWidget.Cast(m_Root.FindAnyWidget(widgetName));
		if (!text)
			return;

		text.SetText(value);
	}

	protected void UpdateRow(int rowIndex, USMC_ARQLaneController lane)
	{
		string rowPrefix = string.Format("Row%1_", rowIndex);

		SetText(rowPrefix + "Name", GetLaneShooterName(lane));
		SetText(rowPrefix + "Dest", GetLaneDestroys(lane));
		SetText(rowPrefix + "A", GetLaneDrillStateA(lane));
		SetText(rowPrefix + "B", GetLaneDrillStateB(lane));
		SetText(rowPrefix + "C", GetLaneDrillStateC(lane));
		SetText(rowPrefix + "Rating", GetLaneRating(lane));
	}

	protected int GetBoardStartLaneNumber()
	{
		if (m_BoardStartLaneNumber > 0)
			return m_BoardStartLaneNumber;

		string boardName = GetName();
		if (boardName == "ARQBoard_2")
			return 9;
		if (boardName == "ARQBoard_3")
			return 17;
		if (boardName == "ARQBoard_4")
			return 25;
		if (boardName == "ARQBoard_5")
			return 33;

		return 1;
	}

	protected string GetLaneShooterName(USMC_ARQLaneController lane)
	{
		if (!lane)
			return "Lane Not In Use";

		string shooterName = lane.GetShooterName();
		if (shooterName.IsEmpty())
			shooterName = "Awaiting Shooter";

		return shooterName;
	}

	protected string GetLaneDestroys(USMC_ARQLaneController lane)
	{
		if (!lane)
			return "-";

		return lane.GetTotalDestroys().ToString();
	}

	protected string GetLaneDrillStateA(USMC_ARQLaneController lane)
	{
		if (!HasCompletedResults(lane))
			return "-";

		return BoolToPassFail(lane.GetDrillAPass());
	}

	protected string GetLaneDrillStateB(USMC_ARQLaneController lane)
	{
		if (!HasCompletedResults(lane))
			return "-";

		return BoolToPassFail(lane.GetDrillBPass());
	}

	protected string GetLaneDrillStateC(USMC_ARQLaneController lane)
	{
		if (!HasCompletedResults(lane))
			return "-";

		return BoolToPassFail(lane.GetDrillCPass());
	}

	protected string GetLaneRating(USMC_ARQLaneController lane)
	{
		if (!lane)
			return "-";

		string rating = lane.GetRating();
		if (rating.IsEmpty())
			return "-";

		return rating;
	}

	protected bool HasCompletedResults(USMC_ARQLaneController lane)
	{
		if (!lane)
			return false;

		return !lane.GetRating().IsEmpty();
	}

	protected string BoolToPassFail(bool value)
	{
		if (value)
			return "Y";

		return "N";
	}

	void ~USMC_ARQRangeBoard_RTTest()
	{
		m_Ticking = false;

		if (m_Root)
			m_Root.RemoveFromHierarchy();

		m_Root = null;
		m_RTTexture = null;
	}
}
