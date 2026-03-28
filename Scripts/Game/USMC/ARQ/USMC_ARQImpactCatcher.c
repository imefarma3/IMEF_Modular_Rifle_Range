// Script is not in use. Original idea for registering hits.

[EntityEditorProps(category: "USMC/ARQ", description: "Invisible scoring plane behind a target. Reports head, chest, or miss.", color: "0 128 255 255")]
class USMC_ARQImpactCatcherClass : BaseBuildingClass {}

class USMC_ARQImpactCatcher : BaseBuilding
{
	[Attribute(
		defvalue: EArqCatcherId.PRIMARY.ToString(),
		uiwidget: UIWidgets.ComboBox,
		desc: "Catcher ID for lane controller routing.",
		enums: ParamEnumArray.FromEnum(EArqCatcherId)
	)]
	protected EArqCatcherId m_CatcherId;

	protected int m_ShooterId = -1;
	protected bool m_Active = false;
	protected EArqDestroyMode m_Mode = EArqDestroyMode.BODY_OR_HEAD;

	private RplComponent m_Rpl;

	[Attribute("0.28", UIWidgets.Slider, "Silhouette half width", "0.05 2.0 0.01")]
	protected float m_SilHalfW;

	[Attribute("1.77", UIWidgets.Slider, "Silhouette top Y", "0.2 3.0 0.01")]
	protected float m_SilTopY;

	[Attribute("0.40", UIWidgets.Slider, "Silhouette bottom Y", "0.0 2.0 0.01")]
	protected float m_SilBottomY;

	[Attribute("0.18", UIWidgets.Slider, "Chest half width", "0.05 2.0 0.01")]
	protected float m_ChestHalfW;

	[Attribute("1.25", UIWidgets.Slider, "Chest top Y", "0.2 3.0 0.01")]
	protected float m_ChestTopY;

	[Attribute("0.85", UIWidgets.Slider, "Chest bottom Y", "0.0 3.0 0.01")]
	protected float m_ChestBottomY;

	[Attribute("0.0", UIWidgets.Slider, "Head center X", "-2.0 2.0 0.01")]
	protected float m_HeadCx;

	[Attribute("1.55", UIWidgets.Slider, "Head center Y", "0.0 3.0 0.01")]
	protected float m_HeadCy;

	[Attribute("0.10", UIWidgets.Slider, "Head ring outer radius", "0.01 1.0 0.01")]
	protected float m_HeadOuterR;

	[Attribute("0.06", UIWidgets.Slider, "Head ring inner radius", "0.0 1.0 0.01")]
	protected float m_HeadInnerR;

	ref ScriptInvoker Event_Impact = new ScriptInvoker(); // (USMC_ARQImpactCatcher catcher, int shooterId, EArqCatcherId catcherId, EArqImpactZone zone)

	override void EOnInit(IEntity owner)
	{
		m_Rpl = RplComponent.Cast(FindComponent(RplComponent));
		SetEventMask(EntityEvent.INIT);
	}

	protected bool IsProxy()
	{
		return (m_Rpl && m_Rpl.IsProxy());
	}

	void Configure(int shooterId, bool active, EArqDestroyMode mode)
	{
		m_ShooterId = shooterId;
		m_Active = active;
		m_Mode = mode;
	}
	
	EArqDestroyMode GetDestroyMode()
	{
		return m_Mode;
	}

	override void OnDamage(float damage, EDamageType type, IEntity pHitEntity, inout vector outMat[3], IEntity damageSource, notnull Instigator instigator, int colliderID, float speed)
	{
		if (IsProxy())
			return;

		if (!m_Active)
			return;

		int shooterId = instigator.GetInstigatorPlayerID();
		if (shooterId != m_ShooterId)
			return;

		vector localHit = CoordToLocal(outMat[0]);
		EArqImpactZone zone = EvaluateZone(localHit);

		Event_Impact.Invoke(this, shooterId, m_CatcherId, zone);
	}

	protected EArqImpactZone EvaluateZone(vector h)
	{
		if (!IsWithinSilhouette(h))
			return EArqImpactZone.MISS;

		if (IsInHeadRing(h))
			return EArqImpactZone.HEAD;

		if (m_Mode == EArqDestroyMode.BODY_OR_HEAD && IsInChest(h))
			return EArqImpactZone.CHEST;

		return EArqImpactZone.MISS;
	}

	protected bool IsWithinSilhouette(vector h)
	{
		float x = h[0];
		float y = h[1];

		if (y < m_SilBottomY) return false;
		if (y > m_SilTopY) return false;
		if (x > m_SilHalfW) return false;
		if (x < -m_SilHalfW) return false;

		return true;
	}

	protected bool IsInChest(vector h)
	{
		float x = h[0];
		float y = h[1];

		if (y > m_ChestTopY) return false;
		if (y < m_ChestBottomY) return false;
		if (x > m_ChestHalfW) return false;
		if (x < -m_ChestHalfW) return false;

		return true;
	}

	protected bool IsInHeadRing(vector h)
	{
		float dx = h[0] - m_HeadCx;
		float dy = h[1] - m_HeadCy;

		float d2 = dx*dx + dy*dy;
		float outer2 = m_HeadOuterR * m_HeadOuterR;
		float inner2 = m_HeadInnerR * m_HeadInnerR;

		return (d2 <= outer2 && d2 >= inner2);
	}
};