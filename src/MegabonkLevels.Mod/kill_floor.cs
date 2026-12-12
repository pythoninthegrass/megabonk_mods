using System;
using System.Collections.Generic;
using System.Linq;

namespace MegabonkLevels;

// Super Mario Bros style kill floor for mod-loaded levels: anything that falls below the lowest tile dies.
public static class KillFloor
{
    // The floor sits `margin` below the lowest tile, but never at or below the game's own catch floor, or a body
    // resting on that floor would never count as fallen.
    public static float FloorY(IEnumerable<int> tileLevels, float tileHeight, float margin, float catchFloorY)
    {
        var levels = tileLevels.ToList();
        if (levels.Count == 0)
        {
            return float.NegativeInfinity;
        }

        var derived = levels.Min() * tileHeight - margin;
        return Math.Max(derived, catchFloorY + CatchFloorClearance);
    }

    // A terrain map has one heightmap mesh instead of tile levels; the same margin and catch-floor rule apply to its lowest point.
    public static float FloorYForTerrain(float lowestTerrainY, float margin, float catchFloorY) =>
        float.IsFinite(lowestTerrainY)
            ? Math.Max(lowestTerrainY - margin, catchFloorY + CatchFloorClearance)
            : float.NegativeInfinity;

    // A level can author its own floor instead of deriving one from tile levels, which a level whose terrain is
    // removed entirely has no meaningful lowest tile to derive from. The catch-floor clamp still applies, or an
    // authored height under the game's own catch floor would leave bodies resting there unkillable.
    public static float FloorYExplicit(float? killFloorY, float catchFloorY) =>
        killFloorY.HasValue
            ? Math.Max(killFloorY.Value, catchFloorY + CatchFloorClearance)
            : float.NegativeInfinity;

    public static bool ShouldKill(float y, float floorY) => y < floorY;

    public static bool ShouldKillEnemy(ActorKind kind, bool listedAsStageBoss, bool recoveryEnabled) =>
        !recoveryEnabled || !listedAsStageBoss && !ActorKinds.IsBossTier(kind);

    // How far above the kill floor an actor's pivot can sit and still have its collider reach it, so a watcher can skip
    // the collider bounds query for everyone standing well above it. Bounds are read lazily in Unity, so asking for one
    // on a freshly spawned collider rebuilds it; with a large population that per-actor cost is what shows up in the
    // frame. It bounds the tallest collider the floor is expected to catch, and no actor can fall unseen through it:
    // by the time an actor is at the floor its pivot is below it and always probed.
    public const float ColliderProbeMargin = 25f;

    public static bool ShouldProbeCollider(float pivotY, float floorY) => pivotY - floorY <= ColliderProbeMargin;

    // An actor's pivot can sit well above its feet, so a tall one standing on the catch floor never has a pivot below
    // the kill floor; the collider bottom is what has actually fallen.
    public static float LowestPoint(float pivotY, float? colliderMinY) =>
        colliderMinY.HasValue ? Math.Min(pivotY, colliderMinY.Value) : pivotY;

    private const float CatchFloorClearance = 8f;
}

public sealed class PitRecovery
{
    // How far past the last safe feet point, away from where the player fell, a return point is tried, longest first.
    public static readonly float[] OvershootDistances = { 12f, 8f, 4f };

    // Below this horizontal distance between the fall point and the last safe point the heading is not trustworthy.
    private const float MinHeading = 0.5f;
    private const float SafeMargin = 2f;
    public Vector3Data? SafeFeet { get; private set; }
    public Vector3Data? Spawn { get; private set; }

    public void Reset(Vector3Data? spawn)
    {
        SafeFeet = spawn;
        Spawn = spawn;
    }

    public Vector3Data? RecoveryTarget(Vector3Data at, float floorY) =>
        KillFloor.ShouldKill(at.Y, floorY) ? SafeFeet : null;

    // Returns the player to standing ground past the lip he fell over, heading from the fall point through the last safe
    // point, or to the authored spawn when no candidate has ground; `hasGround` is asked of each candidate in turn.
    public Vector3Data? InlandRecoveryTarget(Vector3Data at, float floorY, Func<Vector3Data, bool> hasGround)
    {
        if (!KillFloor.ShouldKill(at.Y, floorY)) return null;
        if (SafeFeet is not { } safe) return Spawn;
        var dx = safe.X - at.X;
        var dz = safe.Z - at.Z;
        var length = MathF.Sqrt(dx * dx + dz * dz);
        if (length < MinHeading) return Spawn;
        foreach (var distance in OvershootDistances)
        {
            var candidate = new Vector3Data(safe.X + dx / length * distance, safe.Y, safe.Z + dz / length * distance);
            if (hasGround(candidate)) return candidate;
        }

        return Spawn;
    }

    public void Observe(Vector3Data feet, float floorY, bool groundedAndSupported)
    {
        if (groundedAndSupported && feet.Y >= floorY + SafeMargin)
            SafeFeet = feet;
    }
}
