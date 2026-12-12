namespace MegabonkLevels.Tests;

public class KillFloorTests
{
    [Theory]
    [InlineData(ActorKind.Enemy, false, true)]
    [InlineData(ActorKind.Elite, false, true)]
    [InlineData(ActorKind.Miniboss, false, false)]
    [InlineData(ActorKind.StageBoss, true, false)]
    [InlineData(ActorKind.FinalBoss, false, false)]
    [InlineData(ActorKind.Enemy, true, false)]
    public void RecoveryFloorLeavesBossTiersAlone(ActorKind kind, bool listedAsStageBoss, bool expected)
    {
        Assert.Equal(expected, KillFloor.ShouldKillEnemy(kind, listedAsStageBoss, recoveryEnabled: true));
        Assert.True(KillFloor.ShouldKillEnemy(kind, listedAsStageBoss, recoveryEnabled: false));
    }

    [Fact]
    public void RecoveryKeepsLastGroundedPointAcrossAJumpAndIgnoresPitBottom()
    {
        var recover = new PitRecovery();
        var spawn = new Vector3Data(1, 0, 3);
        var ledge = new Vector3Data(15, -5, 18);
        recover.Reset(spawn);
        recover.Observe(ledge, -30, groundedAndSupported: true);
        recover.Observe(new Vector3Data(20, 0, 18), -30, groundedAndSupported: false);
        recover.Observe(new Vector3Data(25, -34, 20), -30, groundedAndSupported: true);
        Assert.Equal(ledge, recover.SafeFeet);
        Assert.Equal(ledge, recover.RecoveryTarget(new Vector3Data(5, -36, 10), -35));
        Assert.Null(recover.RecoveryTarget(ledge, -35));
        recover.Reset(spawn);
        Assert.Equal(spawn, recover.SafeFeet);
    }

    private static PitRecovery RecoveryWithLip(Vector3Data lip, Vector3Data? spawn = null)
    {
        var recover = new PitRecovery();
        recover.Reset(spawn ?? new Vector3Data(0, 0, 0));
        recover.Observe(lip, -30, groundedAndSupported: true);
        return recover;
    }

    private static void AssertPoint(Vector3Data expected, Vector3Data? actual)
    {
        Assert.NotNull(actual);
        Assert.Equal(expected.X, actual!.Value.X, 3);
        Assert.Equal(expected.Y, actual.Value.Y, 3);
        Assert.Equal(expected.Z, actual.Value.Z, 3);
    }

    [Fact]
    public void InlandRecoveryTarget_OvershootsAwayFromWhereThePlayerFell()
    {
        var recover = RecoveryWithLip(new Vector3Data(10, -4, 20));
        var probes = new List<Vector3Data>();

        var target = recover.InlandRecoveryTarget(new Vector3Data(5, -36, 10), -35, candidate =>
        {
            probes.Add(candidate);
            return true;
        });

        var length = MathF.Sqrt(5 * 5 + 10 * 10);
        var far = PitRecovery.OvershootDistances[0];
        var expected = new Vector3Data(10 + 5 / length * far, -4, 20 + 10 / length * far);
        AssertPoint(expected, target);
        Assert.Single(probes);
    }

    [Fact]
    public void InlandRecoveryTarget_FollowsTheLipToEitherSideOfTheSafePoint()
    {
        var far = PitRecovery.OvershootDistances[0];
        var recover = RecoveryWithLip(new Vector3Data(10, -4, 20));

        AssertPoint(new Vector3Data(10 - far, -4, 20), recover.InlandRecoveryTarget(new Vector3Data(15, -36, 20), -35, static _ => true));
        AssertPoint(new Vector3Data(10, -4, 20 + far), recover.InlandRecoveryTarget(new Vector3Data(10, -36, 12), -35, static _ => true));
        AssertPoint(new Vector3Data(10, -4, 20 - far), recover.InlandRecoveryTarget(new Vector3Data(10, -36, 28), -35, static _ => true));
    }

    [Fact]
    public void InlandRecoveryTarget_TriesShorterOvershootsWhenTheFarOneHasNoGround()
    {
        var recover = RecoveryWithLip(new Vector3Data(10, -4, 20));
        var probes = new List<Vector3Data>();

        var target = recover.InlandRecoveryTarget(new Vector3Data(0, -36, 20), -35, candidate =>
        {
            probes.Add(candidate);
            return probes.Count == 2;
        });

        Assert.Equal(PitRecovery.OvershootDistances.Take(2).Select(distance => 10 + distance), probes.Select(probe => probe.X));
        Assert.Equal(probes[1], target);
    }

