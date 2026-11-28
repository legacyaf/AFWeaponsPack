// Aiming camera for the AF IR red dot sight. The game takes a sight's eye point from one memory
// point ('eyescope'), but this sight sits in a different place on an AK side rail and on the AF
// StG 44's rail (AF_IRDotOptic.c). For those two the camera takes the eye point of the sight that
// is shown. Every other sight and weapon is left exactly as the game has it.

modded class DayZPlayerCameraIronsights
{
	override bool GetCurrentSightInfo(out vector camPos, out vector camDir)
	{
		bool ok = super.GetCurrentSightInfo(camPos, camDir);
		AF_IRDotOptic dot = AF_IRDotOptic.Cast(m_opticsUsed);
		if (ok && dot && GetCurrentSightEntity() == m_opticsUsed)
			dot.AF_CameraPoint(camPos, camDir);
		return ok;
	}
}

modded class DayZPlayerCameraOptics
{
	override bool GetCurrentSightInfo(out vector camPos, out vector camDir)
	{
		bool ok = super.GetCurrentSightInfo(camPos, camDir);
		AF_IRDotOptic dot = AF_IRDotOptic.Cast(m_opticsUsed);
		if (ok && dot)
			dot.AF_CameraPoint(camPos, camDir);
		return ok;
	}
}
