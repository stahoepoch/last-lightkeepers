#include "Storm/LLKLightField.h"

namespace LLKLightField
{
	float BrightnessAt(const TArray<FLLKLightSource>& Sources, const FVector& Point)
	{
		float Total = 0.f;
		for (const FLLKLightSource& Source : Sources)
		{
			if (Source.Intensity <= 0.f || Source.RadiusCm <= 0.f)
			{
				// A lantern with no reach or no brightness is not a light.
				// Skipped rather than divided by.
				continue;
			}

			const float DistanceSquared = FVector::DistSquared(Source.Position, Point);
			const float RadiusSquared = Source.RadiusCm * Source.RadiusCm;
			Total += Source.Intensity / (1.f + DistanceSquared / RadiusSquared);
		}
		return Total;
	}

	float DetectabilityAt(const TArray<FLLKLightSource>& Sources, const FVector& Point)
	{
		float Total = 0.f;
		for (const FLLKLightSource& Source : Sources)
		{
			// Radius only. Intensity is deliberately not consulted here: a
			// level's visual brightness is free to be retuned by eye and must
			// not move how far an enemy notices from. The two guards differ on
			// purpose, and `LLK.LightField.Detectability` asserts it.
			if (Source.Detectability <= 0.f || Source.RadiusCm <= 0.f)
			{
				continue;
			}

			const float DistanceSquared = FVector::DistSquared(Source.Position, Point);
			const float RadiusSquared = Source.RadiusCm * Source.RadiusCm;
			Total += Source.Detectability / (1.f + DistanceSquared / RadiusSquared);
		}

		// Clamped, unlike brightness. See the header: this indexes between two
		// authored radii, so it has a top.
		return FMath::Min(Total, 1.f);
	}

	float DetectabilityAtVisible(
		const TArray<FLLKLightSource>& Sources, const FVector& Point,
		const ILLKVisibilitySource* Visibility)
	{
		if (Visibility == nullptr)
		{
			// See the header. Never the unoccluded sum: a caller that forgot
			// to pass a visibility source would otherwise get light through
			// walls and no sign of it.
			return 0.f;
		}

		float Total = 0.f;
		for (const FLLKLightSource& Source : Sources)
		{
			// The same two guards as `DetectabilityAt`, applied before the
			// trace rather than after it: a lantern with no reach is not a
			// light, and tracing to it would be paying for an answer that
			// cannot change the result.
			if (Source.Detectability <= 0.f || Source.RadiusCm <= 0.f)
			{
				continue;
			}

			// From the light to the point, not the other way round. The two
			// are the same trace today, and naming the direction keeps it that
			// way if an implementation ever grows a one-sided ignore list.
			if (Visibility->VisibilityBetween(Source.Position, Point)
				!= ELLKVisibility::Clear)
			{
				continue;
			}

			const float DistanceSquared = FVector::DistSquared(Source.Position, Point);
			const float RadiusSquared = Source.RadiusCm * Source.RadiusCm;
			Total += Source.Detectability / (1.f + DistanceSquared / RadiusSquared);
		}

		// Clamped like the unoccluded form, for the same reason: it is the
		// same quantity, measured with walls in it.
		return FMath::Min(Total, 1.f);
	}

	bool FindBrightestPosition(
		const TArray<FLLKLightSource>& Sources, FVector& OutPosition, float& OutBrightness)
	{
		bool bFound = false;
		float Best = 0.f;
		FVector BestPosition = FVector::ZeroVector;

		for (const FLLKLightSource& Candidate : Sources)
		{
			if (Candidate.Intensity <= 0.f || Candidate.RadiusCm <= 0.f)
			{
				continue;
			}

			// Evaluated against every source including itself, which is what
			// makes a cluster win: a keeper standing with two others is lit by
			// three lanterns, and a keeper alone is lit by one.
			const float Brightness = BrightnessAt(Sources, Candidate.Position);

			// Strictly greater, so an exact tie keeps the earlier index. Two
			// keepers in precisely the same spot is rare but a server and a
			// client must still name the same one.
			if (!bFound || Brightness > Best)
			{
				bFound = true;
				Best = Brightness;
				BestPosition = Candidate.Position;
			}
		}

		if (!bFound)
		{
			// Out parameters left alone. Nothing is lit, and writing a
			// plausible zero here is how (0,0,0) becomes somewhere an enemy
			// walks to all night.
			return false;
		}

		OutPosition = BestPosition;
		OutBrightness = Best;
		return true;
	}
}