    [Fact]
    public void InlandRecoveryTarget_FallsBackToTheSpawnWhenNoOvershootHasGround()
    {
        var spawn = new Vector3Data(1, 0, 3);
        var recover = RecoveryWithLip(new Vector3Data(10, -4, 20), spawn);
        var probes = 0;

        var target = recover.InlandRecoveryTarget(new Vector3Data(0, -36, 20), -35, _ =>
        {
            probes++;
            return false;
        });

        Assert.Equal(spawn, target);
        Assert.Equal(PitRecovery.OvershootDistances.Length, probes);
    }

    [Fact]
    public void InlandRecoveryTarget_FallsBackToTheSpawnWhenThePlayerFellStraightDown()
    {
        var spawn = new Vector3Data(1, 0, 3);
        var recover = RecoveryWithLip(new Vector3Data(10, -4, 20), spawn);

        Assert.Equal(spawn, recover.InlandRecoveryTarget(new Vector3Data(10, -36, 20), -35, static _ => true));
    }

    [Fact]
    public void InlandRecoveryTarget_AboveTheFloorReturnsNothing()
    {
        var recover = RecoveryWithLip(new Vector3Data(10, -4, 20));

        Assert.Null(recover.InlandRecoveryTarget(new Vector3Data(0, -30, 20), -35, static _ => true));
    }

    [Fact]
    public void RecoveryTarget_StillReturnsTheLastGroundedPointVerbatim()
    {
        var lip = new Vector3Data(10, -4, 20);
        var recover = RecoveryWithLip(lip);

        Assert.Equal(lip, recover.RecoveryTarget(new Vector3Data(0, -36, 20), -35));
    }

    [Fact]
    public void FloorY_IsLowestLevelTimesHeightMinusMargin()
    {
        var floor = KillFloor.FloorY(new[] { 2, -1, 0 }, tileHeight: 20f, margin: 40f, catchFloorY: float.NegativeInfinity);

        Assert.Equal(-60f, floor);
    }

    [Fact]
    public void FloorY_NoTiles_NeverKills()
    {
        var floor = KillFloor.FloorY(Array.Empty<int>(), tileHeight: 20f, margin: 40f, catchFloorY: float.NegativeInfinity);

        Assert.Equal(float.NegativeInfinity, floor);
        Assert.False(KillFloor.ShouldKill(-1_000_000f, floor));
    }

    [Fact]
    public void FloorY_IsRaisedAboveTheCatchFloorSoAPlayerRestingOnItStillTriggers()
    {
        var floor = KillFloor.FloorY(new[] { -5 }, tileHeight: 20f, margin: 40f, catchFloorY: -80f);

        Assert.True(floor > -80f);
        Assert.True(KillFloor.ShouldKill(-80f, floor));
    }

    [Fact]
    public void FloorY_CatchFloorBelowTheDerivedFloorChangesNothing()
    {
        var floor = KillFloor.FloorY(new[] { -1 }, tileHeight: 20f, margin: 40f, catchFloorY: -80f);

        Assert.Equal(-60f, floor);
    }

    [Theory]
    [InlineData(-61f, -60f, true)]
    [InlineData(-60f, -60f, false)]
    [InlineData(10f, -60f, false)]
    public void ShouldKill_IsTrueOnlyStrictlyBelowTheFloor(float y, float floorY, bool expected)
    {
        Assert.Equal(expected, KillFloor.ShouldKill(y, floorY));
    }

    [Fact]
    public void LowestPoint_NoCollider_IsThePivot()
    {
        Assert.Equal(-66f, KillFloor.LowestPoint(pivotY: -66f, colliderMinY: null));
    }

    [Fact]
    public void LowestPoint_ColliderBelowThePivot_IsTheColliderBottom()
    {
        Assert.Equal(-80f, KillFloor.LowestPoint(pivotY: -66.5f, colliderMinY: -80f));
    }

    [Fact]
    public void LowestPoint_ColliderAboveThePivot_IsThePivot()
    {
        Assert.Equal(-66f, KillFloor.LowestPoint(pivotY: -66f, colliderMinY: -10f));
    }

