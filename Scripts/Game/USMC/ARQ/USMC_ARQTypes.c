enum EArqImpactZone
{
	MISS = 0,
	CHEST = 1,
	HEAD = 2
};

class USMC_ARQZones
{
	// Small padding to reduce edge flakiness
	static const float EPS = 0.003;

	// Head zone explicit polygon points.
	static const float HEAD_X0 = -0.035;
	static const float HEAD_Y0 =  1.575;
	static const float HEAD_X1 = -0.06050;
	static const float HEAD_Y1 =  1.73;
	static const float HEAD_X2 = -0.045;
	static const float HEAD_Y2 =  1.756;
	static const float HEAD_X3 =  0.03;
	static const float HEAD_Y3 =  1.756;
	static const float HEAD_X4 =  0.0475;
	static const float HEAD_Y4 =  1.73;
	static const float HEAD_X5 =  0.017;
	static const float HEAD_Y5 =  1.575;

	// Chest zone explicit polygon points.
	static const float CHEST_X0 = -0.008;
	static const float CHEST_Y0 =  1.2;
	static const float CHEST_X1 = -0.1195;
	static const float CHEST_Y1 =  1.27;
	static const float CHEST_X2 = -0.1195;
	static const float CHEST_Y2 =  1.44;
	static const float CHEST_X3 = -0.08750;
	static const float CHEST_Y3 =  1.49;
	static const float CHEST_X4 =  0.0750;
	static const float CHEST_Y4 =  1.49;
	static const float CHEST_X5 =  0.1075;
	static const float CHEST_Y5 =  1.44;
	static const float CHEST_X6 =  0.1075;
	static const float CHEST_Y6 =  1.27;
	static const float CHEST_X7 =  -0.008;
	static const float CHEST_Y7 =  1.2;

	static array<vector> GetHeadPolygon(float z = 0)
	{
		ref array<vector> verts = {};
		verts.Insert(Vector(HEAD_X0, HEAD_Y0, z));
		verts.Insert(Vector(HEAD_X1, HEAD_Y1, z));
		verts.Insert(Vector(HEAD_X2, HEAD_Y2, z));
		verts.Insert(Vector(HEAD_X3, HEAD_Y3, z));
		verts.Insert(Vector(HEAD_X4, HEAD_Y4, z));
		verts.Insert(Vector(HEAD_X5, HEAD_Y5, z));
		return verts;
	}

	static array<vector> GetChestPolygon(float z = 0)
	{
		ref array<vector> verts = {};
		verts.Insert(Vector(CHEST_X0, CHEST_Y0, z));
		verts.Insert(Vector(CHEST_X1, CHEST_Y1, z));
		verts.Insert(Vector(CHEST_X2, CHEST_Y2, z));
		verts.Insert(Vector(CHEST_X3, CHEST_Y3, z));
		verts.Insert(Vector(CHEST_X4, CHEST_Y4, z));
		verts.Insert(Vector(CHEST_X5, CHEST_Y5, z));
		verts.Insert(Vector(CHEST_X6, CHEST_Y6, z));
		verts.Insert(Vector(CHEST_X7, CHEST_Y7, z));
		return verts;
	}

	static float Cross2D(vector a, vector b, vector p)
	{
		return ((b[0] - a[0]) * (p[1] - a[1])) - ((b[1] - a[1]) * (p[0] - a[0]));
	}

	static bool IsPointInConvexPolygon(vector p, array<vector> poly)
	{
		if (!poly || poly.Count() < 3)
			return false;

		float sign = 0;
		int count = poly.Count();

		for (int i = 0; i < count; i++)
		{
			vector a = poly[i];
			vector b = poly[(i + 1) % count];
			float cross = Cross2D(a, b, p);

			if (Math.AbsFloat(cross) <= EPS)
				continue;

			if (sign == 0)
			{
				sign = cross;
				continue;
			}

			if ((sign > 0 && cross < -EPS) || (sign < 0 && cross > EPS))
				return false;
		}

		return true;
	}

	// Main classifier for local hit position
	static EArqImpactZone GetZone(vector localHit)
	{
		// Head
		if (IsPointInConvexPolygon(localHit, GetHeadPolygon()))
			return EArqImpactZone.HEAD;

		// Chest
		if (IsPointInConvexPolygon(localHit, GetChestPolygon()))
			return EArqImpactZone.CHEST;

		return EArqImpactZone.MISS;
	}
};

enum EArqDestroyMode
{
	BODY_OR_HEAD = 0,
	HEAD_ONLY = 1
};

enum EArqCatcherId
{
	NONE = 0,
	PRIMARY = 1,
	MOVER = 2,
	BOX_LEFT = 3,
	BOX_RIGHT = 4
};

enum EArqPhase
{
	NONE = 0,

	STAGE_1,
	STAGE_2,
	STAGE_3,
	STAGE_4,
	STAGE_5,
	STAGE_6,
	STAGE_7,

	DRILL_A,
	DRILL_B,
	DRILL_C,

	COMPLETE
};

class USMC_ARQShotRule
{
	EArqCatcherId m_Catcher;
	EArqImpactZone m_Zone;

	void USMC_ARQShotRule(EArqCatcherId catcher, EArqImpactZone zone)
	{
		m_Catcher = catcher;
		m_Zone = zone;
	}
};
