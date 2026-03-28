class USMC_ARQStartAction : ScriptedUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		int callerId = -1;
		PlayerController pc = GetGame().GetPlayerController();
		if (pc)
			callerId = pc.GetPlayerId();

		Print(string.Format("[ARQ] StartAction PerformAction fired. server=%1 owner=%2 user=%3",
			Replication.IsServer(),
			pOwnerEntity,
			pUserEntity));

		USMC_ARQRangeStartConsole console = USMC_ARQRangeStartConsole.Cast(pOwnerEntity);
		if (!console)
		{
			Print("[ARQ] StartAction: owner is NOT USMC_ARQRangeStartConsole");
			return;
		}

		// Dedicated servers do not have a local player controller here, so
		// the action should simply start the lane and leave shooter assignment
		// to the first valid hit during the live window.
		console.StartForPlayer(callerId);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return true;
	}
};