    [Fact]
    public void LowestPoint_TallActorStandingOnTheCatchFloor_CountsAsFallen()
    {
        var floor = KillFloor.FloorY(new[] { -2 }, tileHeight: 20f, margin: 40f, catchFloorY: -80f);

        Assert.False(KillFloor.ShouldKill(-66.5f, floor));
        Assert.True(KillFloor.ShouldKill(KillFloor.LowestPoint(-66.5f, -80f), floor));
    }

    [Fact]
    public void FloorYForTerrain_IsLowestTerrainMinusMargin()
    {
        Assert.Equal(-30f, KillFloor.FloorYForTerrain(10f, 40f, float.NegativeInfinity));
    }

    [Fact]
    public void FloorYForTerrain_IsRaisedAboveTheCatchFloor()
    {
        Assert.Equal(-12f, KillFloor.FloorYForTerrain(10f, 40f, -20f));
    }

    [Theory]
    [InlineData(float.NaN)]
    [InlineData(float.PositiveInfinity)]
    public void FloorYForTerrain_NoTerrainHeight_NeverKills(float lowest)
    {
        Assert.Equal(float.NegativeInfinity, KillFloor.FloorYForTerrain(lowest, 40f, -100f));
    }

    [Fact]
    public void FloorYExplicit_UsesTheAuthoredHeight()
    {
        Assert.Equal(-35f, KillFloor.FloorYExplicit(-35f, float.NegativeInfinity));
    }

    [Fact]
    public void FloorYExplicit_IsRaisedAboveTheCatchFloorSoABodyRestingOnItStillTriggers()
    {
        var floor = KillFloor.FloorYExplicit(-90f, -80f);

        Assert.Equal(-72f, floor);
        Assert.True(KillFloor.ShouldKill(-80f, floor));
    }

    [Fact]
    public void FloorYExplicit_NoAuthoredHeight_NeverKills()
    {
        var floor = KillFloor.FloorYExplicit(null, -80f);

        Assert.Equal(float.NegativeInfinity, floor);
        Assert.False(KillFloor.ShouldKill(-1_000_000f, floor));
    }

    [Fact]
    public void ShouldProbeCollider_ActorWithinReachingDistance_IsProbed()
    {
        Assert.True(KillFloor.ShouldProbeCollider(-80f, -80f));
        Assert.True(KillFloor.ShouldProbeCollider(-60f, -80f));
        Assert.True(KillFloor.ShouldProbeCollider(-200f, -80f));
    }

    [Fact]
    public void ShouldProbeCollider_ActorFarAboveTheFloor_IsSkipped()
    {
        Assert.False(KillFloor.ShouldProbeCollider(-40f, -80f));
        Assert.False(KillFloor.ShouldProbeCollider(40f, -80f));
    }

    [Fact]
    public void ShouldProbeCollider_AtAndPastTheMargin()
    {
        Assert.True(KillFloor.ShouldProbeCollider(-80f + KillFloor.ColliderProbeMargin, -80f));
        Assert.False(KillFloor.ShouldProbeCollider(-80f + KillFloor.ColliderProbeMargin + 0.01f, -80f));
    }

    [Fact]
    public void FloorY_FromAnAuthoredGridUsesItsLowestCell()
    {
        var grid = new LevelGrid(2, 1, new[] { new AuthoredCell(0, 0, 2), new AuthoredCell(1, 0, -1) });

        var floor = KillFloor.FloorY(grid.ToLevelState().Tiles.Values.Select(tile => tile.Height), tileHeight: 20f, margin: 40f, catchFloorY: float.NegativeInfinity);

        Assert.Equal(-60f, floor);
    }

    [Fact]
    public void FloorY_FromAnAuthoredGridStaysAboveTheCatchFloor()
    {
        var grid = new LevelGrid(1, 1, new[] { new AuthoredCell(0, 0, -5) });

        var floor = KillFloor.FloorY(grid.ToLevelState().Tiles.Values.Select(tile => tile.Height), tileHeight: 20f, margin: 40f, catchFloorY: -80f);

        Assert.True(floor > -80f);
    }

    [Fact]
    public void FloorY_FromAnEmptyAuthoredGridNeverKills()
    {
        var floor = KillFloor.FloorY(new LevelGrid(1, 1, Array.Empty<AuthoredCell>()).ToLevelState().Tiles.Values.Select(tile => tile.Height), 20f, 40f, -80f);

        Assert.Equal(float.NegativeInfinity, floor);
    }
}
