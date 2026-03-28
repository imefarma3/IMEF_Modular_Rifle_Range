[EntityEditorProps(category: "USMC/ARQ", description: "ARQ target wrapper. Never drops. Forwards impacts to lane controller.", color: "0 140 255 255")]
class USMC_ARQTargetClass : SCR_FiringRangeTargetClass
{
}

class USMC_ARQTarget : SCR_FiringRangeTarget
{
	private IEntity m_LaneEntity;

	[Attribute(
		defvalue: EArqCatcherId.PRIMARY.ToString(),
		uiwidget: UIWidgets.ComboBox,
		desc: "Target ID for lane scoring routing.",
		enums: ParamEnumArray.FromEnum(EArqCatcherId)
	)]
	protected EArqCatcherId m_TargetId;

	[Attribute("0", UIWidgets.CheckBox, "Draw debug head/chest zone overlay on this target")]
	protected bool m_DebugDrawZones;

	[Attribute("50", UIWidgets.Slider, "Debug zone redraw interval (ms)", "10 500 5")]
	protected int m_DebugZoneTickMs;

	[Attribute("0.005", UIWidgets.Slider, "Debug zone local Z offset", "-0.05 0.05 0.001")]
	protected float m_DebugZoneLocalZ;

	EArqCatcherId GetTargetId()
	{
		return m_TargetId;
	}
	
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);

		// Walk upward until we find the lane controller
		IEntity p = owner;
		while (p)
		{
			USMC_ARQLaneController lane = USMC_ARQLaneController.Cast(p);
			if (lane)
			{
				m_LaneEntity = p;
				break;
			}
			p = p.GetParent();
		}

		if (m_DebugDrawZones)
			GetGame().GetCallqueue().CallLater(TickDebugZoneOverlay, m_DebugZoneTickMs, true);
	}

	protected void TickDebugZoneOverlay()
	{
		if (!m_DebugDrawZones)
			return;

		if (m_TargetId != EArqCatcherId.PRIMARY)
			return;

		DrawZoneOutline(BuildHeadZoneVertices(), 0xFFFF4040);
		DrawZoneOutline(BuildChestZoneVertices(), 0xFF40C0FF);
	}

	protected void DrawZoneOutline(array<vector> localVerts, int color)
	{
		if (!localVerts || localVerts.Count() < 2)
			return;

		vector shapeVerts[64];
		int pairCount = 0;
		int count = localVerts.Count();

		for (int i = 0; i < count; i++)
		{
			vector a = localVerts[i];
			vector b = localVerts[(i + 1) % count];

			if ((pairCount + 2) > 64)
				break;

			shapeVerts[pairCount++] = CoordToParent(a);
			shapeVerts[pairCount++] = CoordToParent(b);
		}

		Shape.CreateLines(
			color,
			ShapeFlags.NOZBUFFER | ShapeFlags.TRANSP | ShapeFlags.DOUBLESIDE | ShapeFlags.ONCE,
			shapeVerts,
			pairCount
		);
	}

	protected array<vector> BuildHeadZoneVertices()
	{
		return USMC_ARQZones.GetHeadPolygon(m_DebugZoneLocalZ);
	}

	protected array<vector> BuildChestZoneVertices()
	{
		return USMC_ARQZones.GetChestPolygon(m_DebugZoneLocalZ);
	}

	override void OnDamage(
		float damage,
		EDamageType type,
		IEntity pHitEntity,
		inout vector outMat[3],
		IEntity damageSource,
		notnull Instigator instigator,
		int colliderID,
		float speed)
	{
		vector localHitPreview = CoordToLocal(outMat[0]);

		if (!Replication.IsServer())
			return;
	
		int shooterId = instigator.GetInstigatorPlayerID();
		if (shooterId <= 0)
			return;
	
		USMC_ARQLaneController lane = USMC_ARQLaneController.Cast(m_LaneEntity);
		if (!lane)
			return;
	
		// If lane is not currently exposing this target, ignore the hit
		if (!lane.IsTargetExposed(m_TargetId))
			return;
	
		vector localHit = localHitPreview;
		vector localNormal = VectorToLocal(outMat[2]);

		lane.OnARQTargetImpact(this, shooterId, m_TargetId, localHit, localNormal);
	
		// Keep target up during the live window even when hit
		SetAutoResetTarget(true);
		SetState(ETargetState.TARGET_UP);
	}

};
